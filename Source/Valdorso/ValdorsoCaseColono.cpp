// Valdorso - Casa mia: la parte del colono (v0.2.11 voce 1, 29/12/2026). Scritto da Claude. Vedi ValdorsoCase.h.
// Le funzioni di UValdorsoZainoComponent per le case: la targa, /casa, ServerCasa, ClientCasa e il giro delle scadenze.

#include "ValdorsoZaino.h"
#include "ValdorsoCase.h"
#include "ValdorsoArredi.h"
#include "SValdorsoCasa.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoMonete.h"
#include "ValdorsoPericoli.h"
#include "ValdorsoPosta.h"
#include "ValdorsoRegistroEventi.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "ValdorsoCase"

namespace
{
	/** Le porte delle case si rimettono dal registro una volta per mondo (la prima volta che un colono fa il giro). */
	TWeakObjectPtr<UWorld> CasePorteFatte;
}

void UValdorsoZainoComponent::ApriTargaCasa(AValdorsoPorta* Porta)
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || !Porta || Porta->Casa.IsEmpty() || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	TesseraDiProva();
	const FValdorsoCaseRegistro& Registro = ValdorsoCase::Registro(Mondo);
	if (ValdorsoCase::DiCasa(Registro, Porta->Casa))
	{
		return;
	}
	ClientCasa(ValdorsoCase::VistaLibera(Porta->Casa, Porta->PrezzoCasa, Porta->AffittoCasa), true);
}

void UValdorsoZainoComponent::ApriCasa()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	TesseraDiProva();
	const FValdorsoCasa* Mia = ValdorsoCase::CasaDi(ValdorsoCase::Registro(Mondo), Tessera.Nome);
	if (!Mia)
	{
		Avvisa(LOCTEXT("SenzaCasa", "Non hai una casa. Le case libere del villaggio hanno sulla porta la targa del Balivo: si vende, si affitta."), 5.f);
		return;
	}
	ClientCasa(ValdorsoCase::VistaSua(*Mia, FDateTime::UtcNow().ToUnixTimestamp()), true);
}

void UValdorsoZainoComponent::ClientCasa_Implementation(const FValdorsoCasaVista& Vista, bool bApri)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	if (ValdorsoCasaSchermo::Aperta(Controllore))
	{
		ValdorsoCasaSchermo::Apri(Controllore, Vista);
		return;
	}
	if (bApri)
	{
		ValdorsoCasaSchermo::Apri(Controllore, Vista);
	}
}

