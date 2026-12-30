// Valdorso - Casa mia: le case dei coloni (v0.2.11 voce 1, 29/12/2026). Scritto da Claude. Vedi ValdorsoCase.h.

#include "ValdorsoCase.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoArredi.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoMonete.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

#define LOCTEXT_NAMESPACE "ValdorsoCase"

namespace
{
	bool CaseStessoNome(const FString& Uno, const FString& Altro)
	{
		return !Uno.IsEmpty() && Uno.TrimStartAndEnd().Equals(Altro.TrimStartAndEnd(), ESearchCase::IgnoreCase);
	}

	const TCHAR* CaseNumero(int32 N)
	{
		static const TCHAR* Nomi[] = { TEXT("prima"), TEXT("seconda"), TEXT("terza"), TEXT("quarta"), TEXT("quinta"),
			TEXT("sesta"), TEXT("settima"), TEXT("ottava"), TEXT("nona"), TEXT("decima") };
		return N >= 1 && N <= 10 ? Nomi[N - 1] : nullptr;
	}
}

namespace ValdorsoCase
{
	FString NomeBello(const FString& Casa)
	{
		// Casa_<Zona>_<N> (o Casa_<Zona><N>: Casa_Ponte_O1)
		FString Resto = Casa;
		if (!Resto.RemoveFromStart(TEXT("Casa_")))
		{
			return Casa.Replace(TEXT("_"), TEXT(" "));
		}
		int32 Fine = Resto.Len();
		while (Fine > 0 && FChar::IsDigit(Resto[Fine - 1]))
		{
			--Fine;
		}
		const int32 N = Fine < Resto.Len() ? FCString::Atoi(*Resto.Mid(Fine)) : 0;
		FString Zona = Resto.Left(Fine);
		Zona.RemoveFromEnd(TEXT("_"));
		static const TMap<FString, FString> Zone = {
			{ TEXT("Nord"), TEXT("a nord della piazza") }, { TEXT("Sud"), TEXT("a sud della piazza") },
			{ TEXT("Est"), TEXT("a est della piazza") }, { TEXT("Ponte_O"), TEXT("al ponte, sulla riva ovest") },
			{ TEXT("Ponte_E"), TEXT("al ponte, sulla riva est") }, { TEXT("Vicolo_E"), TEXT("nel vicolo est") },
			{ TEXT("Vicolo_O"), TEXT("nel vicolo ovest") }, { TEXT("Vicolo_N"), TEXT("nel vicolo nord") },
			{ TEXT("Artigiani"), TEXT("nella via degli artigiani") }, { TEXT("Sud_Vicolo"), TEXT("nel vicolo a sud") },
			{ TEXT("Anello"), TEXT("sull'anello") } };
		const FString* Dove = Zone.Find(Zona);
		const FString Base = FString::Printf(TEXT("la casa %s"), Dove ? **Dove : *Zona.Replace(TEXT("_"), TEXT(" ")).ToLower());
		if (N <= 0)
		{
			return Base;
		}
		const TCHAR* Quale = CaseNumero(N);
		return Quale ? FString::Printf(TEXT("%s, la %s"), *Base, Quale) : FString::Printf(TEXT("%s, numero %d"), *Base, N);
	}

	FString CasaDaEtichetta(const FString& Etichetta)
	{
		FString Nome = Etichetta.TrimStartAndEnd();
		Nome.RemoveFromEnd(TEXT(" porta"));
		Nome.RemoveFromEnd(TEXT(" (fase 3)"));
		Nome.RemoveFromEnd(TEXT(" (fase 2)"));
		return Nome.TrimStartAndEnd();
	}

	int32 Tassa(int32 Prezzo)
	{
		return FMath::Max(1, Prezzo * TassaPercento / 100);
	}

	int32 PerSettimana(const FValdorsoCasa& C)
	{
		return C.bComprata ? Tassa(C.Prezzo) : FMath::Max(1, C.Affitto);
	}

	FValdorsoCasa* DiCasa(FValdorsoCaseRegistro& Registro, const FString& Casa)
	{
		for (FValdorsoCasa& C : Registro.Case)
		{
			if (C.Casa == Casa)
			{
				return &C;
			}
		}
		return nullptr;
	}

	const FValdorsoCasa* DiCasa(const FValdorsoCaseRegistro& Registro, const FString& Casa)
	{
		return DiCasa(const_cast<FValdorsoCaseRegistro&>(Registro), Casa);
	}

