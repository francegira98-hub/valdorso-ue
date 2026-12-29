// Valdorso - Casa mia: i posti dei mobili (v0.2.11 voce 2, 29/12/2026). Scritto da Claude. Vedi ValdorsoArredi.h.

#include "ValdorsoArredi.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "LandscapeProxy.h"
#include "TimerManager.h"

AValdorsoPavimentoCasa::AValdorsoPavimentoCasa()
{
	PrimaryActorTick.bCanEverTick = false;
	Pavimento = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pavimento"));
	SetRootComponent(Pavimento);
	Pavimento->SetCollisionProfileName(TEXT("BlockAll"));
}

void AValdorsoPavimentoCasa::BeginPlay()
{
	Super::BeginPlay();
	// un momento dopo: le fasi del villaggio nascondono le case che non ci sono (e i loro pavimenti) appena il gioco parte
	if (UWorld* Mondo = GetWorld(); Mondo && GetNetMode() != NM_DedicatedServer)
	{
		Mondo->GetTimerManager().SetTimer(TimerErba, this, &AValdorsoPavimentoCasa::TogliErba, 2.f, false);
	}
}

void AValdorsoPavimentoCasa::TogliErba()
{
	if (IsHidden() || !Pavimento || bErbaTolta)
	{
		return;
	}
	// la scatola (dritta) che contiene il tavolato, dalle radici dell'erba (un metro sotto) a poco sopra le assi
	FBox Scatola = Pavimento->Bounds.GetBox();
	const double Sopra = GetActorLocation().Z;
	Scatola.Min.Z = Sopra - 100.0;
	Scatola.Max.Z = Sopra + 60.0;
	ALandscapeProxy::AddExclusionBox(FWeakObjectPtr(this), Scatola);
	bErbaTolta = true;
}

void AValdorsoPavimentoCasa::EndPlay(const EEndPlayReason::Type Motivo)
{
	if (bErbaTolta)
	{
		ALandscapeProxy::RemoveExclusionBox(FWeakObjectPtr(this));
		bErbaTolta = false;
	}
	if (UWorld* Mondo = GetWorld())
	{
		Mondo->GetTimerManager().ClearTimer(TimerErba);
	}
	Super::EndPlay(Motivo);
}

AValdorsoPostoArredo::AValdorsoPostoArredo()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	Radice = CreateDefaultSubobject<USceneComponent>(TEXT("Radice"));
	SetRootComponent(Radice);
	Mobile = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mobile"));
	Mobile->SetupAttachment(Radice);
	Mobile->SetCollisionProfileName(TEXT("BlockAll"));
#if WITH_EDITORONLY_DATA
	Ingombro = CreateEditorOnlyDefaultSubobject<UBoxComponent>(TEXT("Ingombro"));
	if (Ingombro)
	{
		Ingombro->SetupAttachment(Radice);
		Ingombro->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Ingombro->SetHiddenInGame(true);
		Ingombro->ShapeColor = FColor(220, 170, 60);
	}
	Davanti = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Davanti"));
	if (Davanti)
	{
		Davanti->SetupAttachment(Radice);
		Davanti->SetHiddenInGame(true);
		Davanti->ArrowColor = FColor(220, 120, 40);
		Davanti->SetRelativeLocation(FVector(0.f, 0.f, 20.f));
	}
#endif
}

void AValdorsoPostoArredo::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITORONLY_DATA
	// la scatola: larga Spazio.X (lungo la Y del posto), profonda Spazio.Y (verso la stanza, la X), alta Spazio.Z
	if (Ingombro)
	{
		Ingombro->SetBoxExtent(FVector(Spazio.Y, Spazio.X, Spazio.Z) * 0.5f);
		Ingombro->SetRelativeLocation(FVector(0.f, 0.f, Spazio.Z * 0.5f));
	}
#endif
}
