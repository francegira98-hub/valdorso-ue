// Valdorso - La tessera controllata (v0.2.10 voce 6, 29/12/2026). Scritto da Claude. Vedi ValdorsoControlli.h.

#include "ValdorsoControlli.h"
#include "ValdorsoCielo.h"
#include "ValdorsoMilizia.h"
#include "ValdorsoPNG.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoStatoColono.h"
#include "ValdorsoTessera.h"
#include "ValdorsoZaino.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "ValdorsoControlli"

namespace ValdorsoControlli
{
	bool Notte(float Ora)
	{
		return OraSera > OraMattina ? (Ora >= OraSera || Ora < OraMattina) : (Ora >= OraSera && Ora < OraMattina);
	}

	int64 GiornoValle(int64 Utc)
	{
		return Utc / ValdorsoMilizia::SecondiPerGiorno;
	}

	FString Timbro(const FString& Guardia, int64 Giorno, bool bNotte)
	{
		return bNotte
			? FString::Printf(TEXT("Vista di notte dalla guardia della Corona: %s, giorno %lld"), *Guardia, Giorno)
			: FString::Printf(TEXT("Visto al posto di guardia della Corona: %s, giorno %lld"), *Guardia, Giorno);
	}

	bool GiaTimbrata(const FValdorsoTessera& Tessera, int64 Giorno, bool bNotte)
	{
		const FString Fine = FString::Printf(TEXT(", giorno %lld"), Giorno);
		const TCHAR* Inizio = bNotte ? TEXT("Vista di notte") : TEXT("Visto al posto di guardia");
		for (const FString& T : Tessera.Timbri)
		{
			if (T.StartsWith(Inizio) && T.EndsWith(Fine))
			{
				return true;
			}
		}
		return false;
	}

	void AggiungiTimbro(FValdorsoTessera& Tessera, const FString& Timbro)
	{
		while (Tessera.Timbri.Num() >= ValdorsoTessera::MassimoTimbri && Tessera.Timbri.Num() > 1)
		{
			Tessera.Timbri.RemoveAt(1);
		}
		Tessera.Timbri.Add(Timbro.Left(ValdorsoTessera::MassimaLunghezza));
	}

	FString NomeGuardia(FName Dialogo)
	{
		if (Dialogo == FName(TEXT("GuardiaCorrado")))
		{
			return TEXT("Tebaldo");
		}
		if (Dialogo == FName(TEXT("GuardiaOttone")))
		{
			return TEXT("Fulvio");
		}
		return FString();
	}

	namespace
	{
		bool NotteNelMondo(const UWorld* Mondo)
		{
			for (TActorIterator<AValdorsoCielo> It(const_cast<UWorld*>(Mondo)); It; ++It)
			{
				return Notte(It->Ora());
			}
			return false;
		}
	}

	bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo)
	{
		if (Evento != FName(EventoMostra) || !Chi)
		{
			return false;
		}
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Chi);
		const AValdorsoPNG* Guardia = Cast<AValdorsoPNG>(Png);
		APawn* Corpo = Chi->GetPawn();
		if (!Zaino || !Corpo)
		{
			return true;
		}
		const FString Nome = Guardia ? NomeGuardia(Guardia->Dialogo) : FString();
		if (ValdorsoZaino::Conta(Zaino->Dati(), TEXT("Tessera")) == 0)
		{
			InOutProssimo = FName(TEXT("tessera_senza"));
			return true;
		}
		if (AValdorsoPlayerState::ColpevoleDi(Corpo))
		{
			ValdorsoRegistroEventi::Annota(TEXT("TesseraColpa"), Corpo, Png, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s mostra la tessera a %s con una colpa aperta"), *Zaino->NomeSullaTessera(), *Nome));
			InOutProssimo = FName(TEXT("tessera_no"));
			return true;
		}
		UWorld* Mondo = Chi->GetWorld();
		const bool bNotte = NotteNelMondo(Mondo);
		const int64 Giorno = GiornoValle(FDateTime::UtcNow().ToUnixTimestamp());
		if (GiaTimbrata(Zaino->TesseraVera(), Giorno, bNotte))
		{
			InOutProssimo = FName(TEXT("tessera_gia"));
			return true;
		}
		Zaino->Timbra(Timbro(Nome.IsEmpty() ? FString(TEXT("una guardia")) : Nome, Giorno, bNotte));
		Zaino->NotteRichiamato = -1;
		ValdorsoRegistroEventi::Annota(TEXT("TesseraVista"), Corpo, Png, Corpo->GetActorLocation(),
			FString::Printf(TEXT("%s, timbro di %s%s"), *Zaino->NomeSullaTessera(), *Nome, bNotte ? TEXT(" (notte)") : TEXT("")));
		InOutProssimo = FName(TEXT("tessera_si"));
		return true;
	}

	void Giro(UValdorsoZainoComponent* Zaino, APawn* Corpo)
	{
		UWorld* Mondo = Corpo ? Corpo->GetWorld() : nullptr;
		if (!Zaino || !Mondo || !NotteNelMondo(Mondo))
		{
			if (Zaino)
			{
				Zaino->NotteRichiamato = -1;
			}
			return;
		}
		const int64 Giorno = GiornoValle(FDateTime::UtcNow().ToUnixTimestamp());
		// gia' chiamato stanotte: se se n'e' andato senza mostrare la tessera, lo si annota (una volta)
		if (Zaino->NotteRichiamato == Giorno)
		{
			if (!Zaino->bNotteAnnotato && !GiaTimbrata(Zaino->TesseraVera(), Giorno, true)
				&& FVector::Dist(Corpo->GetActorLocation(), Zaino->NotteDove) > RaggioVia)
			{
				Zaino->bNotteAnnotato = true;
				ValdorsoRegistroEventi::Annota(TEXT("NotteSenzaTessera"), Corpo, nullptr, Corpo->GetActorLocation(),
					FString::Printf(TEXT("%s se n'e' andato di notte senza mostrare la tessera alla guardia"), *Zaino->NomeSullaTessera()));
			}
			return;
		}
		if (GiaTimbrata(Zaino->TesseraVera(), Giorno, true))
		{
			return;
		}
		for (TActorIterator<AValdorsoPNG> It(Mondo); It; ++It)
		{
			if (!*It || It->Via())
			{
				continue;
			}
			const FString Nome = NomeGuardia(It->Dialogo);
			if (Nome.IsEmpty() || FVector::Dist(It->GetActorLocation(), Corpo->GetActorLocation()) > RaggioGuardia)
			{
				continue;
			}
			Zaino->NotteRichiamato = Giorno;
			Zaino->bNotteAnnotato = false;
			Zaino->NotteDove = It->GetActorLocation();
			if (AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Zaino->GetOwner()))
			{
				Nostro->ClientAvviso(FText::Format(LOCTEXT("Alt", "{0}: «Alt! Chi va la', a quest'ora? La tessera.» (parlagli e mostragliela)"), FText::FromString(Nome)), 6.f, 0.f);
			}
			return;
		}
	}
}

#undef LOCTEXT_NAMESPACE