	FValdorsoCasa* CasaDi(FValdorsoCaseRegistro& Registro, const FString& Nome)
	{
		for (FValdorsoCasa& C : Registro.Case)
		{
			if (CaseStessoNome(C.Padrone, Nome))
			{
				return &C;
			}
		}
		return nullptr;
	}

	const FValdorsoCasa* CasaDi(const FValdorsoCaseRegistro& Registro, const FString& Nome)
	{
		return CasaDi(const_cast<FValdorsoCaseRegistro&>(Registro), Nome);
	}

	FText PercheNoPrendi(const FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome)
	{
		if (Casa.IsEmpty() || Nome.TrimStartAndEnd().IsEmpty())
		{
			return LOCTEXT("NoCasa", "Questa non e' una casa che si vende.");
		}
		if (DiCasa(Registro, Casa))
		{
			return LOCTEXT("GiaPresa", "La casa e' gia' di qualcun altro.");
		}
		if (CasaDi(Registro, Nome))
		{
			return LOCTEXT("GiaUna", "Hai gia' una casa: una sola per colono. Per prenderne un'altra lascia prima la tua.");
		}
		return FText::GetEmpty();
	}

	namespace
	{
		FValdorsoCasa& Nuova(FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome, int32 Prezzo, int32 Affitto, int64 Adesso)
		{
			FValdorsoCasa& C = Registro.Case.AddDefaulted_GetRef();
			C.Casa = Casa;
			C.Padrone = Nome.TrimStartAndEnd();
			C.Prezzo = FMath::Max(1, Prezzo);
			C.Affitto = FMath::Max(1, Affitto);
			C.DaUtc = Adesso;
			return C;
		}
	}

	bool Compra(FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome, int32 Prezzo, int32 Affitto, int64 Adesso)
	{
		if (!PercheNoPrendi(Registro, Casa, Nome).IsEmpty())
		{
			return false;
		}
		FValdorsoCasa& C = Nuova(Registro, Casa, Nome, Prezzo, Affitto, Adesso);
		C.bComprata = true;
		// la prima settimana di tassa e' compresa nel prezzo
		C.PagataFinoUtc = Adesso + SecondiSettimana;
		return true;
	}

	bool Affitta(FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome, int32 Prezzo, int32 Affitto, int32 Settimane, int64 Adesso)
	{
		if (Settimane < 1 || Settimane > SettimaneAvanti || !PercheNoPrendi(Registro, Casa, Nome).IsEmpty())
		{
			return false;
		}
		FValdorsoCasa& C = Nuova(Registro, Casa, Nome, Prezzo, Affitto, Adesso);
		C.bComprata = false;
		C.PagataFinoUtc = Adesso + Settimane * SecondiSettimana;
		return true;
	}

	int32 Arretrate(const FValdorsoCasa& C, int64 Adesso)
	{
		if (Adesso <= C.PagataFinoUtc)
		{
			return 0;
		}
		return static_cast<int32>((Adesso - C.PagataFinoUtc + SecondiSettimana - 1) / SecondiSettimana);
	}

	int32 PuoPagare(const FValdorsoCasa& C, int64 Adesso)
	{
		// si arriva al massimo a SettimaneAvanti settimane da adesso (le arretrate si pagano tutte)
		const int64 Limite = Adesso + SettimaneAvanti * SecondiSettimana;
		if (C.PagataFinoUtc >= Limite)
		{
			return 0;
		}
		return static_cast<int32>((Limite - C.PagataFinoUtc) / SecondiSettimana);
	}

	bool Paga(FValdorsoCasa& C, int32 Settimane, int64 Adesso)
	{
		if (Settimane < 1 || Settimane > PuoPagare(C, Adesso))
		{
			return false;
		}
		C.PagataFinoUtc += Settimane * SecondiSettimana;
		return true;
	}

