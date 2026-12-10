// Valdorso - La Loggia degli artigiani (v0.2.9 voce 8, 10/12/2026). Scritto da Claude. Vedi ValdorsoLoggia.h.

#include "ValdorsoLoggia.h"
#include "ValdorsoZaino.h"
#include "ValdorsoZainoDati.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#define LOCTEXT_NAMESPACE "ValdorsoLoggia"

namespace ValdorsoLoggia
{
	FValdorsoLibroVista Vista(const FValdorsoZaino& Zaino, const FString& Nome, TFunctionRef<float(EValdorsoArte)> Punti)
	{
		FValdorsoLibroVista Libro;
		Libro.Nome = Nome;
		for (int32 i = 0; i < ValdorsoArti::NumeroArti; ++i)
		{
			const EValdorsoArte Arte = static_cast<EValdorsoArte>(i);
			const float SuoiPunti = FMath::Max(0.f, Punti(Arte));
			FValdorsoRigaArte& Riga = Libro.Righe.AddDefaulted_GetRef();
			Riga.Arte = static_cast<uint8>(i);
			Riga.Grado = static_cast<uint8>(ValdorsoArti::Grado(Zaino, Arte));
			Riga.bAperta = ValdorsoArti::Aperta(Arte);
			Riga.Punti = FMath::FloorToInt32(SuoiPunti);
			Riga.Perche = ValdorsoArti::PercheNoSale(Zaino, Arte, SuoiPunti, ValdorsoArti::CapolavoroNelloZaino(Zaino, Arte, Nome)).ToString();
		}
		return Libro;
	}

	FText Invito(EValdorsoPostoLoggia Posto)
	{
		switch (Posto)
		{
		case EValdorsoPostoLoggia::Bacheca: return LOCTEXT("InvitoBacheca", "Leggi la bacheca delle ordinazioni");
		case EValdorsoPostoLoggia::Registro: return LOCTEXT("InvitoRegistro", "Sfoglia il registro dei marchi");
		default: return LOCTEXT("InvitoLibro", "Apri il Libro delle Arti");
		}
	}

	TArray<FString> Regole()
	{
		TArray<FString> Righe;
		Righe.Add(TEXT("Nella Loggia si iscrivono gli artigiani di Valdorso. Si sale un grado alla volta, al Libro delle Arti."));
		Righe.Add(TEXT("Garzone: 25 punti nell'abilita' dell'Arte."));
		Righe.Add(TEXT("Lavorante: 50 punti e un capolavoro fatto da te, almeno Buono. Da qui quello che fai porta il tuo marchio."));
		Righe.Add(TEXT("Maestro: 75 punti e un capolavoro almeno Raro."));
		Righe.Add(TEXT("Si e' Maestro di un'Arte sola, e Lavorante (o Maestro) in due al massimo."));
		Righe.Add(TEXT("Chi lascia un'Arte torna Novizio: per risalire, il capolavoro va rifatto."));
		Righe.Add(TEXT("Accolgono gia': i fabbri (la fucina di Marta), gli armaioli (il banco di Ansaldo) e i falegnami. I conciatori, i cuochi e gli erboristi aspettano i loro capolavori."));
		Righe.Add(TEXT("Per ora sulla bacheca non c'e' nessuna ordinazione appesa."));
		return Righe;
	}

	FString MarchioDi(const FValdorsoZaino& Zaino, const FString& Nome)
	{
		int32 Migliore = INDEX_NONE;
		EValdorsoGradoArte GradoMigliore = EValdorsoGradoArte::Novizio;
		for (int32 i = 0; i < ValdorsoArti::NumeroArti; ++i)
		{
			const EValdorsoGradoArte G = ValdorsoArti::Grado(Zaino, static_cast<EValdorsoArte>(i));
			if (static_cast<uint8>(G) >= static_cast<uint8>(EValdorsoGradoArte::Lavorante) && static_cast<uint8>(G) > static_cast<uint8>(GradoMigliore))
			{
				Migliore = i;
				GradoMigliore = G;
			}
		}
		return Migliore == INDEX_NONE ? FString() : ValdorsoArti::Marchio(Nome, static_cast<EValdorsoArte>(Migliore), GradoMigliore);
	}

	bool Vicino(const APawn* Chi, EValdorsoPostoLoggia Posto)
	{
		UWorld* Mondo = Chi ? Chi->GetWorld() : nullptr;
		if (!Mondo)
		{
			return false;
		}
		for (TActorIterator<AValdorsoPuntoLoggia> It(Mondo); It; ++It)
		{
			if (It->Posto == Posto && FVector::Dist(It->GetActorLocation(), Chi->GetActorLocation()) <= Raggio)
			{
				return true;
			}
		}
		return false;
	}
}

AValdorsoPuntoLoggia::AValdorsoPuntoLoggia()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	Presa = CreateDefaultSubobject<USphereComponent>(TEXT("Presa"));
	Presa->InitSphereRadius(60.f);
	Presa->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Presa->SetCollisionResponseToAllChannels(ECR_Overlap);
	Presa->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Presa->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	Presa->SetCanEverAffectNavigation(false);
	Presa->SetGenerateOverlapEvents(false);
	RootComponent = Presa;
}

FText AValdorsoPuntoLoggia::TestoInterazione(const APawn* Chi) const
{
	return ValdorsoLoggia::Invito(Posto);
}

void AValdorsoPuntoLoggia::Interagisci(APawn* Chi)
{
	const APlayerController* Controllore = Chi ? Cast<APlayerController>(Chi->GetController()) : nullptr;
	if (UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore))
	{
		Zaino->ApriLoggia(static_cast<uint8>(Posto));
	}
}

#undef LOCTEXT_NAMESPACE
