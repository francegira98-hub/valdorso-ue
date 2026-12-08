// Valdorso - La sera alla locanda (v0.2.9 voce 2, 08/12/2026). Scritto da Claude. Vedi ValdorsoSerata.h.

#include "ValdorsoSerata.h"
#include "Valdorso.h"
#include "ValdorsoAbilitaDati.h"
#include "ValdorsoAttributeSet.h"
#include "ValdorsoCielo.h"
#include "ValdorsoCrescita.h"
#include "ValdorsoMonete.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoSeduta.h"
#include "ValdorsoZaino.h"
#include "ValdorsoZainoDati.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "ValdorsoSerata"

namespace
{
	float SerataOra(UWorld* Mondo)
	{
		TActorIterator<AValdorsoCielo> It(Mondo);
		return It ? It->Ora() : 12.f;
	}

	void SerataAvviso(APlayerController* Chi, const FText& Testo, float Secondi)
	{
		if (AValdorsoPlayerController* Giocatore = Cast<AValdorsoPlayerController>(Chi))
		{
			Giocatore->ClientAvviso(Testo, Secondi, 0.f);
		}
	}

	/** Un poco di salute e di fiato, dentro i massimi (come il cibo: UValdorsoZainoComponent::Usa). */
	void SerataRiposa(APawn* Corpo, float Quanto)
	{
		UAbilitySystemComponent* Abilita = Corpo ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Corpo) : nullptr;
		if (!Abilita || Quanto <= 0.f)
		{
			return;
		}
		auto AggiungiA = [Abilita, Quanto](const FGameplayAttribute& Attributo, const FGameplayAttribute& Massimo)
		{
			if (Abilita->HasAttributeSetForAttribute(Attributo))
			{
				const float Prima = Abilita->GetNumericAttributeBase(Attributo);
				const float Tetto = Abilita->GetNumericAttribute(Massimo);
				Abilita->SetNumericAttributeBase(Attributo, FMath::Clamp(Prima + Quanto, 0.f, Tetto));
			}
		};
		AggiungiA(UValdorsoAttributeSet::GetSaluteAttribute(), UValdorsoAttributeSet::GetSaluteMaxAttribute());
		AggiungiA(UValdorsoAttributeSet::GetStaminaAttribute(), UValdorsoAttributeSet::GetStaminaMaxAttribute());
	}

	/** L'ultima volta che la sala si e' riposata, mondo per mondo (secondi del mondo). */
	TMap<TWeakObjectPtr<UWorld>, double>& SerataUltimoRiposo()
	{
		static TMap<TWeakObjectPtr<UWorld>, double> Mappa;
		return Mappa;
	}

	/** Bruno racconta (o canta) alla sala: chi e' seduto li' intorno si riposa, e la valle se ne ricorda. */
	void SerataSala(APlayerController* Chi, AActor* Png, bool bCanzone)
	{
		UWorld* Mondo = Chi ? Chi->GetWorld() : nullptr;
		if (!Mondo || !Png)
		{
			return;
		}
		const double Adesso = Mondo->GetTimeSeconds();
		if (const double* Ultimo = SerataUltimoRiposo().Find(Mondo); Ultimo && Adesso >= *Ultimo && Adesso - *Ultimo < ValdorsoSerata::SecondiTraRiposi)
		{
			// l'ha appena fatto: la storia si sente lo stesso (nel dialogo), ma la sala non si riposa due volte di fila
			return;
		}
		SerataUltimoRiposo().Add(Mondo, Adesso);
		const FString Come = bCanzone ? TEXT("la canzone di Bruno") : TEXT("la storia di Bruno");
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Colono = It->Get();
			APawn* Corpo = Colono ? Colono->GetPawn() : nullptr;
			if (!Corpo || FVector::Dist(Corpo->GetActorLocation(), Png->GetActorLocation()) > ValdorsoSerata::RaggioAscolto)
			{
				continue;
			}
			const UValdorsoSedutaComponent* Seduta = Corpo->FindComponentByClass<UValdorsoSedutaComponent>();
			if (Seduta && Seduta->Seduto())
			{
				SerataRiposa(Corpo, ValdorsoSerata::RiposoSeduto);
				ValdorsoRegistroEventi::Annota(TEXT("Serata"), Corpo, Png, Corpo->GetActorLocation(), Come + TEXT(", seduto in sala"));
				SerataAvviso(Colono, bCanzone ? LOCTEXT("SedutoCanzone", "Bruno canta per tutta la sala. Seduto al caldo, ti riposi.")
					: LOCTEXT("SedutoStoria", "Bruno racconta una storia a tutta la sala. Seduto al caldo, ti riposi."), 4.f);
			}
			else if (Colono == Chi)
			{
				SerataRiposa(Corpo, ValdorsoSerata::RiposoInPiedi);
				ValdorsoRegistroEventi::Annota(TEXT("Serata"), Corpo, Png, Corpo->GetActorLocation(), Come);
			}
			else
			{
				SerataAvviso(Colono, bCanzone ? LOCTEXT("InPiediCanzone", "Bruno sta cantando. Siediti a un tavolo: ascoltando ci si riposa.")
					: LOCTEXT("InPiediStoria", "Bruno sta raccontando una storia. Siediti a un tavolo: ascoltando ci si riposa."), 4.f);
			}
		}
	}
}