	FText PercheNoOspite(const FValdorsoCasa& C, const FString& Ospite)
	{
		const FString Nome = Ospite.TrimStartAndEnd();
		if (Nome.IsEmpty())
		{
			return LOCTEXT("OspiteVuoto", "Scrivi il nome dell'ospite, come sulla sua tessera.");
		}
		if (CaseStessoNome(C.Padrone, Nome))
		{
			return LOCTEXT("OspiteTu", "La casa e' gia' tua.");
		}
		for (const FString& Gia : C.Ospiti)
		{
			if (CaseStessoNome(Gia, Nome))
			{
				return LOCTEXT("OspiteGia", "E' gia' tuo ospite.");
			}
		}
		if (C.Ospiti.Num() >= OspitiMassimi)
		{
			return FText::Format(LOCTEXT("OspitiTroppi", "Al massimo {0} ospiti: togline uno."), FText::AsNumber(OspitiMassimi));
		}
		return FText::GetEmpty();
	}

	bool AggiungiOspite(FValdorsoCasa& C, const FString& Ospite)
	{
		if (!PercheNoOspite(C, Ospite).IsEmpty())
		{
			return false;
		}
		C.Ospiti.Add(Ospite.TrimStartAndEnd());
		return true;
	}

	bool TogliOspite(FValdorsoCasa& C, const FString& Ospite)
	{
		return C.Ospiti.RemoveAll([&Ospite](const FString& Uno) { return CaseStessoNome(Uno, Ospite); }) > 0;
	}

	int32 Arredo(const FValdorsoCasa& C, int32 Ruolo)
	{
		return C.Arredi.IsValidIndex(Ruolo) ? FMath::Clamp<int32>(C.Arredi[Ruolo], 0, ValdorsoArredi::NumeroVersioni) : 0;
	}

	int32 MettiArredo(FValdorsoCasa& C, int32 Ruolo, int32 Versione)
	{
		if (Ruolo < 0 || Ruolo >= ValdorsoArredi::NumeroRuoli || Versione < 0 || Versione > ValdorsoArredi::NumeroVersioni)
		{
			return -1;
		}
		if (C.Arredi.Num() < ValdorsoArredi::NumeroRuoli)
		{
			C.Arredi.SetNumZeroed(ValdorsoArredi::NumeroRuoli);
		}
		const int32 Prima = C.Arredi[Ruolo];
		C.Arredi[Ruolo] = static_cast<uint8>(Versione);
		return Prima;
	}

	int32 RipresaArredi(const FValdorsoCasa& C)
	{
		int32 Valore = 0;
		for (int32 R = 0; R < ValdorsoArredi::NumeroRuoli; ++R)
		{
			Valore += ValdorsoArredi::Prezzo(R, Arredo(C, R));
		}
		return Valore / 2;
	}

	float ProbabilitaIncendio(int32 VersioneCamino)
	{
		return VersioneCamino <= 1 ? 0.04f : (VersioneCamino == 2 ? 0.02f : 0.01f);
	}

	FText PercheNoCamino(const FValdorsoCasa& C)
	{
		if (Arredo(C, ValdorsoArredi::IndiceRuolo(TEXT("Camino"))) <= 0)
		{
			return LOCTEXT("SenzaCamino", "Non c'e' un camino: lo porta il falegname (/casa).");
		}
		if (C.Danni >= DanniBruciata)
		{
			return LOCTEXT("CaminoBruciato", "La casa e' bruciata: prima va riparata (/casa).");
		}
		if (C.Fuoco > 0)
		{
			return LOCTEXT("CaminoIncendio", "La casa sta bruciando!");
		}
		return FText::GetEmpty();
	}

	bool Camino(FValdorsoCasa& C, bool bAccendi, int64 Adesso)
	{
		if (!bAccendi)
		{
			C.bCaminoAcceso = false;
			return true;
		}
		if (!PercheNoCamino(C).IsEmpty())
		{
			return false;
		}
		if (!C.bCaminoAcceso)
		{
			C.bCaminoAcceso = true;
			C.CaminoDaUtc = Adesso;
		}
		return true;
	}