void UValdorsoZainoComponent::ServerCasa_Implementation(uint8 Azione, const FString& Casa, const FString& Nome, int32 Numero)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || Azione > 6 || Casa.Len() > 80 || Nome.Len() > 80 || TroppeRichieste())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	TesseraDiProva();
	const FString Io = Tessera.Nome;
	if (Io.IsEmpty())
	{
		return;
	}
	const int64 Ora = FDateTime::UtcNow().ToUnixTimestamp();
	FValdorsoCaseRegistro& Registro = ValdorsoCase::Registro(Mondo);
	FValdorsoCasaVista Risposta;
	bool bRisposta = false;

	if (Azione <= 1)
	{
		// prenderla: davanti alla porta, con i prezzi della porta (il server non si fida dei numeri del PC)
		AValdorsoPorta* Porta = ValdorsoCase::PortaDi(Mondo, Casa);
		if (!Porta || FVector::Dist(Porta->GetActorLocation(), Corpo->GetActorLocation()) > ValdorsoCase::RaggioTarga)
		{
			Avvisa(LOCTEXT("LontanoTarga", "Per prendere una casa bisogna essere davanti alla sua porta."), 3.f);
			return;
		}
		const FText Perche = ValdorsoCase::PercheNoPrendi(Registro, Casa, Io);
		const int32 Settimane = FMath::Clamp(Numero, 1, ValdorsoCase::SettimaneAvanti);
		const int32 Costo = Azione == 0 ? Porta->PrezzoCasa : Porta->AffittoCasa * Settimane;
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 4.f);
		}
		else if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, Costo, 0))
		{
			Avvisa(FText::Format(LOCTEXT("CasaCosta", "Ci vogliono {0}: non ti bastano."), FText::FromString(ValdorsoMonete::Testo(Costo, 0))), 4.f);
		}
		else if (Azione == 0 ? ValdorsoCase::Compra(Registro, Casa, Io, Porta->PrezzoCasa, Porta->AffittoCasa, Ora)
			: ValdorsoCase::Affitta(Registro, Casa, Io, Porta->PrezzoCasa, Porta->AffittoCasa, Settimane, Ora))
		{
			ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, Costo, 0);
			Cambiato();
			ValdorsoCase::Salva(Mondo);
			ValdorsoCase::AggiornaPorte(Mondo, Casa);
			ValdorsoRegistroEventi::Annota(Azione == 0 ? TEXT("CasaComprata") : TEXT("CasaAffittata"), Corpo, Porta, Porta->GetActorLocation(),
				FString::Printf(TEXT("%s: %s per %d Lucio%s"), *Io, *Casa, Costo, Azione == 0 ? TEXT("") : *FString::Printf(TEXT(" (%d settimane)"), Settimane)));
			Avvisa(Azione == 0
				? FText::Format(LOCTEXT("Comprata", "Il Balivo mette il sigillo sull'atto: {0} e' tua. La porta si apre solo per te e i tuoi ospiti."), FText::FromString(ValdorsoCase::NomeBello(Casa)))
				: FText::Format(LOCTEXT("Affittata", "Il Balivo ti da' la chiave: {0} e' tua per {1} settimane."), FText::FromString(ValdorsoCase::NomeBello(Casa)), FText::AsNumber(Settimane)), 5.f);
			if (const FValdorsoCasa* Presa = ValdorsoCase::CasaDi(Registro, Io))
			{
				Risposta = ValdorsoCase::VistaSua(*Presa, Ora);
				Risposta.bPresa = true;
				bRisposta = true;
			}
		}
		if (!bRisposta && !ValdorsoCase::DiCasa(Registro, Casa))
		{
			Risposta = ValdorsoCase::VistaLibera(Casa, Porta->PrezzoCasa, Porta->AffittoCasa);
			bRisposta = true;
		}
	}
	else
	{
		FValdorsoCasa* Mia = ValdorsoCase::CasaDi(Registro, Io);
		if (!Mia)
		{
			Avvisa(LOCTEXT("SenzaCasa2", "Non hai una casa."), 3.f);
			return;
		}
		const FString LaMia = Mia->Casa;
		if (Azione == 2)
		{
			const int32 Settimane = FMath::Max(1, Numero);
			const int32 Costo = ValdorsoCase::PerSettimana(*Mia) * Settimane;
			if (Settimane > ValdorsoCase::PuoPagare(*Mia, Ora))
			{
				Avvisa(FText::Format(LOCTEXT("TroppoAvanti", "Si paga al massimo {0} settimane avanti."), FText::AsNumber(ValdorsoCase::SettimaneAvanti)), 3.f);
			}
			else if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, Costo, 0))
			{
				Avvisa(FText::Format(LOCTEXT("PagaCosta", "Ci vogliono {0}: non ti bastano."), FText::FromString(ValdorsoMonete::Testo(Costo, 0))), 4.f);
			}
			else if (ValdorsoCase::Paga(*Mia, Settimane, Ora))
			{
				ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, Costo, 0);
				Cambiato();
				ValdorsoCase::Salva(Mondo);
				ValdorsoRegistroEventi::Annota(TEXT("CasaPagata"), Corpo, nullptr, Corpo->GetActorLocation(),
					FString::Printf(TEXT("%s: %s, %d settimane, %d Lucio"), *Io, *LaMia, Settimane, Costo));
				Avvisa(FText::Format(LOCTEXT("Pagata", "Pagato: la casa e' in regola fino al {0}."), FText::FromString(ValdorsoCase::Giorno(Mia->PagataFinoUtc))), 4.f);
			}
		}
		else if (Azione == 3)
		{
			bool bEsiste = false;
			const FString Vero = DestinatarioVero(Nome, bEsiste);
			const FText Perche = bEsiste ? ValdorsoCase::PercheNoOspite(*Mia, Vero)
				: FText::Format(LOCTEXT("OspiteNessuno", "Nella valle nessuno si chiama {0}."), FText::FromString(Nome.TrimStartAndEnd()));
			if (!Perche.IsEmpty())
			{
				Avvisa(Perche, 3.f);
			}
			else if (ValdorsoCase::AggiungiOspite(*Mia, Vero))
			{
				ValdorsoCase::Salva(Mondo);
				ValdorsoCase::AggiornaPorte(Mondo, LaMia);
				ValdorsoRegistroEventi::Annota(TEXT("CasaOspite"), Corpo, nullptr, Corpo->GetActorLocation(), FString::Printf(TEXT("%s: %s apre %s"), *Io, *Vero, *LaMia));
				Avvisa(FText::Format(LOCTEXT("OspiteAggiunto", "{0} adesso apre la porta di casa tua."), FText::FromString(Vero)), 3.f);
			}
		}
		else if (Azione == 6)
		{
			// (30/12, voce 3) un mobile dal falegname: Nome = il ruolo del posto, Numero = la versione (0 = toglierlo).
			// Si paga il nuovo per intero; quello di prima il falegname lo riprende a meta' prezzo.
			const int32 Ruolo = ValdorsoArredi::IndiceRuolo(Nome);
			const int32 Nuova = FMath::Clamp(Numero, 0, ValdorsoArredi::NumeroVersioni);
			const int32 Prima = Ruolo >= 0 ? ValdorsoCase::Arredo(*Mia, Ruolo) : -1;
			const int32 Costo = ValdorsoArredi::Prezzo(Ruolo, Nuova);
			const int32 Ripresa = Prima > 0 ? ValdorsoArredi::Prezzo(Ruolo, Prima) / 2 : 0;
			if (Ruolo < 0 || Prima == Nuova)
			{
				// niente da fare
			}
			else if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, FMath::Max(0, Costo - Ripresa), 0))
			{
				Avvisa(FText::Format(LOCTEXT("MobileCosta", "Il falegname vuole {0}: non ti bastano."), FText::FromString(ValdorsoMonete::Testo(Costo - Ripresa, 0))), 4.f);
			}
			else if (ValdorsoCase::MettiArredo(*Mia, Ruolo, Nuova) >= 0)
			{
				if (Costo > Ripresa)
				{
					ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, Costo - Ripresa, 0);
				}
				else if (Ripresa > Costo)
				{
					ValdorsoMonete::Aggiungi(Zaino.Monete, Zaino.Ghiande, Ripresa - Costo, 0);
				}
				Cambiato();
				ValdorsoCase::Salva(Mondo);
				ValdorsoCase::AggiornaPorte(Mondo, LaMia);
				ValdorsoRegistroEventi::Annota(TEXT("CasaMobile"), Corpo, nullptr, Corpo->GetActorLocation(),
					FString::Printf(TEXT("%s: %s, %s %s -> %s (paga %d, ripreso %d)"), *Io, *LaMia, *ValdorsoArredi::NomeRuolo(Ruolo),
						ValdorsoArredi::NomeVersione(Prima), ValdorsoArredi::NomeVersione(Nuova), Costo, Ripresa));
				Avvisa(Nuova > 0
					? FText::Format(LOCTEXT("MobileMesso", "Il falegname porta a casa tua il {0} ({1}) e lo mette al suo posto."),
						FText::FromString(ValdorsoArredi::NomeRuolo(Ruolo)), FText::FromString(ValdorsoArredi::NomeVersione(Nuova)))
					: FText::Format(LOCTEXT("MobileTolto", "Il falegname si riprende il {0} e ti da' {1}."),
						FText::FromString(ValdorsoArredi::NomeRuolo(Ruolo)), FText::FromString(ValdorsoMonete::Testo(Ripresa, 0))), 4.f);
			}
		}
		else if (Azione == 4)
		{
			if (ValdorsoCase::TogliOspite(*Mia, Nome))
			{
				ValdorsoCase::Salva(Mondo);
				ValdorsoCase::AggiornaPorte(Mondo, LaMia);
				Avvisa(FText::Format(LOCTEXT("OspiteTolto", "{0} non apre piu' la porta di casa tua."), FText::FromString(Nome.TrimStartAndEnd())), 3.f);
			}
		}
		else
		{
			const int32 Rimborso = ValdorsoCase::Lascia(Registro, Io);
			if (Rimborso >= 0)
			{
				if (Rimborso > 0)
				{
					ValdorsoMonete::Aggiungi(Zaino.Monete, Zaino.Ghiande, Rimborso, 0);
					Cambiato();
				}
				ValdorsoCase::Salva(Mondo);
				ValdorsoCase::AggiornaPorte(Mondo, LaMia);
				ValdorsoRegistroEventi::Annota(TEXT("CasaLasciata"), Corpo, nullptr, Corpo->GetActorLocation(),
					FString::Printf(TEXT("%s lascia %s (resi %d Lucio)"), *Io, *LaMia, Rimborso));
				Avvisa(Rimborso > 0
					? FText::Format(LOCTEXT("LasciataResa", "Hai lasciato la casa. Il Balivo ti rende {0}."), FText::FromString(ValdorsoMonete::Testo(Rimborso, 0)))
					: LOCTEXT("Lasciata", "Hai lasciato la casa: il Balivo si riprende la chiave."), 5.f);
				// la pergamena si chiude: non c'e' piu' niente da mostrare
				ClientCasa(FValdorsoCasaVista(), false);
				return;
			}
		}
		if (const FValdorsoCasa* Ancora = ValdorsoCase::CasaDi(Registro, Io))
		{
			Risposta = ValdorsoCase::VistaSua(*Ancora, Ora);
			bRisposta = true;
		}
	}
	if (bRisposta)
	{
		ClientCasa(Risposta, false);
	}
}

