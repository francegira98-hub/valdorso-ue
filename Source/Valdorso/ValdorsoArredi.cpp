// Valdorso - Casa mia: i posti dei mobili (v0.2.11 voce 2, 29/12/2026). Scritto da Claude. Vedi ValdorsoArredi.h.

#include "ValdorsoArredi.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Misc/Paths.h"
#include "Particles/ParticleSystem.h"
#include "Particles/ParticleSystemComponent.h"
#include "EngineUtils.h"
#include "ValdorsoCielo.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoZaino.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "LandscapeProxy.h"
#include "TimerManager.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"

namespace ValdorsoArredi
{
	namespace
	{
		const TCHAR* const Ruoli[NumeroRuoli] = { TEXT("Letto"), TEXT("Baule"), TEXT("Camino"), TEXT("Tavolo"), TEXT("Panca"),
			TEXT("Scaffale"), TEXT("Dispensa") };
		/** Prezzi in Lucio: povero, buono, ricco. */
		const int32 Prezzi[NumeroRuoli][NumeroVersioni] = { { 15, 60, 180 }, { 10, 40, 120 }, { 30, 90, 250 }, { 12, 45, 140 },
			{ 5, 20, 60 }, { 10, 40, 120 }, { 12, 45, 140 } };
	}

	const TCHAR* Ruolo(int32 Indice)
	{
		return Indice >= 0 && Indice < NumeroRuoli ? Ruoli[Indice] : nullptr;
	}

	int32 IndiceRuolo(const FString& Nome)
	{
		for (int32 i = 0; i < NumeroRuoli; ++i)
		{
			if (Nome.Equals(Ruoli[i], ESearchCase::IgnoreCase))
			{
				return i;
			}
		}
		return -1;
	}

	FString NomeRuolo(int32 Indice)
	{
		const TCHAR* R = Ruolo(Indice);
		return R ? FString(R).ToLower() : FString();
	}

	const TCHAR* NomeVersione(int32 V)
	{
		return V == 1 ? TEXT("povero") : (V == 2 ? TEXT("buono") : (V == 3 ? TEXT("ricco") : TEXT("nessuno")));
	}

	const TCHAR* Versione(int32 V)
	{
		return V == 1 ? TEXT("Povero") : (V == 2 ? TEXT("Buono") : (V == 3 ? TEXT("Ricco") : TEXT("")));
	}

	int32 Prezzo(int32 R, int32 V)
	{
		return R >= 0 && R < NumeroRuoli && V >= 1 && V <= NumeroVersioni ? Prezzi[R][V - 1] : 0;
	}

	FString Modello(int32 R, int32 V)
	{
		const TCHAR* Nome = Ruolo(R);
		if (!Nome || V < 1 || V > NumeroVersioni)
		{
			return FString();
		}
		const FString Asset = FString::Printf(TEXT("SM_Arredo_%s_%s"), Nome, Versione(V));
		return FString::Printf(TEXT("/Game/Valle/Case/Arredi/%s.%s"), *Asset, *Asset);
	}
}

namespace
{
	/** (30/12, voce 6) Un effetto del pacchetto Starter VFX, attaccato a Dove, con la scala vera (non quella del pavimento). */
	UParticleSystemComponent* ArrediVfx(AActor* Chi, USceneComponent* Dove, const TCHAR* Nome, const FVector& Posto, float Scala)
	{
		UParticleSystem* Sistema = LoadObject<UParticleSystem>(nullptr,
			*FString::Printf(TEXT("/Game/Realistic_Starter_VFX_Pack_Vol2/Particles/%s.%s"), Nome, *FPaths::GetBaseFilename(Nome)));
		if (!Chi || !Dove || !Sistema)
		{
			return nullptr;
		}
		UParticleSystemComponent* Vfx = NewObject<UParticleSystemComponent>(Chi);
		Vfx->SetupAttachment(Dove);
		Vfx->SetAbsolute(false, false, true);
		Vfx->SetRelativeLocation(Posto);
		Vfx->SetWorldScale3D(FVector(Scala));
		Vfx->SetTemplate(Sistema);
		Vfx->bAutoActivate = false;
		Vfx->RegisterComponent();
		return Vfx;
	}

	void ArrediAccendi(UParticleSystemComponent* Vfx, bool bSi)
	{
		if (!Vfx)
		{
			return;
		}
		if (bSi && !Vfx->IsActive())
		{
			Vfx->Activate(true);
		}
		else if (!bSi && Vfx->IsActive())
		{
			Vfx->Deactivate();
		}
	}
}