	bool GiroFuoco(FValdorsoCaseRegistro& Registro, int64 Adesso, TFunctionRef<bool(const FValdorsoCasa&)> QualcunoDentro,
		TFunctionRef<float()> Caso, TArray<FValdorsoCasaIncendio>& Out)
	{
		bool bCambiato = false;
		const int32 Camini = ValdorsoArredi::IndiceRuolo(TEXT("Camino"));
		for (FValdorsoCasa& C : Registro.Case)
		{
			if (C.Fuoco > 0)
			{
				C.Fuoco = FMath::Min(100, C.Fuoco + FuocoPerGiro);
				C.Danni = FMath::Min(100, C.Danni + DanniPerGiro);
				bCambiato = true;
				if (C.Fuoco >= 100)
				{
					// bruciata: il fuoco finisce da solo, i mobili scendono di una versione
					C.Fuoco = 0;
					C.Danni = 100;
					C.bCaminoAcceso = false;
					for (int32 R = 0; R < ValdorsoArredi::NumeroRuoli; ++R)
					{
						MettiArredo(C, R, FMath::Max(0, Arredo(C, R) - 1));
					}
					FValdorsoCasaIncendio& I = Out.AddDefaulted_GetRef();
					I.Casa = C.Casa;
					I.Padrone = C.Padrone;
					I.bBruciata = true;
				}
				continue;
			}
			if (!C.bCaminoAcceso || Adesso - C.CaminoDaUtc < MinutiDaSolo * 60 || QualcunoDentro(C))
			{
				continue;
			}
			if (Caso() < ProbabilitaIncendio(Arredo(C, Camini)))
			{
				C.Fuoco = FuocoPerGiro;
				bCambiato = true;
				FValdorsoCasaIncendio& I = Out.AddDefaulted_GetRef();
				I.Casa = C.Casa;
				I.Padrone = C.Padrone;
				I.bScoppiato = true;
			}
		}
		return bCambiato;
	}

	bool Getta(FValdorsoCasa& C)
	{
		if (C.Fuoco <= 0)
		{
			return false;
		}
		C.Fuoco = FMath::Max(0, C.Fuoco - AcquaPerSecchio);
		if (C.Fuoco == 0)
		{
			C.bCaminoAcceso = false;
			return true;
		}
		return false;
	}

	int32 CostoRiparazione(const FValdorsoCasa& C)
	{
		return C.Danni <= 0 ? 0 : FMath::Max(1, C.Danni * FMath::Max(C.Prezzo, PrezzoDiSerie) / 200);
	}

	void Ripara(FValdorsoCasa& C)
	{
		C.Danni = 0;
	}

	int32 Lascia(FValdorsoCaseRegistro& Registro, const FString& Nome)
	{
		for (int32 i = 0; i < Registro.Case.Num(); ++i)
		{
			if (CaseStessoNome(Registro.Case[i].Padrone, Nome))
			{
				const int32 Rimborso = (Registro.Case[i].bComprata ? Registro.Case[i].Prezzo / 2 : 0) + RipresaArredi(Registro.Case[i]);
				Registro.Case.RemoveAt(i);
				return Rimborso;
			}
		}
		return -1;
	}

	bool PuoEntrare(const FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome)
	{
		const FValdorsoCasa* C = DiCasa(Registro, Casa);
		if (!C)
		{
			return false;
		}
		if (CaseStessoNome(C->Padrone, Nome))
		{
			return true;
		}
		for (const FString& Ospite : C->Ospiti)
		{
			if (CaseStessoNome(Ospite, Nome))
			{
				return true;
			}
		}
		return false;
	}

	int32 Scadute(FValdorsoCaseRegistro& Registro, int64 Adesso, TArray<FValdorsoCasaFinita>& Out)
	{
		int32 Quante = 0;
		for (int32 i = Registro.Case.Num() - 1; i >= 0; --i)
		{
			const FValdorsoCasa& C = Registro.Case[i];
			const bool bFinita = C.bComprata ? Adesso > C.PagataFinoUtc + SettimaneArretrate * SecondiSettimana
				: Adesso > C.PagataFinoUtc + SecondiGrazia;
			if (!bFinita)
			{
				continue;
			}
			FValdorsoCasaFinita& F = Out.AddDefaulted_GetRef();
			F.Casa = C.Casa;
			F.Padrone = C.Padrone;
			F.bPignorata = C.bComprata;
			F.Rimborso = (C.bComprata ? C.Prezzo / 2 : 0) + RipresaArredi(C);
			Registro.Case.RemoveAt(i);
			++Quante;
		}
		return Quante;
	}

	FString Giorno(int64 Utc)
	{
		static const TCHAR* Mesi[] = { TEXT("gennaio"), TEXT("febbraio"), TEXT("marzo"), TEXT("aprile"), TEXT("maggio"),
			TEXT("giugno"), TEXT("luglio"), TEXT("agosto"), TEXT("settembre"), TEXT("ottobre"), TEXT("novembre"), TEXT("dicembre") };
		const FDateTime Data = FDateTime::FromUnixTimestamp(Utc);
		return FString::Printf(TEXT("%d %s"), Data.GetDay(), Mesi[FMath::Clamp(Data.GetMonth(), 1, 12) - 1]);
	}