void UValdorsoZainoComponent::GiroCase()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo)
	{
		return;
	}
	FValdorsoCaseRegistro& Registro = ValdorsoCase::Registro(Mondo);
	if (CasePorteFatte.Get() != Mondo)
	{
		CasePorteFatte = Mondo;
		ValdorsoCase::AggiornaTutteLePorte(Mondo);
	}
	const int64 Ora = FDateTime::UtcNow().ToUnixTimestamp();
	TArray<FValdorsoCasaFinita> Finite;
	if (ValdorsoCase::Scadute(Registro, Ora, Finite) > 0)
	{
		for (const FValdorsoCasaFinita& F : Finite)
		{
			if (F.Rimborso > 0)
			{
				ValdorsoPosta::InCassa(ValdorsoPosta::Registro(Mondo), F.Padrone, F.Rimborso);
			}
			ValdorsoCase::AggiornaPorte(Mondo, F.Casa);
			ValdorsoRegistroEventi::Annota(F.bPignorata ? TEXT("CasaPignorata") : TEXT("CasaScaduta"), GetOwner(), nullptr, FVector::ZeroVector,
				FString::Printf(TEXT("%s di %s (resi %d Lucio nella cassa di Gemma)"), *F.Casa, *F.Padrone, F.Rimborso));
			if (UValdorsoZainoComponent* Lui = ColonoDiNome(F.Padrone))
			{
				Lui->Avvisa(F.bPignorata
					? FText::Format(LOCTEXT("Pignorata", "Il Balivo ha pignorato la tua casa per le tasse non pagate. Meta' del prezzo, {0}, ti aspetta nella cassa di Gemma."),
						FText::FromString(ValdorsoMonete::Testo(F.Rimborso, 0)))
					: LOCTEXT("AffittoFinito", "L'affitto della tua casa e' finito: il Balivo si e' ripreso la chiave."), 8.f);
			}
		}
		ValdorsoCase::Salva(Mondo);
		ValdorsoPosta::Salva(Mondo);
	}
	// una volta per partita: com'e' la sua casa (tasse da pagare, affitto che finisce)
	if (!bCasaAvvisata && !Tessera.Nome.IsEmpty())
	{
		bCasaAvvisata = true;
		if (const FValdorsoCasa* Mia = ValdorsoCase::CasaDi(Registro, Tessera.Nome))
		{
			const int32 Arretrate = ValdorsoCase::Arretrate(*Mia, Ora);
			if (Arretrate > 0)
			{
				Avvisa(FText::Format(Mia->bComprata
					? LOCTEXT("TasseArretrate", "La tua casa ha {0} settimane di tasse da pagare: dopo {1} il Balivo la pignora. Scrivi /casa.")
					: LOCTEXT("AffittoArretrato", "L'affitto della tua casa e' scaduto: pagalo entro domani o il Balivo si riprende la chiave. Scrivi /casa."),
					FText::AsNumber(Arretrate), FText::AsNumber(ValdorsoCase::SettimaneArretrate)), 8.f);
			}
			else if (!Mia->bComprata && Mia->PagataFinoUtc - Ora < 2 * 86400)
			{
				Avvisa(FText::Format(LOCTEXT("AffittoQuasi", "L'affitto della tua casa finisce il {0}. Scrivi /casa per pagarne un'altra settimana."),
					FText::FromString(ValdorsoCase::Giorno(Mia->PagataFinoUtc))), 6.f);
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