namespace ValdorsoSerata
{
	bool Sera(float Ora)
	{
		return Ora >= OraInizio && Ora < 24.f;
	}

	int32 EsitoDadi(int32 Miei, int32 Suoi)
	{
		return Miei > Suoi ? 1 : (Miei < Suoi ? -1 : 0);
	}

	float ProbabilitaBraccio(float Forza)
	{
		return FMath::Clamp(0.2f + FMath::Max(0.f, Forza) * 0.006f, 0.2f, 0.8f);
	}

	FName NodoStoria(int64 Giorno)
	{
		const int32 Quale = static_cast<int32>(((Giorno % Storie) + Storie) % Storie) + 1;
		return FName(*FString::Printf(TEXT("serata_storia_%d"), Quale));
	}

	bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo)
	{
		if (!Chi || Evento.IsNone())
		{
			return false;
		}
		const bool bApri = Evento == FName(EventoApri);
		const bool bDadi = Evento == FName(EventoDadi);
		const bool bBraccio = Evento == FName(EventoBraccio);
		const bool bStoria = Evento == FName(EventoStoria);
		const bool bCanzone = Evento == FName(EventoCanzone);
		if (!bApri && !bDadi && !bBraccio && !bStoria && !bCanzone)
		{
			return false;
		}
		UWorld* Mondo = Chi->GetWorld();
		// di giorno niente serata (anche a chi era gia' nel dialogo quando e' passata la mezzanotte)
		if (!Mondo || !Sera(SerataOra(Mondo)))
		{
			InOutProssimo = TEXT("serata_giorno");
			return true;
		}
		if (bApri)
		{
			return true;
		}
		APawn* Corpo = Chi->GetPawn();
		if (bDadi)
		{
			UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Chi);
			if (!Zaino || !ValdorsoMonete::Bastano(Zaino->Contenuto().Monete, Zaino->Contenuto().Ghiande, 0, PostaGhiande))
			{
				InOutProssimo = TEXT("serata_povero");
				return true;
			}
			const int32 Miei = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
			const int32 Suoi = FMath::RandRange(1, 6) + FMath::RandRange(1, 6);
			const int32 Esito = EsitoDadi(Miei, Suoi);
			if (Esito != 0)
			{
				Zaino->Cambia([Esito](FValdorsoZaino& Dentro)
				{
					if (Esito > 0)
					{
						ValdorsoMonete::Aggiungi(Dentro.Monete, Dentro.Ghiande, 0, PostaGhiande);
					}
					else
					{
						ValdorsoMonete::Togli(Dentro.Monete, Dentro.Ghiande, 0, PostaGhiande);
					}
					return true;
				});
			}
			InOutProssimo = Esito > 0 ? TEXT("serata_dadi_vinto") : (Esito < 0 ? TEXT("serata_dadi_perso") : TEXT("serata_dadi_pari"));
			SerataAvviso(Chi, FText::Format(LOCTEXT("Dadi", "I dadi: tu {0}, Bruno {1}."), FText::AsNumber(Miei), FText::AsNumber(Suoi)), 4.f);
			return true;
		}
		if (bBraccio)
		{
			UValdorsoCrescitaComponent* Crescita = UValdorsoCrescitaComponent::Di(Chi);
			const float Forza = Crescita ? ValdorsoCrescere::Forza(Crescita->Contenuto()) : 0.f;
			const bool bVinto = FMath::FRand() < ProbabilitaBraccio(Forza);
			if (Crescita)
			{
				// misurarsi con Bruno insegna qualcosa, vinto o perso (di fila rende sempre meno: lo stesso avversario)
				Crescita->Usa(FName(TEXT("Lotta")), 0.6f, Png);
			}
			InOutProssimo = bVinto ? TEXT("serata_braccio_vinto") : TEXT("serata_braccio_perso");
			return true;
		}
		// la storia (quella di stasera) o la canzone: per tutta la sala
		if (bStoria)
		{
			InOutProssimo = NodoStoria(FDateTime::UtcNow().ToUnixTimestamp() / 86400);
		}
		if (Corpo)
		{
			SerataSala(Chi, Png, bCanzone);
		}
		return true;
	}
}

#undef LOCTEXT_NAMESPACE