	FValdorsoCasaVista VistaSua(const FValdorsoCasa& C, int64 Adesso)
	{
		FValdorsoCasaVista V;
		V.Casa = C.Casa;
		V.NomeBello = NomeBello(C.Casa);
		V.bMia = true;
		V.bComprata = C.bComprata;
		V.Prezzo = ValdorsoMonete::Testo(C.Prezzo, 0);
		V.Affitto = ValdorsoMonete::Testo(C.Affitto, 0);
		V.Tassa = ValdorsoMonete::Testo(Tassa(C.Prezzo), 0);
		V.Settimana = ValdorsoMonete::Testo(PerSettimana(C), 0);
		V.Arretrate = Arretrate(C, Adesso);
		V.PuoPagare = PuoPagare(C, Adesso);
		V.Pagata = V.Arretrate > 0
			? FString::Printf(TEXT("da pagare da %d settiman%s"), V.Arretrate, V.Arretrate == 1 ? TEXT("a") : TEXT("e"))
			: FString::Printf(TEXT("pagata fino al %s"), *Giorno(C.PagataFinoUtc));
		V.Ospiti = C.Ospiti;
		V.Rimborso = ValdorsoMonete::Testo((C.bComprata ? C.Prezzo / 2 : 0) + RipresaArredi(C), 0);
		V.bCaminoAcceso = C.bCaminoAcceso;
		V.Fuoco = C.Fuoco;
		V.Danni = C.Danni;
		V.Riparazione = ValdorsoMonete::Testo(CostoRiparazione(C), 0);
		V.Arredi.SetNumZeroed(ValdorsoArredi::NumeroRuoli);
		for (int32 R = 0; R < ValdorsoArredi::NumeroRuoli; ++R)
		{
			V.Arredi[R] = static_cast<uint8>(Arredo(C, R));
		}
		return V;
	}

	FValdorsoCasaVista VistaLibera(const FString& Casa, int32 Prezzo, int32 Affitto)
	{
		FValdorsoCasaVista V;
		V.Casa = Casa;
		V.NomeBello = NomeBello(Casa);
		V.bLibera = true;
		V.Prezzo = ValdorsoMonete::Testo(Prezzo, 0);
		V.Affitto = ValdorsoMonete::Testo(Affitto, 0);
		V.Tassa = ValdorsoMonete::Testo(Tassa(Prezzo), 0);
		return V;
	}