AValdorsoPavimentoCasa::AValdorsoPavimentoCasa()
{
	PrimaryActorTick.bCanEverTick = false;
	Pavimento = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pavimento"));
	SetRootComponent(Pavimento);
	Pavimento->SetCollisionProfileName(TEXT("BlockAll"));
	// (30/12) la luce della casa: calda, spenta finche' non e' sera in una casa abitata
	Luce = CreateDefaultSubobject<UPointLightComponent>(TEXT("Luce"));
	Luce->SetupAttachment(Pavimento);
	Luce->SetAbsolute(false, false, true);
	Luce->SetRelativeLocation(FVector(0.f, 0.f, 220.f));
	Luce->SetIntensityUnits(ELightUnits::Candelas);
	Luce->SetIntensity(40.f);
	Luce->SetLightColor(FLinearColor(1.f, 0.62f, 0.32f));
	Luce->SetAttenuationRadius(650.f);
	// con le ombre: senza, la luce passerebbe dai muri e illuminerebbe il prato intorno alla casa; con le ombre esce solo
	// dalle finestre e dalla porta (e le case accese sono solo quelle abitate)
	Luce->SetCastShadows(true);
	Luce->SetVisibility(false);
}

void AValdorsoPavimentoCasa::BeginPlay()
{
	Super::BeginPlay();
	// un momento dopo: le fasi del villaggio nascondono le case che non ci sono (e i loro pavimenti) appena il gioco parte
	if (UWorld* Mondo = GetWorld(); Mondo && GetNetMode() != NM_DedicatedServer)
	{
		Mondo->GetTimerManager().SetTimer(TimerErba, this, &AValdorsoPavimentoCasa::TogliErba, 2.f, false);
		Mondo->GetTimerManager().SetTimer(TimerLuce, this, &AValdorsoPavimentoCasa::GuardaLuce, 3.f, true, FMath::FRandRange(1.f, 3.f));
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

void AValdorsoPavimentoCasa::GuardaLuce()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || !Luce)
	{
		return;
	}
	if (!Cielo.IsValid())
	{
		for (TActorIterator<AValdorsoCielo> It(Mondo); It; ++It)
		{
			Cielo = *It;
			break;
		}
	}
	if (!Porta.IsValid() && !Casa.IsEmpty())
	{
		for (TActorIterator<AValdorsoPorta> It(Mondo); It; ++It)
		{
			if (*It && It->Casa == Casa)
			{
				Porta = *It;
				if (!It->IsHidden())
				{
					break;
				}
			}
		}
	}
	bool bAccesa = false;
	// (30/12, voce 5) un incendio: luce rossa e forte, a ogni ora; la casa bruciata resta buia
	const bool bIncendio = !IsHidden() && Porta.IsValid() && Porta->CasaFuoco > 0;
	if (!IsHidden() && Cielo.IsValid() && Porta.IsValid() && !Porta->CasaPadrone.IsEmpty() && Porta->CasaDanni < 50)
	{
		const float Ora = Cielo->Ora();
		bAccesa = OraSpegne < OraSera ? (Ora >= OraSera || Ora < OraSpegne) : (Ora >= OraSera && Ora < OraSpegne);
	}
	if (bIncendio != bLuceIncendio)
	{
		bLuceIncendio = bIncendio;
		Luce->SetLightColor(bIncendio ? FLinearColor(1.f, 0.32f, 0.08f) : FLinearColor(1.f, 0.62f, 0.32f));
		Luce->SetAttenuationRadius(bIncendio ? 1200.f : 650.f);
	}
	Luce->SetIntensity(bIncendio ? 120.f + 2.f * Porta->CasaFuoco : 40.f);
	// (30/12, voce 6) le fiamme e il fumo nero, piu' grandi col fuoco
	if (bIncendio && !IncendioVfx)
	{
		IncendioVfx = ArrediVfx(this, Pavimento, TEXT("Fire/P_Fire_Big"), FVector(0.f, 0.f, 10.f), 1.f);
		FumoNeroVfx = ArrediVfx(this, Pavimento, TEXT("Smoke/P_Smoke_C"), FVector(0.f, 0.f, 700.f), 2.f);
	}
	if (IncendioVfx && bIncendio)
	{
		IncendioVfx->SetWorldScale3D(FVector(0.8f + 0.02f * Porta->CasaFuoco));
	}
	ArrediAccendi(IncendioVfx, bIncendio);
	ArrediAccendi(FumoNeroVfx, bIncendio);
	bAccesa = bAccesa || bIncendio;
	if (Luce->IsVisible() != bAccesa)
	{
		Luce->SetVisibility(bAccesa);
	}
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
		Mondo->GetTimerManager().ClearTimer(TimerLuce);
	}
	Super::EndPlay(Motivo);
}

AValdorsoPostoArredo::AValdorsoPostoArredo()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickInterval = 0.08f;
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

void AValdorsoPostoArredo::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AValdorsoPostoArredo, Versione);
	DOREPLIFETIME(AValdorsoPostoArredo, bAcceso);
	DOREPLIFETIME(AValdorsoPostoArredo, bBruciata);
}

