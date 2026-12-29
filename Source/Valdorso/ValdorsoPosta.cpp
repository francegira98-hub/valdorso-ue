// Valdorso - Le lettere e la posta (v0.2.10 voce 1, 17/12/2026). Scritto da Claude. Vedi ValdorsoPosta.h.

#include "ValdorsoPosta.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoMonete.h"
#include "ValdorsoPNG.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

#define LOCTEXT_NAMESPACE "ValdorsoPosta"

namespace
{
	bool PostaStessoNome(const FString& Uno, const FString& Altro)
	{
		return !Uno.IsEmpty() && Uno.TrimStartAndEnd().Equals(Altro.TrimStartAndEnd(), ESearchCase::IgnoreCase);
	}
}

namespace ValdorsoPosta
{
	FString NomeColore(uint8 Colore)
	{
		static const TCHAR* Nomi[NumeroColori] = { TEXT("rossa"), TEXT("verde"), TEXT("blu"), TEXT("nera"), TEXT("d'oro"), TEXT("viola") };
		return Colore < NumeroColori ? FString(Nomi[Colore]) : FString(Nomi[0]);
	}

	FString NomeSimbolo(uint8 Simbolo)
	{
		static const TCHAR* Nomi[NumeroSimboli] = { TEXT("l'orso"), TEXT("la spiga"), TEXT("il martello"), TEXT("la chiave"), TEXT("la stella"),
			TEXT("la torre"), TEXT("il pesce"), TEXT("la foglia"), TEXT("la luna"), TEXT("il cervo") };
		return Simbolo < NumeroSimboli ? FString(Nomi[Simbolo]) : FString();
	}

	const FValdorsoSigillo* SigilloDi(const FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		return Registro.Sigilli.Find(Nome.TrimStartAndEnd().ToLower());
	}

	bool FaiSigillo(FValdorsoPostaRegistro& Registro, const FString& Nome, uint8 Colore, uint8 Simbolo)
	{
		const FString Chiave = Nome.TrimStartAndEnd().ToLower();
		if (Chiave.IsEmpty() || Colore >= NumeroColori || Simbolo >= NumeroSimboli)
		{
			return false;
		}
		FValdorsoSigillo& S = Registro.Sigilli.FindOrAdd(Chiave);
		S.Colore = Colore;
		S.Simbolo = Simbolo;
		return true;
	}

	FString DescriviSigillo(uint8 Colore, uint8 Simbolo, const FString& Nome)
	{
		const FString Segno = NomeSimbolo(Simbolo);
		return Segno.IsEmpty()
			? FString::Printf(TEXT("cera %s, con il nome di %s"), *NomeColore(Colore), *Nome)
			: FString::Printf(TEXT("cera %s, con %s e il nome di %s"), *NomeColore(Colore), *Segno, *Nome);
	}

	FString AnelloFalsoDi(const FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		const FString* Di = Registro.Falsi.Find(Nome.TrimStartAndEnd().ToLower());
		return Di ? *Di : FString();
	}

	bool FaiAnelloFalso(FValdorsoPostaRegistro& Registro, const FString& Chi, const FString& Vittima)
	{
		const FString Chiave = Chi.TrimStartAndEnd().ToLower();
		const FString Altro = Vittima.TrimStartAndEnd();
		if (Chiave.IsEmpty() || Altro.IsEmpty() || Altro.ToLower() == Chiave)
		{
			return false;
		}
		Registro.Falsi.Add(Chiave, Altro);
		return true;
	}

	const FString& NomeVisto(const FValdorsoLettera& Lettera)
	{
		return Lettera.Firma.IsEmpty() ? Lettera.Da : Lettera.Firma;
	}

	namespace
	{
		/** Un numero da 0 a 99 che dipende solo dalla lettera e dal "sale" (mescolato: Id vicini non danno numeri vicini). */
		int32 PostaCento(const FString& Id, uint32 Sale)
		{
			uint32 H = GetTypeHash(Id) ^ Sale;
			H ^= H >> 13;
			H *= 0x5bd1e995u;
			H ^= H >> 15;
			return static_cast<int32>(H % 100u);
		}
	}

	bool SiNota(const FValdorsoLettera& Lettera, int32 Occhio)
	{
		return !Lettera.Firma.IsEmpty() && PostaCento(Lettera.Id, 0u) < FMath::Max(SospettoPercento, Occhio);
	}

	bool NotaCera(const FValdorsoLettera& Lettera, int32 Occhio)
	{
		return Lettera.bRisigillata && PostaCento(Lettera.Id, 0x9e3779b9u) < FMath::Max(CeraPercento, Occhio);
	}

	FValdorsoLettera* LetteraPerId(FValdorsoPostaRegistro& Registro, const FString& Id)
	{
		for (FValdorsoLettera& L : Registro.Lettere)
		{
			if (L.Id == Id)
			{
				return &L;
			}
		}
		return nullptr;
	}

	FString Grafia(const FValdorsoLettera& Lettera)
	{
		return Lettera.Scrivano.IsEmpty() ? FString() : FString::Printf(TEXT("in bella grafia, dalla mano di %s"), *Lettera.Scrivano);
	}

	bool MettiInSacca(FValdorsoPostaRegistro& Registro, const FString& Id, int32 Paga, int64 Adesso)
	{
		FValdorsoLettera* L = LetteraPerId(Registro, Id);
		if (!L || L->bFuturo)
		{
			return false;
		}
		L->bASacca = true;
		L->Corriere.Reset();
		L->PagaCorriere = FMath::Max(0, Paga);
		// finche' sta nella sacca non arriva da sola (RiportaScadute la manda, se nessuno la porta)
		L->ArrivaUtc = Adesso + SecondiAttesaSacca + SecondiConsegna + 1;
		return true;
	}