	FString RegistroInJson(const FValdorsoCaseRegistro& Registro)
	{
		TSharedRef<FJsonObject> Tutto = MakeShared<FJsonObject>();
		Tutto->SetNumberField(TEXT("versione"), 1);
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (const FValdorsoCasa& C : Registro.Case)
		{
			TSharedRef<FJsonObject> O = MakeShared<FJsonObject>();
			O->SetStringField(TEXT("casa"), C.Casa);
			O->SetStringField(TEXT("padrone"), C.Padrone);
			O->SetBoolField(TEXT("comprata"), C.bComprata);
			O->SetNumberField(TEXT("prezzo"), C.Prezzo);
			O->SetNumberField(TEXT("affitto"), C.Affitto);
			O->SetStringField(TEXT("da"), LexToString(C.DaUtc));
			O->SetStringField(TEXT("pagata"), LexToString(C.PagataFinoUtc));
			TArray<TSharedPtr<FJsonValue>> Ospiti;
			for (const FString& Ospite : C.Ospiti)
			{
				Ospiti.Add(MakeShared<FJsonValueString>(Ospite));
			}
			O->SetArrayField(TEXT("ospiti"), Ospiti);
			TArray<TSharedPtr<FJsonValue>> Mobili;
			for (int32 R = 0; R < ValdorsoArredi::NumeroRuoli; ++R)
			{
				Mobili.Add(MakeShared<FJsonValueNumber>(Arredo(C, R)));
			}
			O->SetArrayField(TEXT("arredi"), Mobili);
			O->SetBoolField(TEXT("camino"), C.bCaminoAcceso);
			O->SetStringField(TEXT("camino_da"), LexToString(C.CaminoDaUtc));
			O->SetNumberField(TEXT("fuoco"), C.Fuoco);
			O->SetNumberField(TEXT("danni"), C.Danni);
			Righe.Add(MakeShared<FJsonValueObject>(O));
		}
		Tutto->SetArrayField(TEXT("case"), Righe);
		FString Testo;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Testo);
		FJsonSerializer::Serialize(Tutto, Scrittore);
		return Testo;
	}

	FValdorsoCaseRegistro RegistroDaJson(const FString& Testo)
	{
		FValdorsoCaseRegistro Registro;
		TSharedPtr<FJsonObject> Tutto;
		const TSharedRef<TJsonReader<>> Lettore = TJsonReaderFactory<>::Create(Testo);
		if (Testo.IsEmpty() || !FJsonSerializer::Deserialize(Lettore, Tutto) || !Tutto.IsValid())
		{
			return Registro;
		}
		const TArray<TSharedPtr<FJsonValue>>* Righe = nullptr;
		if (!Tutto->TryGetArrayField(TEXT("case"), Righe) || !Righe)
		{
			return Registro;
		}
		for (const TSharedPtr<FJsonValue>& Riga : *Righe)
		{
			const TSharedPtr<FJsonObject>* O = nullptr;
			if (!Riga.IsValid() || !Riga->TryGetObject(O) || !O || !O->IsValid())
			{
				continue;
			}
			FValdorsoCasa C;
			FString Da, Pagata;
			(*O)->TryGetStringField(TEXT("casa"), C.Casa);
			(*O)->TryGetStringField(TEXT("padrone"), C.Padrone);
			(*O)->TryGetBoolField(TEXT("comprata"), C.bComprata);
			(*O)->TryGetNumberField(TEXT("prezzo"), C.Prezzo);
			(*O)->TryGetNumberField(TEXT("affitto"), C.Affitto);
			(*O)->TryGetStringField(TEXT("da"), Da);
			(*O)->TryGetStringField(TEXT("pagata"), Pagata);
			LexFromString(C.DaUtc, *Da);
			LexFromString(C.PagataFinoUtc, *Pagata);
			const TArray<TSharedPtr<FJsonValue>>* Ospiti = nullptr;
			if ((*O)->TryGetArrayField(TEXT("ospiti"), Ospiti) && Ospiti)
			{
				for (const TSharedPtr<FJsonValue>& Ospite : *Ospiti)
				{
					FString Nome;
					if (Ospite.IsValid() && Ospite->TryGetString(Nome) && !Nome.IsEmpty() && C.Ospiti.Num() < OspitiMassimi)
					{
						C.Ospiti.Add(Nome);
					}
				}
			}
			const TArray<TSharedPtr<FJsonValue>>* Mobili = nullptr;
			if ((*O)->TryGetArrayField(TEXT("arredi"), Mobili) && Mobili)
			{
				for (int32 R = 0; R < Mobili->Num() && R < ValdorsoArredi::NumeroRuoli; ++R)
				{
					double V = 0.0;
					if ((*Mobili)[R].IsValid() && (*Mobili)[R]->TryGetNumber(V))
					{
						MettiArredo(C, R, FMath::Clamp(static_cast<int32>(V), 0, ValdorsoArredi::NumeroVersioni));
					}
				}
			}
			FString CaminoDa;
			(*O)->TryGetBoolField(TEXT("camino"), C.bCaminoAcceso);
			(*O)->TryGetStringField(TEXT("camino_da"), CaminoDa);
			LexFromString(C.CaminoDaUtc, *CaminoDa);
			(*O)->TryGetNumberField(TEXT("fuoco"), C.Fuoco);
			(*O)->TryGetNumberField(TEXT("danni"), C.Danni);
			C.Fuoco = FMath::Clamp(C.Fuoco, 0, 100);
			C.Danni = FMath::Clamp(C.Danni, 0, 100);
			C.Prezzo = FMath::Clamp(C.Prezzo, 1, 1000000);
			C.Affitto = FMath::Clamp(C.Affitto, 1, 100000);
			// una riga senza casa o senza padrone, o una casa due volte, o un padrone con due case: si salta
			if (C.Casa.IsEmpty() || C.Padrone.IsEmpty() || DiCasa(Registro, C.Casa) || CasaDi(Registro, C.Padrone))
			{
				continue;
			}
			Registro.Case.Add(MoveTemp(C));
		}
		return Registro;
	}
}