void AValdorsoPostoArredo::BeginPlay()
{
	Super::BeginPlay();
	OnRep_Versione();
	OnRep_Fuoco();
}

void AValdorsoPostoArredo::MettiFuoco(bool bNuovoAcceso, bool bNuovaBruciata)
{
	if (!HasAuthority())
	{
		return;
	}
	const bool bCambia = bNuovoAcceso != bAcceso || bNuovaBruciata != bBruciata;
	bAcceso = bNuovoAcceso;
	bBruciata = bNuovaBruciata;
	if (bCambia)
	{
		ForceNetUpdate();
		OnRep_Fuoco();
	}
}

void AValdorsoPostoArredo::OnRep_Fuoco()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const bool bLuce = bAcceso && Versione > 0;
	if (bLuce && !Fiamma)
	{
		Fiamma = NewObject<UPointLightComponent>(this, TEXT("Fiamma"));
		Fiamma->SetupAttachment(Radice);
		Fiamma->SetRelativeLocation(FVector(15.f, 0.f, 45.f));
		Fiamma->SetIntensityUnits(ELightUnits::Candelas);
		Fiamma->SetIntensity(30.f);
		Fiamma->SetLightColor(FLinearColor(1.f, 0.5f, 0.18f));
		Fiamma->SetAttenuationRadius(500.f);
		Fiamma->SetCastShadows(true);
		Fiamma->RegisterComponent();
	}
	if (Fiamma)
	{
		Fiamma->SetVisibility(bLuce);
	}
	// (30/12, voce 6) la fiamma vera nel focolare e il fumo dal comignolo, sopra il tetto
	if (bLuce && !FuocoVfx)
	{
		FuocoVfx = ArrediVfx(this, Radice, TEXT("Fire/P_Fire_Small"), FVector(12.f, 0.f, 8.f), 0.45f);
		FumoVfx = ArrediVfx(this, Radice, TEXT("Smoke/P_Smoke_A"), FVector(-20.f, 0.f, 760.f), 0.8f);
	}
	ArrediAccendi(FuocoVfx, bLuce);
	ArrediAccendi(FumoVfx, bLuce);
	// la fiamma trema (solo quando c'e')
	SetActorTickEnabled(bLuce);
}

void AValdorsoPostoArredo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Fiamma && Fiamma->IsVisible())
	{
		const double T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
		Fiamma->SetIntensity(26.f + 6.f * FMath::Sin(T * 7.3) + 3.f * FMath::Sin(T * 17.1 + 1.3));
	}
}

FText AValdorsoPostoArredo::TestoInterazione(const APawn* Chi) const
{
	if (Ruolo != FName(TEXT("Camino")) || Versione == 0)
	{
		return FText::GetEmpty();
	}
	if (bBruciata)
	{
		return NSLOCTEXT("ValdorsoArredi", "CaminoRotto", "Il camino e' annerito: la casa va riparata");
	}
	return bAcceso ? NSLOCTEXT("ValdorsoArredi", "Spegni", "Spegni il fuoco") : NSLOCTEXT("ValdorsoArredi", "Accendi", "Accendi il fuoco");
}

void AValdorsoPostoArredo::Interagisci(APawn* Chi)
{
	if (!HasAuthority() || !Chi || Ruolo != FName(TEXT("Camino")) || Versione == 0)
	{
		return;
	}
	if (UValdorsoZainoComponent* Suo = UValdorsoZainoComponent::Di(Cast<APlayerController>(Chi->GetController())))
	{
		Suo->ToccaCamino(this);
	}
}

FVector AValdorsoPostoArredo::PuntoInterazione() const
{
	return GetActorLocation() + FVector(0.f, 0.f, 80.f);
}

void AValdorsoPostoArredo::MettiVersione(uint8 Nuova)
{
	if (!HasAuthority() || Nuova > ValdorsoArredi::NumeroVersioni || Nuova == Versione)
	{
		return;
	}
	Versione = Nuova;
	ForceNetUpdate();
	OnRep_Versione();
}

void AValdorsoPostoArredo::OnRep_Versione()
{
	if (!Mobile)
	{
		return;
	}
	const int32 Indice = ValdorsoArredi::IndiceRuolo(Ruolo.ToString());
	UStaticMesh* Modello = nullptr;
	if (Versione > 0 && Indice >= 0)
	{
		Modello = LoadObject<UStaticMesh>(nullptr, *ValdorsoArredi::Modello(Indice, Versione));
	}
	Mobile->SetStaticMesh(Modello);
	// i modelli guardano +Y, il posto +X
	Mobile->SetRelativeRotation(FRotator(0.f, -90.f, 0.f));
	Mobile->SetVisibility(Modello != nullptr);
	Mobile->SetCollisionEnabled(Modello ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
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