	TArray<int32> DaPortare(const FValdorsoPostaRegistro& Registro)
	{
		TArray<int32> Fuori;
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			if (Registro.Lettere[i].bASacca && Registro.Lettere[i].Corriere.IsEmpty())
			{
				Fuori.Add(i);
			}
		}
		return Fuori;
	}

	TArray<int32> InManoDi(const FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		TArray<int32> Fuori;
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			if (Registro.Lettere[i].bASacca && PostaStessoNome(Registro.Lettere[i].Corriere, Nome))
			{
				Fuori.Add(i);
			}
		}
		return Fuori;
	}

	FText PercheNoPrendi(const FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome)
	{
		const FValdorsoLettera* L = nullptr;
		for (const FValdorsoLettera& Una : Registro.Lettere)
		{
			if (Una.Id == Id)
			{
				L = &Una;
				break;
			}
		}
		if (!L || !L->bASacca || !L->Corriere.IsEmpty())
		{
			return LOCTEXT("SaccaSparita", "Quella lettera non e' piu' nella sacca.");
		}
		if (PostaStessoNome(L->Da, Nome) || PostaStessoNome(L->A, Nome))
		{
			return LOCTEXT("SaccaSua", "Le proprie lettere non si portano: e' il lavoro di un altro.");
		}
		if (InManoDi(Registro, Nome).Num() >= InManoMassime)
		{
			return FText::Format(LOCTEXT("SaccaPiena", "Ne porti gia' {0}: consegnale prima."), FText::AsNumber(InManoMassime));
		}
		return FText::GetEmpty();
	}

	bool PrendiDallaSacca(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		if (!PercheNoPrendi(Registro, Id, Nome).IsEmpty())
		{
			return false;
		}
		FValdorsoLettera* L = LetteraPerId(Registro, Id);
		L->Corriere = Nome;
		L->PresaUtc = Adesso;
		return true;
	}

	int32 Consegna(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Corriere, int64 Adesso)
	{
		FValdorsoLettera* L = LetteraPerId(Registro, Id);
		if (!L || !L->bASacca || !PostaStessoNome(L->Corriere, Corriere))
		{
			return -1;
		}
		L->bASacca = false;
		L->ArrivaUtc = Adesso;
		L->ConsegnataDa = L->Corriere;
		const int32 Paga = L->PagaCorriere;
		L->PagaCorriere = 0;
		return Paga;
	}

	int32 RiportaScadute(FValdorsoPostaRegistro& Registro, int64 Adesso)
	{
		int32 Quante = 0;
		for (FValdorsoLettera& L : Registro.Lettere)
		{
			if (!L.bASacca)
			{
				continue;
			}
			const bool bScaduta = L.Corriere.IsEmpty() ? Adesso >= L.ScrittaUtc + SecondiAttesaSacca : Adesso >= L.PresaUtc + SecondiConsegna;
			if (!bScaduta)
			{
				continue;
			}
			L.bASacca = false;
			L.Corriere.Reset();
			L.ArrivaUtc = Adesso + SecondiViaggio;
			InCassa(Registro, L.Da, L.PagaCorriere);
			L.PagaCorriere = 0;
			++Quante;
		}
		return Quante;
	}

	bool ApriDiNascosto(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Corriere, FValdorsoLetteraAperta& Out)
	{
		FValdorsoLettera* L = LetteraPerId(Registro, Id);
		if (!L || !L->bASacca || !PostaStessoNome(L->Corriere, Corriere))
		{
			return false;
		}
		Out = FValdorsoLetteraAperta();
		Out.Id = L->Id;
		Out.Da = NomeVisto(*L);
		Out.A = L->A;
		Out.Testo = L->Testo;
		Out.Quando = TEXT("da poco");
		Out.Sigillo = DescriviSigillo(L->Colore, L->Simbolo, NomeVisto(*L));
		Out.Grafia = Grafia(*L);
		Out.bSigilloRottoAdesso = !L->bRisigillata;
		Out.bDiNascosto = true;
		L->bRisigillata = true;
		return true;
	}

	void OperaDaDare(FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		const FString Chiave = Nome.TrimStartAndEnd().ToLower();
		if (!Chiave.IsEmpty())
		{
			Registro.OpereDaDare.FindOrAdd(Chiave) += 1;
		}
	}

	int32 RitiraOpere(FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		int32 Quante = 0;
		Registro.OpereDaDare.RemoveAndCopyValue(Nome.TrimStartAndEnd().ToLower(), Quante);
		return FMath::Max(0, Quante);
	}

	bool ScriviFalsa(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso, FString& OutId,
		int32 Giorni)
	{
		const FString Vittima = AnelloFalsoDi(Registro, Da);
		if (Vittima.IsEmpty() || !Scrivi(Registro, Da, A, Testo, Adesso, OutId, Giorni))
		{
			return false;
		}
		FValdorsoLettera& L = Registro.Lettere.Last();
		L.Firma = Vittima;
		// la copia del sigillo dell'altro (se non ne ha uno suo, la cera rossa di Gemma con il suo nome)
		const FValdorsoSigillo* Suo = SigilloDi(Registro, Vittima);
		L.Colore = Suo ? Suo->Colore : 0;
		L.Simbolo = Suo ? Suo->Simbolo : SenzaSimbolo;
		return true;
	}

	// --- (28/12 notte) i fogli: prestiti e accordi ---------------------------------------------------------------

	FText PercheNoFoglio(const FValdorsoPostaRegistro& Registro, uint8 Tipo, const FString& Da, const FString& A,
		bool bDestinatarioEsiste, int32 Lucio, int32 Giorni, const FString& Testo)
	{
		if (Da.IsEmpty())
		{
			return LOCTEXT("FoglioSenzaNome", "Senza un nome sulla tessera non si firma niente.");
		}
		if (A.TrimStartAndEnd().IsEmpty())
		{
			return LOCTEXT("FoglioSenzaA", "Scrivi con chi: il nome come sulla sua tessera.");
		}
		if (!bDestinatarioEsiste)
		{
			return FText::Format(LOCTEXT("FoglioNessuno", "Nella valle nessuno si chiama {0}."), FText::FromString(A.TrimStartAndEnd()));
		}
		if (PostaStessoNome(Da, A))
		{
			return LOCTEXT("FoglioConSe", "Un patto con se stessi non serve a niente.");
		}
		if (Tipo == FoglioPrestito && (Lucio < 1 || Lucio > PrestitoMassimoLucio))
		{
			return FText::Format(LOCTEXT("FoglioQuanto", "Un prestito va da 1 a {0} Lucio."), FText::AsNumber(PrestitoMassimoLucio));
		}
		if (Tipo == FoglioPrestito && (Giorni < 1 || Giorni > GiorniMassimi))
		{
			return FText::Format(LOCTEXT("FoglioGiorni", "La scadenza va da 1 a {0} giorni."), FText::AsNumber(GiorniMassimi));
		}
		if (Tipo == FoglioAccordo && Testo.IsEmpty())
		{
			return LOCTEXT("FoglioVuoto", "Scrivi che cosa vi siete promessi.");
		}
		if (FogliApertiDi(Registro, Da) >= FogliAperti || FogliApertiDi(Registro, A) >= FogliAperti)
		{
			return FText::Format(LOCTEXT("FoglioTroppi", "Ognuno puo' avere al massimo {0} fogli aperti: prima chiudete quelli che ci sono."), FText::AsNumber(FogliAperti));
		}
		return FText::GetEmpty();
	}

	FString Proponi(FValdorsoPostaRegistro& Registro, uint8 Tipo, const FString& Da, const FString& A, int32 Lucio, int32 Giorni,
		const FString& Testo, int64 Adesso)
	{
		FValdorsoFoglio& F = Registro.Fogli.AddDefaulted_GetRef();
		F.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		F.Tipo = Tipo == FoglioAccordo ? FoglioAccordo : FoglioPrestito;
		F.Da = Da;
		F.A = A.TrimStartAndEnd();
		F.Stato = FoglioProposto;
		F.ScrittoUtc = Adesso;
		if (F.Tipo == FoglioPrestito)
		{
			F.Lucio = FMath::Clamp(Lucio, 1, PrestitoMassimoLucio);
			F.ScadenzaUtc = Adesso + static_cast<int64>(FMath::Clamp(Giorni, 1, GiorniMassimi)) * 86400;
		}
		else
		{
			F.Testo = Pulisci(Testo).Left(AccordoLunghezza);
		}
		return F.Id;
	}

	FValdorsoFoglio* FoglioDi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome)
	{
		for (FValdorsoFoglio& F : Registro.Fogli)
		{
			if (F.Id == Id)
			{
				return (PostaStessoNome(F.Da, Nome) || PostaStessoNome(F.A, Nome)) ? &F : nullptr;
			}
		}
		return nullptr;
	}

	bool Accetta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		FValdorsoFoglio* F = FoglioDi(Registro, Id, Nome);
		if (!F || F->Stato != FoglioProposto || !PostaStessoNome(F->A, Nome))
		{
			return false;
		}
		F->Stato = FoglioAttivo;
		// (29/12) un accordo registrato da uno scrivano, firmato: un'opera per lo scrivano
		if (!F->Notaio.IsEmpty())
		{
			OperaDaDare(Registro, F->Notaio);
		}
		if (F->Tipo == FoglioPrestito)
		{
			// la scadenza parte da quando si accetta
			F->ScadenzaUtc = Adesso + FMath::Max<int64>(86400, F->ScadenzaUtc - F->ScrittoUtc);
			InCassa(Registro, F->A, F->Lucio);
		}
		return true;
	}

	bool Rifiuta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome)
	{
		FValdorsoFoglio* F = FoglioDi(Registro, Id, Nome);
		if (!F || F->Stato != FoglioProposto || !PostaStessoNome(F->A, Nome))
		{
			return false;
		}
		F->Stato = FoglioRifiutato;
		if (F->Tipo == FoglioPrestito)
		{
			InCassa(Registro, F->Da, F->Lucio);
		}
		return true;
	}

	bool Annulla(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome)
	{
		FValdorsoFoglio* F = FoglioDi(Registro, Id, Nome);
		if (!F || F->Stato != FoglioProposto || !PostaStessoNome(F->Da, Nome))
		{
			return false;
		}
		F->Stato = FoglioAnnullato;
		if (F->Tipo == FoglioPrestito)
		{
			InCassa(Registro, F->Da, F->Lucio);
		}
		return true;
	}

	int32 Debito(const FValdorsoFoglio& Foglio)
	{
		return (Foglio.Tipo == FoglioPrestito && Foglio.Stato == FoglioAttivo) ? FMath::Max(0, Foglio.Lucio - Foglio.Restituito) : 0;
	}

	int32 Restituisci(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int32 Lucio)
	{
		FValdorsoFoglio* F = FoglioDi(Registro, Id, Nome);
		if (!F || !PostaStessoNome(F->A, Nome) || Lucio < 1)
		{
			return 0;
		}
		const int32 Quanto = FMath::Min(Lucio, Debito(*F));
		if (Quanto <= 0)
		{
			return 0;
		}
		F->Restituito += Quanto;
		InCassa(Registro, F->Da, Quanto);
		if (Debito(*F) == 0)
		{
			F->Stato = FoglioSaldato;
		}
		return Quanto;
	}

	bool ButtaCopia(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome)
	{
		for (int32 i = 0; i < Registro.Fogli.Num(); ++i)
		{
			FValdorsoFoglio& F = Registro.Fogli[i];
			if (F.Id != Id)
			{
				continue;
			}
			// un prestito aperto non si butta (ne' una proposta: quella si rifiuta o si annulla); un accordo firmato si'
			const bool bAperto = F.Stato == FoglioProposto || (F.Tipo == FoglioPrestito && F.Stato == FoglioAttivo);
			if (bAperto)
			{
				return false;
			}
			if (PostaStessoNome(F.Da, Nome))
			{
				F.bButtatoDa = true;
			}
			else if (PostaStessoNome(F.A, Nome))
			{
				F.bButtatoA = true;
			}
			else
			{
				return false;
			}
			if (F.bButtatoDa && F.bButtatoA)
			{
				Registro.Fogli.RemoveAt(i);
			}
			return true;
		}
		return false;
	}

	void InCassa(FValdorsoPostaRegistro& Registro, const FString& Nome, int32 Lucio)
	{
		const FString Chiave = Nome.TrimStartAndEnd().ToLower();
		if (!Chiave.IsEmpty() && Lucio > 0)
		{
			Registro.Cassa.FindOrAdd(Chiave) += Lucio;
		}
	}

	int32 Ritira(FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		int32 Quanto = 0;
		Registro.Cassa.RemoveAndCopyValue(Nome.TrimStartAndEnd().ToLower(), Quanto);
		return FMath::Max(0, Quanto);
	}

	int32 FogliApertiDi(const FValdorsoPostaRegistro& Registro, const FString& Nome)
	{
		int32 Quanti = 0;
		for (const FValdorsoFoglio& F : Registro.Fogli)
		{
			const bool bAperto = F.Stato == FoglioProposto || (F.Tipo == FoglioPrestito && F.Stato == FoglioAttivo);
			Quanti += (bAperto && (PostaStessoNome(F.Da, Nome) || PostaStessoNome(F.A, Nome))) ? 1 : 0;
		}
		return Quanti;
	}

	bool Scaduto(const FValdorsoFoglio& Foglio, int64 Adesso)
	{
		return Debito(Foglio) > 0 && Adesso > Foglio.ScadenzaUtc;
	}

	FString Pulisci(const FString& Testo)
	{
		FString Fuori;
		Fuori.Reserve(FMath::Min(Testo.Len(), LunghezzaMassima) + 1);
		int32 Righe = 1;
		for (int32 i = 0; i < Testo.Len() && Fuori.Len() < LunghezzaMassima; ++i)
		{
			TCHAR C = Testo[i];
			if (C == TEXT('\r'))
			{
				// "\r\n" e "\r" diventano un a capo solo
				if (i + 1 < Testo.Len() && Testo[i + 1] == TEXT('\n'))
				{
					continue;
				}
				C = TEXT('\n');
			}
			if (C == TEXT('\t'))
			{
				C = TEXT(' ');
			}
			if (C == TEXT('\n'))
			{
				if (Righe >= RigheMassime)
				{
					C = TEXT(' ');
				}
				else
				{
					++Righe;
				}
			}
			else if (C < 32 || C == 127)
			{
				continue;  // gli altri caratteri di controllo non si scrivono
			}
			Fuori.AppendChar(C);
		}
		return Fuori.TrimStartAndEnd();
	}

	bool GiorniValidi(int32 Giorni)
	{
		for (const int32 G : GiorniFuturo)
		{
			if (G == Giorni)
			{
				return true;
			}
		}
		return false;
	}

	int32 FuturoDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		int32 Quante = 0;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			Quante += (L.bFuturo && L.ArrivaUtc > Adesso && PostaStessoNome(L.Da, Nome)) ? 1 : 0;
		}
		return Quante;
	}

	FText PercheNo(const FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo,
		bool bDestinatarioEsiste, int64 Adesso, int32 Giorni)
	{
		if (!GiorniValidi(Giorni))
		{
			return LOCTEXT("GiorniStrani", "Gemma non sa quando consegnarla.");
		}
		if (Giorni > 0 && FuturoDa(Registro, Da, Adesso) >= FuturoMassime)
		{
			return FText::Format(LOCTEXT("TroppeFuturo", "Gemma tiene gia' {0} tue lettere per il futuro: la cassetta non e' infinita."), FText::AsNumber(FuturoMassime));
		}
		if (Da.IsEmpty())
		{
			return LOCTEXT("SenzaNome", "Senza un nome sulla tessera non si spedisce niente.");
		}
		if (A.TrimStartAndEnd().IsEmpty())
		{
			return LOCTEXT("SenzaDestinatario", "Scrivi a chi va la lettera: il nome come sulla sua tessera.");
		}
		if (Testo.IsEmpty())
		{
			return LOCTEXT("Vuota", "La lettera e' vuota.");
		}
		if (!bDestinatarioEsiste)
		{
			return FText::Format(LOCTEXT("NessunoCosi", "Nella valle nessuno si chiama {0}: scrivi il nome come sulla sua tessera."), FText::FromString(A.TrimStartAndEnd()));
		}
		if (Giorni == 0 && InViaggioDa(Registro, Da, Adesso) >= InViaggioMassime)
		{
			return FText::Format(LOCTEXT("TroppeInViaggio", "Hai gia' {0} lettere per strada: aspetta che il corriere ne consegni qualcuna."), FText::AsNumber(InViaggioMassime));
		}
		if (Arrivate(Registro, A, Adesso).Num() + InViaggioPer(Registro, A, Adesso) >= CasellaMassima)
		{
			return FText::Format(LOCTEXT("CasellaPiena", "La casella di {0} da Gemma e' piena: deve prima buttare qualche lettera."), FText::FromString(A.TrimStartAndEnd()));
		}
		return FText::GetEmpty();
	}

	bool Scrivi(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso, FString& OutId,
		int32 Giorni)
	{
		const FString Pulito = Pulisci(Testo);
		if (Da.IsEmpty() || A.TrimStartAndEnd().IsEmpty() || Pulito.IsEmpty())
		{
			return false;
		}
		FValdorsoLettera& Nuova = Registro.Lettere.AddDefaulted_GetRef();
		Nuova.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Nuova.Da = Da;
		Nuova.A = A.TrimStartAndEnd();
		Nuova.Testo = Pulito;
		Nuova.ScrittaUtc = Adesso;
		Nuova.bFuturo = Giorni > 0 && GiorniValidi(Giorni);
		Nuova.ArrivaUtc = Adesso + (Nuova.bFuturo ? static_cast<int64>(Giorni) * 86400 : SecondiViaggio);
		Nuova.bAperta = false;
		if (const FValdorsoSigillo* Suo = SigilloDi(Registro, Da))
		{
			Nuova.Colore = Suo->Colore;
			Nuova.Simbolo = Suo->Simbolo;
		}
		OutId = Nuova.Id;
		return true;
	}

	TArray<int32> Arrivate(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		TArray<int32> Fuori;
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			if (L.ArrivaUtc <= Adesso && PostaStessoNome(L.A, Nome))
			{
				Fuori.Add(i);
			}
		}
		// dalla piu' nuova (a pari ora, l'ultima scritta)
		Fuori.Sort([&Registro](int32 Uno, int32 Altro)
		{
			const FValdorsoLettera& U = Registro.Lettere[Uno];
			const FValdorsoLettera& V = Registro.Lettere[Altro];
			return U.ArrivaUtc != V.ArrivaUtc ? U.ArrivaUtc > V.ArrivaUtc : Uno > Altro;
		});
		return Fuori;
	}

	int32 InViaggioPer(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		int32 Quante = 0;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			Quante += (!L.bFuturo && L.ArrivaUtc > Adesso && PostaStessoNome(L.A, Nome)) ? 1 : 0;
		}
		return Quante;
	}

	int32 InViaggioDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		int32 Quante = 0;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			Quante += (!L.bFuturo && L.ArrivaUtc > Adesso && PostaStessoNome(L.Da, Nome)) ? 1 : 0;
		}
		return Quante;
	}

	FValdorsoLettera* Sua(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		for (FValdorsoLettera& L : Registro.Lettere)
		{
			if (L.Id == Id)
			{
				return (L.ArrivaUtc <= Adesso && PostaStessoNome(L.A, Nome)) ? &L : nullptr;
			}
		}
		return nullptr;
	}

	bool Leggi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso, FValdorsoLetteraAperta& Out, int32 Occhio)
	{
		FValdorsoLettera* L = Sua(Registro, Id, Nome, Adesso);
		if (!L)
		{
			return false;
		}
		Out = FValdorsoLetteraAperta();
		Out.Id = L->Id;
		Out.Da = NomeVisto(*L);
		Out.A = L->A;
		Out.Testo = L->Testo;
		Out.Quando = Quando(L->ScrittaUtc, Adesso);
		Out.bSigilloRottoAdesso = !L->bAperta;
		Out.Sigillo = DescriviSigillo(L->Colore, L->Simbolo, NomeVisto(*L));
		Out.bSospetta = SiNota(*L, Occhio);
		Out.Grafia = Grafia(*L);
		Out.AMano = L->ConsegnataDa;
		Out.bCeraRifatta = NotaCera(*L, Occhio);
		L->bAperta = true;
		return true;
	}

	bool Butta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			if (L.Id == Id)
			{
				if (L.ArrivaUtc > Adesso || !PostaStessoNome(L.A, Nome))
				{
					return false;
				}
				Registro.Lettere.RemoveAt(i);
				return true;
			}
		}
		return false;
	}

	FValdorsoPostaVista Vista(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		FValdorsoPostaVista Fuori;
		Fuori.Nome = Nome;
		for (const int32 i : Arrivate(Registro, Nome, Adesso))
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			FValdorsoLetteraVista& Riga = Fuori.Lettere.AddDefaulted_GetRef();
			Riga.Id = L.Id;
			Riga.Da = NomeVisto(L);
			Riga.Quando = Quando(L.ArrivaUtc, Adesso);
			Riga.bAperta = L.bAperta;
			Riga.Sigillo = DescriviSigillo(L.Colore, L.Simbolo, NomeVisto(L));
			Riga.Grafia = Grafia(L);
			Riga.AMano = L.ConsegnataDa;
		}
		Fuori.InViaggioPerTe = InViaggioPer(Registro, Nome, Adesso);
		Fuori.InViaggioTue = InViaggioDa(Registro, Nome, Adesso);
		Fuori.FuturoTue = FuturoDa(Registro, Nome, Adesso);
		Fuori.Prezzo = ValdorsoMonete::Testo(0, PrezzoGhiande);
		if (const FValdorsoSigillo* Suo = SigilloDi(Registro, Nome))
		{
			Fuori.bHaSigillo = true;
			Fuori.MioColore = Suo->Colore;
			Fuori.MioSimbolo = Suo->Simbolo;
			Fuori.PrezzoSigillo = ValdorsoMonete::Testo(0, PrezzoSigillo);
		}
		else
		{
			Fuori.PrezzoSigillo = TEXT("gratis");
		}
		Fuori.AnelloFalso = AnelloFalsoDi(Registro, Nome);
		Fuori.PrezzoFalso = ValdorsoMonete::Testo(PrezzoFalsoLucio, 0);
		// (29/12) la sacca dei corrieri: prima le sue, poi quelle da portare (al massimo 8 righe)
		Fuori.PagaCorriere = ValdorsoMonete::Testo(PagaCorriereLucio, 0);
		for (const int32 i : InManoDi(Registro, Nome))
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			FValdorsoSaccaVista& V = Fuori.Sacca.AddDefaulted_GetRef();
			V.Id = L.Id;
			V.A = L.A;
			V.Sigillo = DescriviSigillo(L.Colore, L.Simbolo, NomeVisto(L));
			V.bMia = true;
			V.bAperta = L.bRisigillata;
			const int64 Resto = FMath::Max<int64>(0, L.PresaUtc + SecondiConsegna - Adesso);
			V.Scade = Resto < 3600 ? FString::Printf(TEXT("fra %lld minuti"), Resto / 60) : FString::Printf(TEXT("fra %lld ore"), Resto / 3600);
		}
		for (const int32 i : DaPortare(Registro))
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			if (Fuori.Sacca.Num() >= 8 || PostaStessoNome(L.Da, Nome) || PostaStessoNome(L.A, Nome))
			{
				continue;
			}
			FValdorsoSaccaVista& V = Fuori.Sacca.AddDefaulted_GetRef();
			V.Id = L.Id;
			V.A = L.A;
			V.Sigillo = DescriviSigillo(L.Colore, L.Simbolo, NomeVisto(L));
		}
		for (int32 i = Registro.Fogli.Num() - 1; i >= 0; --i)
		{
			const FValdorsoFoglio& F = Registro.Fogli[i];
			const bool bDa = PostaStessoNome(F.Da, Nome);
			const bool bA = !bDa && PostaStessoNome(F.A, Nome);
			if ((!bDa && !bA) || (bDa && F.bButtatoDa) || (bA && F.bButtatoA))
			{
				continue;
			}
			FValdorsoFoglioVista& V = Fuori.Fogli.AddDefaulted_GetRef();
			V.Id = F.Id;
			V.Tipo = F.Tipo;
			V.Da = F.Da;
			V.A = F.A;
			V.bMio = bDa;
			V.Stato = F.Stato;
			V.Lucio = F.Lucio;
			V.Restituito = F.Restituito;
			V.Testo = F.Testo;
			V.bScaduto = Scaduto(F, Adesso);
			if (F.Tipo == FoglioPrestito && F.Stato == FoglioAttivo)
			{
				const int64 Resto = F.ScadenzaUtc - Adesso;
				V.Scadenza = Resto >= 0
					? (Resto < 86400 ? FString(TEXT("entro oggi")) : FString::Printf(TEXT("fra %lld giorni"), Resto / 86400))
					: FString::Printf(TEXT("scaduto %s"), *Quando(F.ScadenzaUtc, Adesso));
			}
			const FValdorsoSigillo* SDa = SigilloDi(Registro, F.Da);
			const FValdorsoSigillo* SA = SigilloDi(Registro, F.A);
			V.SigilloDa = DescriviSigillo(SDa ? SDa->Colore : 0, SDa ? SDa->Simbolo : SenzaSimbolo, F.Da);
			V.SigilloA = DescriviSigillo(SA ? SA->Colore : 0, SA ? SA->Simbolo : SenzaSimbolo, F.A);
			V.Notaio = F.Notaio;
		}
		return Fuori;
	}

	FString Quando(int64 Allora, int64 Adesso)
	{
		const int64 Secondi = FMath::Max<int64>(0, Adesso - Allora);
		if (Secondi < 120)
		{
			return TEXT("poco fa");
		}
		if (Secondi < 3600)
		{
			return FString::Printf(TEXT("%lld minuti fa"), Secondi / 60);
		}
		if (Secondi < 7200)
		{
			return TEXT("un'ora fa");
		}
		if (Secondi < 86400)
		{
			return FString::Printf(TEXT("%lld ore fa"), Secondi / 3600);
		}
		if (Secondi < 172800)
		{
			return TEXT("ieri");
		}
		return FString::Printf(TEXT("%lld giorni fa"), Secondi / 86400);
	}

	FString RegistroInJson(const FValdorsoPostaRegistro& Registro)
	{
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("id"), L.Id);
			Oggetto->SetStringField(TEXT("da"), L.Da);
			Oggetto->SetStringField(TEXT("a"), L.A);
			Oggetto->SetStringField(TEXT("testo"), L.Testo);
			// i secondi come testo: un double non perde niente fino al 2255, ma cosi' si legge meglio
			Oggetto->SetStringField(TEXT("scritta"), LexToString(L.ScrittaUtc));
			Oggetto->SetStringField(TEXT("arriva"), LexToString(L.ArrivaUtc));
			Oggetto->SetBoolField(TEXT("aperta"), L.bAperta);
			Oggetto->SetNumberField(TEXT("colore"), L.Colore);
			Oggetto->SetNumberField(TEXT("simbolo"), L.Simbolo);
			if (!L.Firma.IsEmpty())
			{
				Oggetto->SetStringField(TEXT("firma"), L.Firma);
			}
			if (L.bFuturo)
			{
				Oggetto->SetBoolField(TEXT("futuro"), true);
			}
			if (!L.Scrivano.IsEmpty())
			{
				Oggetto->SetStringField(TEXT("scrivano"), L.Scrivano);
			}
			if (L.bASacca || !L.ConsegnataDa.IsEmpty() || L.bRisigillata)
			{
				Oggetto->SetBoolField(TEXT("sacca"), L.bASacca);
				Oggetto->SetStringField(TEXT("corriere"), L.Corriere);
				Oggetto->SetStringField(TEXT("presa"), LexToString(L.PresaUtc));
				Oggetto->SetNumberField(TEXT("paga"), L.PagaCorriere);
				Oggetto->SetBoolField(TEXT("risigillata"), L.bRisigillata);
				Oggetto->SetStringField(TEXT("consegnata"), L.ConsegnataDa);
			}
			Righe.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		TArray<TSharedPtr<FJsonValue>> Sigilli;
		for (const TPair<FString, FValdorsoSigillo>& S : Registro.Sigilli)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("nome"), S.Key);
			Oggetto->SetNumberField(TEXT("colore"), S.Value.Colore);
			Oggetto->SetNumberField(TEXT("simbolo"), S.Value.Simbolo);
			Sigilli.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		TSharedRef<FJsonObject> Tutto = MakeShared<FJsonObject>();
		Tutto->SetNumberField(TEXT("versione"), 3);
		Tutto->SetArrayField(TEXT("lettere"), Righe);
		Tutto->SetArrayField(TEXT("sigilli"), Sigilli);
		TArray<TSharedPtr<FJsonValue>> Falsi;
		for (const TPair<FString, FString>& F : Registro.Falsi)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("chi"), F.Key);
			Oggetto->SetStringField(TEXT("copia"), F.Value);
			Falsi.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		Tutto->SetArrayField(TEXT("falsi"), Falsi);
		TArray<TSharedPtr<FJsonValue>> Fogli;
		for (const FValdorsoFoglio& F : Registro.Fogli)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("id"), F.Id);
			Oggetto->SetNumberField(TEXT("tipo"), F.Tipo);
			Oggetto->SetStringField(TEXT("da"), F.Da);
			Oggetto->SetStringField(TEXT("a"), F.A);
			Oggetto->SetNumberField(TEXT("stato"), F.Stato);
			Oggetto->SetNumberField(TEXT("lucio"), F.Lucio);
			Oggetto->SetNumberField(TEXT("restituito"), F.Restituito);
			Oggetto->SetStringField(TEXT("scritto"), LexToString(F.ScrittoUtc));
			Oggetto->SetStringField(TEXT("scadenza"), LexToString(F.ScadenzaUtc));
			Oggetto->SetStringField(TEXT("testo"), F.Testo);
			Oggetto->SetBoolField(TEXT("buttato_da"), F.bButtatoDa);
			Oggetto->SetBoolField(TEXT("buttato_a"), F.bButtatoA);
			if (!F.Notaio.IsEmpty())
			{
				Oggetto->SetStringField(TEXT("notaio"), F.Notaio);
			}
			Fogli.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		Tutto->SetArrayField(TEXT("fogli"), Fogli);
		TSharedRef<FJsonObject> Cassa = MakeShared<FJsonObject>();
		for (const TPair<FString, int32>& C : Registro.Cassa)
		{
			Cassa->SetNumberField(C.Key, C.Value);
		}
		Tutto->SetObjectField(TEXT("cassa"), Cassa);
		TSharedRef<FJsonObject> Opere = MakeShared<FJsonObject>();
		for (const TPair<FString, int32>& O : Registro.OpereDaDare)
		{
			Opere->SetNumberField(O.Key, O.Value);
		}
		Tutto->SetObjectField(TEXT("opere"), Opere);
		FString Testo;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Testo);
		FJsonSerializer::Serialize(Tutto, Scrittore);
		return Testo;
	}

	FValdorsoPostaRegistro RegistroDaJson(const FString& Testo)
	{
		FValdorsoPostaRegistro Registro;
		TSharedPtr<FJsonObject> Tutto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		if (Testo.IsEmpty() || !FJsonSerializer::Deserialize(Lettore, Tutto) || !Tutto.IsValid())
		{
			return Registro;
		}
		// (28/12) i sigilli (nei registri della versione 1 non ci sono)
		const TArray<TSharedPtr<FJsonValue>>* Sigilli = nullptr;
		if (Tutto->TryGetArrayField(TEXT("sigilli"), Sigilli) && Sigilli)
		{
			for (const TSharedPtr<FJsonValue>& Valore : *Sigilli)
			{
				const TSharedPtr<FJsonObject>* Oggetto = nullptr;
				if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
				{
					continue;
				}
				FString Nome;
				int32 Colore = 0, Simbolo = 0;
				(*Oggetto)->TryGetStringField(TEXT("nome"), Nome);
				(*Oggetto)->TryGetNumberField(TEXT("colore"), Colore);
				(*Oggetto)->TryGetNumberField(TEXT("simbolo"), Simbolo);
				if (Colore >= 0 && Simbolo >= 0)
				{
					FaiSigillo(Registro, Nome, static_cast<uint8>(FMath::Min(Colore, 255)), static_cast<uint8>(FMath::Min(Simbolo, 255)));
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Falsi = nullptr;
		if (Tutto->TryGetArrayField(TEXT("falsi"), Falsi) && Falsi)
		{
			for (const TSharedPtr<FJsonValue>& Valore : *Falsi)
			{
				const TSharedPtr<FJsonObject>* Oggetto = nullptr;
				if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
				{
					continue;
				}
				FString Chi, Copia;
				(*Oggetto)->TryGetStringField(TEXT("chi"), Chi);
				(*Oggetto)->TryGetStringField(TEXT("copia"), Copia);
				FaiAnelloFalso(Registro, Chi, Copia);
			}
		}
		// (28/12 notte) i fogli e la cassa (dalla versione 3)
		const TArray<TSharedPtr<FJsonValue>>* Fogli = nullptr;
		if (Tutto->TryGetArrayField(TEXT("fogli"), Fogli) && Fogli)
		{
			for (const TSharedPtr<FJsonValue>& Valore : *Fogli)
			{
				const TSharedPtr<FJsonObject>* Oggetto = nullptr;
				if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
				{
					continue;
				}
				FValdorsoFoglio F;
				int32 Tipo = 0, Stato = 0;
				FString Scritto, Scadenza;
				(*Oggetto)->TryGetStringField(TEXT("id"), F.Id);
				(*Oggetto)->TryGetNumberField(TEXT("tipo"), Tipo);
				(*Oggetto)->TryGetStringField(TEXT("da"), F.Da);
				(*Oggetto)->TryGetStringField(TEXT("a"), F.A);
				(*Oggetto)->TryGetNumberField(TEXT("stato"), Stato);
				(*Oggetto)->TryGetNumberField(TEXT("lucio"), F.Lucio);
				(*Oggetto)->TryGetNumberField(TEXT("restituito"), F.Restituito);
				(*Oggetto)->TryGetStringField(TEXT("scritto"), Scritto);
				(*Oggetto)->TryGetStringField(TEXT("scadenza"), Scadenza);
				(*Oggetto)->TryGetStringField(TEXT("testo"), F.Testo);
				(*Oggetto)->TryGetBoolField(TEXT("buttato_da"), F.bButtatoDa);
				(*Oggetto)->TryGetBoolField(TEXT("buttato_a"), F.bButtatoA);
				(*Oggetto)->TryGetStringField(TEXT("notaio"), F.Notaio);
				LexFromString(F.ScrittoUtc, *Scritto);
				LexFromString(F.ScadenzaUtc, *Scadenza);
				F.Tipo = Tipo == FoglioAccordo ? FoglioAccordo : FoglioPrestito;
				F.Stato = static_cast<uint8>(FMath::Clamp(Stato, 0, static_cast<int32>(FoglioAnnullato)));
				F.Lucio = FMath::Clamp(F.Lucio, 0, PrestitoMassimoLucio);
				F.Restituito = FMath::Clamp(F.Restituito, 0, F.Lucio);
				if (F.Id.IsEmpty() || F.Da.IsEmpty() || F.A.IsEmpty())
				{
					continue;
				}
				Registro.Fogli.Add(MoveTemp(F));
			}
		}
		const TSharedPtr<FJsonObject>* Opere = nullptr;
		if (Tutto->TryGetObjectField(TEXT("opere"), Opere) && Opere && Opere->IsValid())
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& O : (*Opere)->Values)
			{
				double Quante = 0.0;
				if (O.Value.IsValid() && O.Value->TryGetNumber(Quante) && Quante >= 1.0)
				{
					Registro.OpereDaDare.FindOrAdd(O.Key.ToLower()) += FMath::Min(static_cast<int32>(Quante), 1000);
				}
			}
		}
		const TSharedPtr<FJsonObject>* Cassa = nullptr;
		if (Tutto->TryGetObjectField(TEXT("cassa"), Cassa) && Cassa && Cassa->IsValid())
		{
			for (const TPair<FString, TSharedPtr<FJsonValue>>& C : (*Cassa)->Values)
			{
				double Quanto = 0.0;
				if (C.Value.IsValid() && C.Value->TryGetNumber(Quanto))
				{
					InCassa(Registro, C.Key, FMath::Clamp(static_cast<int32>(Quanto), 0, 1000000));
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Righe = nullptr;
		if (!Tutto->TryGetArrayField(TEXT("lettere"), Righe) || !Righe)
		{
			return Registro;
		}
		for (const TSharedPtr<FJsonValue>& Valore : *Righe)
		{
			const TSharedPtr<FJsonObject>* Oggetto = nullptr;
			if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
			{
				continue;
			}
			FValdorsoLettera L;
			FString Scritta, Arriva;
			(*Oggetto)->TryGetStringField(TEXT("id"), L.Id);
			(*Oggetto)->TryGetStringField(TEXT("da"), L.Da);
			(*Oggetto)->TryGetStringField(TEXT("a"), L.A);
			(*Oggetto)->TryGetStringField(TEXT("testo"), L.Testo);
			(*Oggetto)->TryGetStringField(TEXT("scritta"), Scritta);
			(*Oggetto)->TryGetStringField(TEXT("arriva"), Arriva);
			(*Oggetto)->TryGetBoolField(TEXT("aperta"), L.bAperta);
			int32 Colore = 0, Simbolo = SenzaSimbolo;
			(*Oggetto)->TryGetNumberField(TEXT("colore"), Colore);
			(*Oggetto)->TryGetNumberField(TEXT("simbolo"), Simbolo);
			L.Colore = static_cast<uint8>(FMath::Clamp(Colore, 0, NumeroColori - 1));
			L.Simbolo = (Simbolo >= 0 && Simbolo < NumeroSimboli) ? static_cast<uint8>(Simbolo) : SenzaSimbolo;
			(*Oggetto)->TryGetStringField(TEXT("firma"), L.Firma);
			(*Oggetto)->TryGetBoolField(TEXT("futuro"), L.bFuturo);
			(*Oggetto)->TryGetStringField(TEXT("scrivano"), L.Scrivano);
			FString Presa;
			(*Oggetto)->TryGetBoolField(TEXT("sacca"), L.bASacca);
			(*Oggetto)->TryGetStringField(TEXT("corriere"), L.Corriere);
			(*Oggetto)->TryGetStringField(TEXT("presa"), Presa);
			(*Oggetto)->TryGetNumberField(TEXT("paga"), L.PagaCorriere);
			(*Oggetto)->TryGetBoolField(TEXT("risigillata"), L.bRisigillata);
			(*Oggetto)->TryGetStringField(TEXT("consegnata"), L.ConsegnataDa);
			LexFromString(L.PresaUtc, *Presa);
			L.PagaCorriere = FMath::Clamp(L.PagaCorriere, 0, 1000);
			LexFromString(L.ScrittaUtc, *Scritta);
			LexFromString(L.ArrivaUtc, *Arriva);
			// le stesse regole di quando si scrive: niente righe storte
			L.Testo = Pulisci(L.Testo);
			if (L.Id.IsEmpty() || L.Da.IsEmpty() || L.A.IsEmpty() || L.Testo.IsEmpty())
			{
				continue;
			}
			Registro.Lettere.Add(MoveTemp(L));
		}
		return Registro;
	}
}

namespace
{
	/** Il registro della posta in memoria, e il file da cui viene (se il mondo cambia cartella si rilegge). */
	FValdorsoPostaRegistro PostaRegistro;
	FString PostaRegistroFile;
	bool bPostaRegistroLetto = false;

	FString PostaFile(const UWorld* Mondo)
	{
		const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo);
		const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
		return FPaths::ProjectSavedDir() / Cartella / TEXT("Posta.json");
	}
}

namespace ValdorsoPosta
{
	FValdorsoPostaRegistro& Registro(const UWorld* Mondo)
	{
		const FString File = PostaFile(Mondo);
		if (!bPostaRegistroLetto || File != PostaRegistroFile)
		{
			bPostaRegistroLetto = true;
			PostaRegistroFile = File;
			FString Testo;
			FFileHelper::LoadFileToString(Testo, *File);
			PostaRegistro = RegistroDaJson(Testo);
		}
		return PostaRegistro;
	}

	void Salva(const UWorld* Mondo)
	{
		const FString File = PostaFile(Mondo);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		if (!FFileHelper::SaveStringToFile(RegistroInJson(Registro(Mondo)), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Posta: non riesco a scrivere il registro della posta in %s"), *File);
		}
	}

	bool AllaPosta(const APawn* Chi)
	{
		UWorld* Mondo = Chi ? Chi->GetWorld() : nullptr;
		if (!Mondo)
		{
			return false;
		}
		const FName Dialogo(DialogoPosta);
		bool bGemmaC = false;
		for (TActorIterator<AValdorsoPNG> It(Mondo); It; ++It)
		{
			if (!*It || It->Dialogo != Dialogo || It->Via())
			{
				continue;
			}
			bGemmaC = true;
			if (FVector::Dist(It->GetActorLocation(), Chi->GetActorLocation()) <= RaggioPosta)
			{
				return true;
			}
		}
		// in una mappa di prova senza Gemma la posta vale dappertutto
		return !bGemmaC && Mondo->IsPlayInEditor();
	}
}

#undef LOCTEXT_NAMESPACE