namespace
{
	FValdorsoCaseRegistro CaseRegistro;
	FString CaseRegistroFile;
	bool bCaseRegistroLetto = false;

	FString CaseFile(const UWorld* Mondo)
	{
		const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo);
		const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
		return FPaths::ProjectSavedDir() / Cartella / TEXT("Case.json");
	}
}

namespace ValdorsoCase
{
	FValdorsoCaseRegistro& Registro(const UWorld* Mondo)
	{
		const FString File = CaseFile(Mondo);
		if (!bCaseRegistroLetto || File != CaseRegistroFile)
		{
			bCaseRegistroLetto = true;
			CaseRegistroFile = File;
			FString Testo;
			FFileHelper::LoadFileToString(Testo, *File);
			CaseRegistro = RegistroDaJson(Testo);
		}
		return CaseRegistro;
	}

	void Salva(const UWorld* Mondo)
	{
		const FString File = CaseFile(Mondo);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		if (!FFileHelper::SaveStringToFile(RegistroInJson(Registro(Mondo)), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Case: non riesco a scrivere il registro delle case in %s"), *File);
		}
	}

	AValdorsoPorta* PortaDi(UWorld* Mondo, const FString& Casa)
	{
		if (!Mondo || Casa.IsEmpty())
		{
			return nullptr;
		}
		for (TActorIterator<AValdorsoPorta> It(Mondo); It; ++It)
		{
			if (*It && It->Casa == Casa)
			{
				if (!It->IsHidden())
				{
					return *It;
				}
			}
		}
		// (le case di una fase che non c'e' hanno la porta nascosta: non si vendono)
		return nullptr;
	}

	void AggiornaPorte(UWorld* Mondo, const FString& Casa)
	{
		if (!Mondo || Casa.IsEmpty())
		{
			return;
		}
		const FValdorsoCasa* C = DiCasa(Registro(Mondo), Casa);
		for (TActorIterator<AValdorsoPorta> It(Mondo); It; ++It)
		{
			if (*It && It->Casa == Casa)
			{
				It->CasaPadrone = C ? C->Padrone : FString();
				It->CasaOspiti = C ? C->Ospiti : TArray<FString>();
				It->CasaFuoco = static_cast<uint8>(C ? C->Fuoco : 0);
				It->CasaDanni = static_cast<uint8>(C ? C->Danni : 0);
				It->ForceNetUpdate();
			}
		}
		// (30/12) i mobili nei posti
		for (TActorIterator<AValdorsoPostoArredo> It(Mondo); It; ++It)
		{
			if (*It && It->Casa == Casa)
			{
				It->MettiVersione(static_cast<uint8>(C ? Arredo(*C, ValdorsoArredi::IndiceRuolo(It->Ruolo.ToString())) : 0));
				It->MettiFuoco(C && C->bCaminoAcceso, C && C->Danni >= DanniBruciata);
			}
		}
	}

	void AggiornaTutteLePorte(UWorld* Mondo)
	{
		if (!Mondo)
		{
			return;
		}
		const FValdorsoCaseRegistro& Tutte = Registro(Mondo);
		for (TActorIterator<AValdorsoPorta> It(Mondo); It; ++It)
		{
			if (!*It || It->Casa.IsEmpty())
			{
				continue;
			}
			const FValdorsoCasa* C = DiCasa(Tutte, It->Casa);
			It->CasaPadrone = C ? C->Padrone : FString();
			It->CasaOspiti = C ? C->Ospiti : TArray<FString>();
			It->CasaFuoco = static_cast<uint8>(C ? C->Fuoco : 0);
			It->CasaDanni = static_cast<uint8>(C ? C->Danni : 0);
		}
		for (TActorIterator<AValdorsoPostoArredo> It(Mondo); It; ++It)
		{
			if (!*It || It->Casa.IsEmpty())
			{
				continue;
			}
			const FValdorsoCasa* C = DiCasa(Tutte, It->Casa);
			It->MettiVersione(static_cast<uint8>(C ? Arredo(*C, ValdorsoArredi::IndiceRuolo(It->Ruolo.ToString())) : 0));
			It->MettiFuoco(C && C->bCaminoAcceso, C && C->Danni >= DanniBruciata);
		}
	}
}

#undef LOCTEXT_NAMESPACE
