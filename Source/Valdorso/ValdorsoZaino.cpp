// Valdorso - Lo zaino, con il peso e le monete (vedi il .h). Scritto da Claude il 08/11/2026.

#include "ValdorsoZaino.h"
#include "ValdorsoScherma.h"
#include "ValdorsoGilda.h"
#include "SValdorsoZaino.h"
#include "SValdorsoBottega.h"
#include "SValdorsoBaule.h"
#include "SValdorsoLibroArti.h"
#include "SValdorsoPosta.h"
#include "ValdorsoPosta.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoControlli.h"
#include "ValdorsoLoggia.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoBotteghe.h"
#include "ValdorsoArti.h"
#include "ValdorsoMonete.h"
#include "Valdorso.h"
#include "ValdorsoAcque.h"
#include "ValdorsoArmi.h"
#include "ValdorsoTempo.h"
#include "ValdorsoAttributeSet.h"
#include "ValdorsoFalo.h"
#include "ValdorsoModoFoto.h"
#include "ValdorsoMovementComponent.h"
#include "ValdorsoOggetti.h"
#include "ValdorsoQualita.h"
#include "ValdorsoCrescita.h"
#include "ValdorsoPericoli.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoRegistro.h"
#include "ValdorsoTaccuino.h"
#include "SValdorsoTessera.h"
#include "SValdorsoContratto.h"
#include "ValdorsoMilizia.h"
#include "TimerManager.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"

#define LOCTEXT_NAMESPACE "ValdorsoZaino"

namespace
{
	/** Dopo quanti secondi da un cambiamento si salva il file (una volta sola, anche dopo dieci spostamenti). */
	constexpr double ZainoSecondiSalvataggio = 4.0;
	/** Ogni quanto (secondi) il server guarda l'acqua e il peso. */
	constexpr double ZainoSecondiControllo = 0.5;
	/** Un oggetto usato ogni quanti secondi. */
	constexpr double ZainoSecondiUso = 1.0;
	/** Quante richieste al secondo accetta il server da un giocatore. */
	constexpr int32 ZainoRichiesteAlSecondo = 15;
	/** Quanto deve essere sott'acqua il corpo perché la borraccia si riempia (0..1). */
	constexpr float ZainoAcquaPerBorraccia = 0.3f;

	/** Su ogni zaino con autorità (server, o da soli) del mondo, del giocatore con quel nome (vuoto = tutti). */
	int32 ZainoNelMondo(UWorld* Mondo, const FString& Nome, TFunctionRef<void(UValdorsoZainoComponent&)> Fai);

	int32 ZainoPerOgniGiocatore(UWorld* Mondo, const FString& Nome, TFunctionRef<void(UValdorsoZainoComponent&)> Fai)
	{
		const int32 Trovati = ZainoNelMondo(Mondo, Nome, Fai);
		if (Trovati > 0 || !GEngine)
		{
			return Trovati;
		}
		// (09/11) scritto nella console dell'editor durante il Play: il mondo giusto e' quello del gioco, non quello dell'editor
		int32 Altri = 0;
		for (const FWorldContext& Contesto : GEngine->GetWorldContexts())
		{
			UWorld* Gioco = Contesto.World();
			if (Gioco && Gioco != Mondo && (Contesto.WorldType == EWorldType::PIE || Contesto.WorldType == EWorldType::Game))
			{
				Altri += ZainoNelMondo(Gioco, Nome, Fai);
			}
		}
		return Altri;
	}

	int32 ZainoNelMondo(UWorld* Mondo, const FString& Nome, TFunctionRef<void(UValdorsoZainoComponent&)> Fai)
	{
		int32 Trovati = 0;
		if (!Mondo)
		{
			return 0;
		}
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Controllore = It->Get();
			UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
			if (!Zaino || !Controllore->HasAuthority())
			{
				continue;
			}
			const APlayerState* Stato = Controllore->PlayerState;
			if (!Nome.IsEmpty() && (!Stato || !Stato->GetPlayerName().Equals(Nome, ESearchCase::IgnoreCase)))
			{
				continue;
			}
			Fai(*Zaino);
			++Trovati;
		}
		return Trovati;
	}

	void ZainoEsito(int32 Trovati, const FString& Cosa)
	{
		const FString Esito = Trovati > 0 ? FString::Printf(TEXT("%s (%d giocatori)"), *Cosa, Trovati)
			: FString(TEXT("nessun giocatore (il comando vale sul server, o giocando da soli)"));
		UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Zaino: %s"), *Esito);
	}

	FAutoConsoleCommandWithWorldAndArgs ComandoZainoDai(
		TEXT("Valdorso.Zaino.Dai"),
		TEXT("Per le prove: dà oggetti, Valdorso.Zaino.Dai <Id> [quanti] [nome] (gli Id: Valdorso.Zaino.Elenco; sul server, o da soli)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			if (Argomenti.Num() < 1 || !ValdorsoOggetti::Trova(FName(*Argomenti[0])))
			{
				UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Zaino: serve l'Id di un oggetto, per esempio Valdorso.Zaino.Dai Pane_Nero 3 (l'elenco: Valdorso.Zaino.Elenco)"));
				return;
			}
			const FName Id(*Argomenti[0]);
			const int32 Quanti = Argomenti.Num() > 1 ? FMath::Max(1, FCString::Atoi(*Argomenti[1])) : 1;
			const FString Nome = Argomenti.Num() > 2 ? Argomenti[2] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [Id, Quanti](UValdorsoZainoComponent& Zaino) { Zaino.Dai(Id, Quanti); }),
				FString::Printf(TEXT("dati %d %s"), Quanti, *Id.ToString()));
		}));

	// (14/11, v0.2.3) Per le prove: un oggetto di un grado (0 Comune .. 4 Leggendaria)
	FAutoConsoleCommandWithWorldAndArgs ComandoZainoDaiGrado(
		TEXT("Valdorso.Zaino.DaiGrado"),
		TEXT("Per le prove: Valdorso.Zaino.DaiGrado <Id> <grado 0-4> [nome] (0 Comune, 1 Buona, 2 Rara, 3 Epica, 4 Leggendaria)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			if (Argomenti.Num() < 2 || !ValdorsoOggetti::Trova(FName(*Argomenti[0])))
			{
				UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Zaino: Valdorso.Zaino.DaiGrado <Id> <grado 0-4> [nome], per esempio Valdorso.Zaino.DaiGrado Spada_Corta 3"));
				return;
			}
			const FName Id(*Argomenti[0]);
			const uint8 Grado = static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Argomenti[1]), 0, static_cast<int32>(ValdorsoQualita::Massima)));
			const FString Nome = Argomenti.Num() > 2 ? Argomenti[2] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [Id, Grado](UValdorsoZainoComponent& Zaino)
			{
				Zaino.Dai(Id, 1, true, Grado, TEXT("Dallo staff, per le prove"));
			}), FString::Printf(TEXT("dato %s (%s)"), *Id.ToString(), ValdorsoQualita::Nome(Grado)));
		}));

	// (14/11, v0.2.3) Per le prove: consuma l'arma in mano (per provare la riparazione senza mille colpi)
	FAutoConsoleCommandWithWorldAndArgs ComandoZainoConsuma(
		TEXT("Valdorso.Zaino.Consuma"),
		TEXT("Per le prove: Valdorso.Zaino.Consuma <colpi> [sinistra] [nome]: consuma l'arma (o con 'sinistra' lo scudo) in mano."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const int32 Colpi = Argomenti.Num() > 0 ? FMath::Max(1, FCString::Atoi(*Argomenti[0])) : 1000;
			const bool bSinistra = Argomenti.Num() > 1 && Argomenti[1].StartsWith(TEXT("sin"), ESearchCase::IgnoreCase);
			const FString Nome = Argomenti.Num() > (bSinistra ? 2 : 1) ? Argomenti[bSinistra ? 2 : 1] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [Colpi, bSinistra](UValdorsoZainoComponent& Zaino)
			{
				Zaino.ConsumaInMano(bSinistra, Colpi);
			}), FString::Printf(TEXT("consumati %d colpi"), Colpi));
		}));

	// (10/11) Per le prove: tutte le armi e gli scudi che si impugnano (quelli che entrano nello zaino)
	FAutoConsoleCommandWithWorldAndArgs ComandoZainoArmeria(
		TEXT("Valdorso.Zaino.Armeria"),
		TEXT("Per le prove: dà una di ogni arma e scudo che si impugna (quelli che entrano), Valdorso.Zaino.Armeria [nome]."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const FString Nome = Argomenti.Num() > 0 ? Argomenti[0] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [](UValdorsoZainoComponent& Zaino)
			{
				for (const FValdorsoTipoOggetto& Tipo : ValdorsoOggetti::Catalogo())
				{
					if (Tipo.Uso == EValdorsoUso::Impugna && ValdorsoZaino::Conta(Zaino.Contenuto(), Tipo.Id) == 0)
					{
						Zaino.Dai(Tipo.Id, 1, false);
					}
				}
			}), TEXT("l'armeria"));
		}));

	FAutoConsoleCommandWithWorldAndArgs ComandoZainoMonete(
		TEXT("Valdorso.Zaino.Monete"),
		TEXT("Per le prove: quanti Lucio ha il colono, Valdorso.Zaino.Monete <n> [nome] (sul server, o da soli)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			if (Argomenti.Num() < 1)
			{
				UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Zaino: serve il numero, per esempio Valdorso.Zaino.Monete 50"));
				return;
			}
			const int32 Monete = FMath::Max(0, FCString::Atoi(*Argomenti[0]));
			const FString Nome = Argomenti.Num() > 1 ? Argomenti[1] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [Monete](UValdorsoZainoComponent& Zaino) { Zaino.ImpostaMonete(Monete); }),
				FString::Printf(TEXT("%d Lucio"), Monete));
		}));

	FAutoConsoleCommandWithWorldAndArgs ComandoZainoSvuota(
		TEXT("Valdorso.Zaino.Svuota"),
		TEXT("Per le prove: svuota lo zaino (anche i ricordi) e la barra delle azioni, Valdorso.Zaino.Svuota [nome] (sul server, o da soli)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const FString Nome = Argomenti.Num() > 0 ? Argomenti[0] : FString();
			ZainoEsito(ZainoPerOgniGiocatore(Mondo, Nome, [](UValdorsoZainoComponent& Zaino) { Zaino.Svuota(); }), TEXT("svuotato"));
		}));

	FAutoConsoleCommandWithWorld ComandoZainoElenco(
		TEXT("Valdorso.Zaino.Elenco"),
		TEXT("Scrive gli Id degli oggetti della valle (per Valdorso.Zaino.Dai)."),
		FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld*)
		{
			for (const FValdorsoTipoOggetto& Tipo : ValdorsoOggetti::Catalogo())
			{
				UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Zaino: %-16s %s (%s)"), *Tipo.Id.ToString(), Tipo.Nome,
					*ValdorsoOggetti::TestoPeso(Tipo.Peso));
			}
		}));
}

// ------------------------------------------------------------------------------------------------- il componente

UValdorsoZainoComponent::UValdorsoZainoComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.25f;
	SetIsReplicatedByDefault(true);
	ValdorsoZaino::Sistema(Zaino);
}

UValdorsoZainoComponent* UValdorsoZainoComponent::Di(const APlayerController* Controllore)
{
	return Controllore ? Controllore->FindComponentByClass<UValdorsoZainoComponent>() : nullptr;
}

void UValdorsoZainoComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// solo al padrone: gli altri non sanno cosa porta nello zaino
	DOREPLIFETIME_CONDITION(UValdorsoZainoComponent, Zaino, COND_OwnerOnly);
}

float UValdorsoZainoComponent::Peso() const
{
	return ValdorsoZaino::Peso(Zaino);
}

void UValdorsoZainoComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UWorld* Mondo = GetWorld();
	if (!Controllore || !Mondo)
	{
		return;
	}
	const double Adesso = Mondo->GetTimeSeconds();
	if (Controllore->HasAuthority())
	{
		// l'accesso libero dell'editor: niente file, ma il colono ha comunque le sue cose
		if (!bPersonaggio && !Zaino.bPartenzaData && Controllore->GetPawn())
		{
			ValdorsoZaino::DaiPartenza(Zaino, nullptr);
			++NumeroCambiamenti;
		}
		if (Adesso >= ProssimoControllo)
		{
			ProssimoControllo = Adesso + ZainoSecondiControllo;
			ControllaAcqua();
			// (09/11) le armi in mano anche sul colono nuovo (dopo la rinascita, o appena entrato)
			ArmiInMano();
		}
		// (29/12, v0.2.10 voce 7) il corriere: le lettere che porta si consegnano da sole quando arriva vicino a chi le
		// deve ricevere
		if (Adesso >= ProssimaConsegna)
		{
			ProssimaConsegna = Adesso + 2.0;
			ConsegneDelCorriere();
		}
		// (29/12, v0.2.10 voce 6) di notte le guardie della Corona chiedono la tessera (ValdorsoControlli.h)
		if (Adesso >= ProssimaNotte)
		{
			ProssimaNotte = Adesso + 3.0;
			if (APawn* CorpoNotte = Controllore->GetPawn())
			{
				ValdorsoControlli::Giro(this, CorpoNotte);
			}
		}
		// (17/12, v0.2.10 voce 1) e' arrivata una lettera? Lo si dice al colono (una volta per lettera, e all'entrata)
		if (Adesso >= ProssimaPosta)
		{
			ProssimaPosta = Adesso + 20.0;
			// (29/12, v0.2.11) le case dei coloni: affitti finiti e case pignorate (ValdorsoCaseColono.cpp)
			GiroCase();
			// (29/12) le lettere rimaste troppo nella sacca dei corrieri partono col corriere di Gemma
			if (ValdorsoPosta::RiportaScadute(ValdorsoPosta::Registro(Mondo), FDateTime::UtcNow().ToUnixTimestamp()) > 0)
			{
				ValdorsoPosta::Salva(Mondo);
			}
			if (!Tessera.Nome.IsEmpty())
			{
				const int64 Ora = FDateTime::UtcNow().ToUnixTimestamp();
				const FValdorsoPostaRegistro& Posta = ValdorsoPosta::Registro(Mondo);
				int32 Sigillate = 0;
				for (const int32 i : ValdorsoPosta::Arrivate(Posta, Tessera.Nome, Ora))
				{
					Sigillate += Posta.Lettere[i].bAperta ? 0 : 1;
				}
				if (Sigillate > FMath::Max(PostaSigillate, 0))
				{
					Avvisa(LOCTEXT("PostaArrivata", "C'e' una lettera per te: la tiene Gemma, all'osteria di posta."), 5.f);
				}
				PostaSigillate = Sigillate;
				// (28/12 notte) un foglio da firmare, o soldi che aspettano nella cassa di Gemma
				int32 DaFirmare = 0;
				for (const FValdorsoFoglio& F : Posta.Fogli)
				{
					DaFirmare += (F.Stato == ValdorsoPosta::FoglioProposto && F.A.Equals(Tessera.Nome, ESearchCase::IgnoreCase)) ? 1 : 0;
				}
				if (DaFirmare > FMath::Max(PostaFogli, 0))
				{
					Avvisa(LOCTEXT("FoglioArrivato", "Da Gemma c'e' un foglio che aspetta la tua firma."), 5.f);
				}
				PostaFogli = DaFirmare;
				const int32* InCassa = Posta.Cassa.Find(Tessera.Nome.ToLower());
				const int32 Ora_Cassa = InCassa ? *InCassa : 0;
				if (Ora_Cassa > FMath::Max(PostaCassa, 0))
				{
					Avvisa(LOCTEXT("CassaArrivata", "Gemma ha dei soldi per te: passa dalla posta."), 5.f);
				}
				PostaCassa = Ora_Cassa;
			}
		}
		if (bDaSalvare && Adesso >= SalvaDopo)
		{
			bDaSalvare = false;
			if (bPersonaggio)
			{
				if (AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore))
				{
					Nostro->SalvaPersonaggio();
				}
			}
		}
	}
	// il peso sul movimento: sul server e sul PC di chi gioca (lo prevede lui), uguale
	if (Controllore->HasAuthority() || Controllore->IsLocalController())
	{
		ApplicaPeso();
	}
}

void UValdorsoZainoComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Schermata.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Schermata.ToSharedRef());
		}
		Schermata.Reset();
	}
	if (SchermataBaule.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataBaule.ToSharedRef());
		}
		SchermataBaule.Reset();
	}
	if (SchermataBottega.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataBottega.ToSharedRef());
		}
		SchermataBottega.Reset();
	}
	if (SchermataLibro.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataLibro.ToSharedRef());
		}
		SchermataLibro.Reset();
	}
	if (SchermataTessera.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataTessera.ToSharedRef());
		}
		SchermataTessera.Reset();
	}
	if (UWorld* MondoTimer = GetWorld())
	{
		MondoTimer->GetTimerManager().ClearTimer(ContrattoTimer);
		MondoTimer->GetTimerManager().ClearTimer(PostaTimer);
	}
	if (SchermataContratto.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataContratto.ToSharedRef());
		}
		SchermataContratto.Reset();
	}
	if (SchermataPosta.IsValid())
	{
		UWorld* Mondo = GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(SchermataPosta.ToSharedRef());
		}
		SchermataPosta.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

// --- Sul server --------------------------------------------------------------------------------------

void UValdorsoZainoComponent::Carica(const FValdorsoZaino& Salvato, const FValdorsoRegistro* Registro)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Zaino = Salvato;
	ValdorsoZaino::Sistema(Zaino);
	bPersonaggio = true;
	if (!Zaino.bPartenzaData)
	{
		// la prima volta nella valle: quello che il colono ha portato con sé (dal suo Registro)
		ValdorsoZaino::DaiPartenza(Zaino, Registro);
		Cambiato();
	}
	else if (Zaino.Aggiornamenti < ValdorsoZaino::UltimoAggiornamento)
	{
		// (08/11) chi era già arrivato riceve le cose aggiunte poi (la mappa della valle)
		if (ValdorsoZaino::Aggiorna(Zaino))
		{
			Cambiato();
		}
	}
	++NumeroCambiamenti;
}

int32 UValdorsoZainoComponent::Dai(FName Id, int32 Quantita, bool bAvvisa, uint8 Qualita, const FString& Provenienza)
{
	const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Id);
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Tipo || Quantita <= 0)
	{
		return 0;
	}
	const int32 Entrati = Qualita > 0 || !Provenienza.IsEmpty() ? ValdorsoZaino::AggiungiCon(Zaino, Id, Quantita, Qualita, Provenienza)
		: ValdorsoZaino::Aggiungi(Zaino, Id, Quantita);
	if (Entrati > 0)
	{
		Cambiato();
	}
	if (bAvvisa)
	{
		if (Entrati <= 0)
		{
			Avvisa(FText::Format(LOCTEXT("Pieno", "Lo zaino è pieno: {0} resta dov'è."), FText::FromString(Tipo->Nome)), 3.f);
		}
		else if (Entrati == 1 && Qualita > 0)
		{
			// (14/11, v0.2.3) un oggetto di un grado: si dice quale
			Avvisa(FText::Format(LOCTEXT("RiceviGrado", "Ricevi: {0} ({1})"), FText::FromString(Tipo->Nome),
				FText::FromString(FString(ValdorsoQualita::Nome(Qualita)).ToLower())), 3.5f);
		}
		else if (Entrati == 1)
		{
			Avvisa(FText::Format(LOCTEXT("Ricevi", "Ricevi: {0}"), FText::FromString(Tipo->Nome)), 3.f);
		}
		else
		{
			Avvisa(FText::Format(LOCTEXT("RiceviTanti", "Ricevi: {0} x{1}"), FText::FromString(Tipo->Nome), FText::AsNumber(Entrati)), 3.f);
		}
	}
	return Entrati;
}

UValdorsoZainoComponent* UValdorsoZainoComponent::DelCorpo(const AActor* Corpo)
{
	const APawn* Pedina = Cast<APawn>(Corpo);
	return Pedina ? Di(Cast<APlayerController>(Pedina->GetController())) : nullptr;
}

float UValdorsoZainoComponent::ForzaInMano(bool bSinistra, bool bParata) const
{
	const int32 Posto = ValdorsoZaino::PostoInMano(Zaino, bSinistra ? Zaino.Sinistra : Zaino.Destra);
	return Zaino.Posti.IsValidIndex(Posto) ? ValdorsoQualita::ForzaDelPosto(Zaino.Posti[Posto], bParata) : 1.f;
}

uint8 UValdorsoZainoComponent::QualitaInMano(bool bSinistra) const
{
	const int32 Posto = ValdorsoZaino::PostoInMano(Zaino, bSinistra ? Zaino.Sinistra : Zaino.Destra);
	return Zaino.Posti.IsValidIndex(Posto) ? Zaino.Posti[Posto].Qualita : ValdorsoQualita::Comune;
}

void UValdorsoZainoComponent::ConsumaInMano(bool bSinistra, int32 Quanto)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const FName Id = bSinistra ? Zaino.Sinistra : Zaino.Destra;
	const int32 Posto = ValdorsoZaino::PostoInMano(Zaino, Id);
	if (!Zaino.Posti.IsValidIndex(Posto) || ValdorsoQualita::DurataMassima(Id, Zaino.Posti[Posto].Qualita) <= 0
		|| ValdorsoQualita::Rovinata(Zaino.Posti[Posto]))
	{
		return;
	}
	const bool bRovinata = ValdorsoZaino::Consuma(Zaino, bSinistra, Quanto);
	// l'usura cambia lo zaino (si salva e arriva al PC: nel riquadro si vede quanto resta)
	Cambiato();
	if (bRovinata)
	{
		const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Id);
		Avvisa(FText::Format(ValdorsoQualita::DiLegno(Id)
			? LOCTEXT("RovinataLegno", "{0} si e' rovinato: colpisce la meta'. Il falegname lo rimette a posto.")
			: LOCTEXT("RovinataFerro", "{0} si e' rovinato: colpisce la meta'. Marta, alla fucina, lo rimette a posto."),
			FText::FromString(Tipo ? Tipo->Nome : TEXT("?"))), 4.f);
	}
}

void UValdorsoZainoComponent::ImpostaMonete(int32 Monete)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Zaino.Monete = FMath::Clamp(Monete, 0, ValdorsoZaino::MassimoMonete);
		Zaino.Ghiande = 0;
		Cambiato();
	}
}

void UValdorsoZainoComponent::Svuota()
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		const bool bData = Zaino.bPartenzaData;
		// (12/11) il baule resta: si svuota lo zaino, non quello che il colono ha lasciato da Bruno
		const TArray<FValdorsoPostoZaino> NelBaule = Zaino.Baule;
		// (16/11, v0.2.6) e resta la pena: svuotare lo zaino non fa uscire di prigione
		const int64 Pena = Zaino.CellaFinoUtc;
		// (17/11, v0.2.7) e resta il grado nella milizia (le chiavi no: sono oggetti, e Livia le ridà)
		const uint8 Grado = Zaino.GradoMilizia;
		const int32 Turni = Zaino.TurniMilizia;
		// (18/11) e restano la ferma, il soldo pagato e i contratti firmati
		const int64 MiliziaDal = Zaino.MiliziaDalUtc;
		const int64 MiliziaPagato = Zaino.MiliziaPagatoUtc;
		const int32 MiliziaSoldo = Zaino.MiliziaGiorniSoldo;
		const int64 MiliziaGiorno = Zaino.MiliziaGiornoTurno;
		const TArray<FValdorsoDocumento> Firmati = Zaino.Documenti;
		// (20/11) e la camera alla locanda (la chiave no: gliela rida Bruno)
		const uint8 Camera = Zaino.CameraLocanda;
		const int64 CameraFino = Zaino.CameraFinoUtc;
		Zaino = FValdorsoZaino();
		Zaino.Baule = NelBaule;
		Zaino.CellaFinoUtc = Pena;
		Zaino.GradoMilizia = Grado;
		Zaino.TurniMilizia = Turni;
		Zaino.MiliziaDalUtc = MiliziaDal;
		Zaino.MiliziaPagatoUtc = MiliziaPagato;
		Zaino.MiliziaGiorniSoldo = MiliziaSoldo;
		Zaino.MiliziaGiornoTurno = MiliziaGiorno;
		Zaino.Documenti = Firmati;
		Zaino.CameraLocanda = Camera;
		Zaino.CameraFinoUtc = CameraFino;
		ValdorsoZaino::Sistema(Zaino);
		// svuotato apposta: la partenza non torna da sola
		Zaino.bPartenzaData = bData || !bPersonaggio;
		Cambiato();
	}
}

void UValdorsoZainoComponent::ImpostaTessera(const FValdorsoTesseraVista& Vista)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		Tessera = Vista;
	}
}

void UValdorsoZainoComponent::ServerMostraTessera_Implementation()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	APawn* Io = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Io || !Mondo || TroppeRichieste())
	{
		return;
	}
	const double Adesso = Mondo->GetTimeSeconds();
	if (Adesso < ProssimaTesseraMostrata)
	{
		return;
	}
	ProssimaTesseraMostrata = Adesso + 2.0;
	if (ValdorsoZaino::Conta(Zaino, TEXT("Tessera")) == 0)
	{
		Avvisa(LOCTEXT("SenzaTessera", "Non hai la tessera con te."), 3.f);
		return;
	}
	// chi si ha davanti: il colono più vicino entro 3,5 m, non alle spalle
	APlayerController* Scelto = nullptr;
	float Migliore = 350.f;
	for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Altro = It->Get();
		APawn* Corpo = Altro ? Altro->GetPawn() : nullptr;
		if (!Corpo || Altro == Controllore || !UValdorsoZainoComponent::Di(Altro))
		{
			continue;
		}
		const FVector Verso = Corpo->GetActorLocation() - Io->GetActorLocation();
		const float Distanza = Verso.Size();
		if (Distanza < Migliore && FVector::DotProduct(Io->GetActorForwardVector().GetSafeNormal2D(), Verso.GetSafeNormal2D()) > -0.2f)
		{
			Migliore = Distanza;
			Scelto = Altro;
		}
	}
	UValdorsoZainoComponent* SuoZaino = UValdorsoZainoComponent::Di(Scelto);
	if (!SuoZaino)
	{
		Avvisa(LOCTEXT("Nessuno", "Non c'è nessuno qui davanti a cui mostrarla."), 3.f);
		return;
	}
	TesseraDiProva();
	SuoZaino->ClientTessera(TesseraDiAdesso(), Io, false);
	const APlayerState* Stato = Scelto->PlayerState;
	Avvisa(FText::Format(LOCTEXT("Mostrata", "Mostri la tessera a {0}."), FText::FromString(Stato ? Stato->GetPlayerName() : FString(TEXT("chi hai davanti")))), 3.f);
}

void UValdorsoZainoComponent::TesseraDiProva()
{
	// chi entra con l'accesso libero dell'editor non ha un file: una tessera di prova
	if (!Tessera.Tessera.Numero.IsEmpty())
	{
		return;
	}
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APlayerState* Stato = Controllore ? Controllore->PlayerState.Get() : nullptr;
	const FString Nome = Stato ? Stato->GetPlayerName() : FString(TEXT("Colono"));
	Tessera = ValdorsoTessera::Vista(Nome, nullptr, ValdorsoTessera::Nuova(Nome));
}

// --- (18/11, v0.2.7) la qualifica sulla tessera e il contratto da firmare ---------------------------------------

FValdorsoTesseraVista UValdorsoZainoComponent::TesseraDiAdesso() const
{
	FValdorsoTesseraVista Vista = Tessera;
	const FString Qualifica = ValdorsoMilizia::Qualifica(Zaino.GradoMilizia);
	if (!Qualifica.IsEmpty())
	{
		Vista.Tessera.Qualifica = Qualifica;
	}
	return Vista;
}

void UValdorsoZainoComponent::OffriContratto(FValdorsoContrattoVista Vista, AActor* DaChi)
{
	const UWorld* Mondo = GetWorld();
	if (!Mondo || !GetOwner() || !GetOwner()->HasAuthority() || Vista.Tipo.IsNone())
	{
		return;
	}
	TesseraDiProva();
	Vista.Nome = Tessera.Nome;
	Vista.FirmaRegistro = Tessera.Firma;
	ContrattoOfferto = Vista.Tipo;
	ContrattoDa = DaChi;
	ContrattoFino = Mondo->GetTimeSeconds() + 300.0;
	ClientContratto(Vista);
}

void UValdorsoZainoComponent::ConsegneDelCorriere()
{
	UWorld* Mondo = GetWorld();
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	if (!Mondo || !Corpo || Tessera.Nome.IsEmpty())
	{
		return;
	}
	FValdorsoPostaRegistro& Registro = ValdorsoPosta::Registro(Mondo);
	const TArray<int32> Mie = ValdorsoPosta::InManoDi(Registro, Tessera.Nome);
	if (Mie.Num() == 0)
	{
		return;
	}
	const int64 Ora = FDateTime::UtcNow().ToUnixTimestamp();
	TArray<FString> Ids;
	for (const int32 i : Mie)
	{
		Ids.Add(Registro.Lettere[i].Id);
	}
	for (const FString& Id : Ids)
	{
		const FValdorsoLettera* L = ValdorsoPosta::LetteraPerId(Registro, Id);
		UValdorsoZainoComponent* Lui = L ? ColonoDiNome(L->A) : nullptr;
		APlayerController* SuoControllore = Lui ? Cast<APlayerController>(Lui->GetOwner()) : nullptr;
		const APawn* SuoCorpo = SuoControllore ? SuoControllore->GetPawn() : nullptr;
		if (!SuoCorpo || FVector::Dist(SuoCorpo->GetActorLocation(), Corpo->GetActorLocation()) > ValdorsoPosta::RaggioConsegna)
		{
			continue;
		}
		const FString Per = L->A;
		const int32 Paga = ValdorsoPosta::Consegna(Registro, Id, Tessera.Nome, Ora);
		if (Paga < 0)
		{
			continue;
		}
		ValdorsoMonete::Aggiungi(Zaino.Monete, Zaino.Ghiande, Paga, 0);
		ValdorsoArti::AggiungiOpera(Zaino, EValdorsoArte::Corrieri);
		Cambiato();
		ValdorsoPosta::Salva(Mondo);
		ValdorsoRegistroEventi::Annota(TEXT("CorriereConsegna"), Corpo, SuoCorpo, Corpo->GetActorLocation(),
			FString::Printf(TEXT("%s consegna a mano a %s la lettera %s"), *Tessera.Nome, *Per, *Id));
		Avvisa(FText::Format(LOCTEXT("Consegnata", "Consegni la lettera a {0} e prendi la paga: {1}."), FText::FromString(Per),
			FText::FromString(ValdorsoMonete::Testo(Paga, 0))), 4.f);
		if (AValdorsoPlayerController* Suo = Cast<AValdorsoPlayerController>(SuoControllore))
		{
			Suo->ClientAvviso(FText::Format(LOCTEXT("TiConsegna", "{0}, corriere, ti mette in mano una lettera."), FText::FromString(Tessera.Nome)), 4.f, 0.f);
		}
		// gli si apre la posta, per leggerla subito (una lettera a mano si legge dove si e')
		Lui->ClientPosta(ValdorsoPosta::Vista(Registro, Per, Ora), true);
	}
}

const FValdorsoTessera& UValdorsoZainoComponent::TesseraVera()
{
	TesseraDiProva();
	return Tessera.Tessera;
}

void UValdorsoZainoComponent::Timbra(const FString& Timbro)
{
	TesseraDiProva();
	ValdorsoControlli::AggiungiTimbro(Tessera.Tessera, Timbro);
	// anche nel personaggio, cosi' resta nel suo file al prossimo salvataggio
	if (UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(GetWorld()))
	{
		if (FValdorsoPersonaggio* Dati = Archivista->PersonaggioPerNome(Tessera.Nome))
		{
			ValdorsoControlli::AggiungiTimbro(Dati->Tessera, Timbro);
		}
	}
	Cambiato();
}

FString UValdorsoZainoComponent::NomeSullaTessera()
{
	TesseraDiProva();
	return Tessera.Nome;
}

void UValdorsoZainoComponent::MostraFoglio(FValdorsoContrattoVista Vista)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	Vista.bSoloLettura = true;
	if (Vista.Tipo.IsNone())
	{
		Vista.Tipo = FName(TEXT("Foglio"));
	}
	ClientContratto(Vista);
}

void UValdorsoZainoComponent::ClientContratto_Implementation(const FValdorsoContrattoVista& Vista)
{
	ContrattoInArrivo = Vista;
	ContrattoProve = 0;
	ProvaAdAprireIlContratto();
}

void UValdorsoZainoComponent::ProvaAdAprireIlContratto()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UWorld* Mondo = GetWorld();
	if (!Controllore || !Mondo || ContrattoInArrivo.Tipo.IsNone())
	{
		return;
	}
	if (ValdorsoContrattoSchermo::Apri(Controllore, ContrattoInArrivo))
	{
		ContrattoInArrivo = FValdorsoContrattoVista();
		return;
	}
	// il dialogo con chi porge il foglio si sta ancora chiudendo: si riprova per un paio di secondi
	if (++ContrattoProve <= 10)
	{
		Mondo->GetTimerManager().SetTimer(ContrattoTimer, FTimerDelegate::CreateUObject(this, &UValdorsoZainoComponent::ProvaAdAprireIlContratto), 0.2f, false);
		return;
	}
	const bool bEraUnFoglio = ContrattoInArrivo.bSoloLettura;
	ContrattoInArrivo = FValdorsoContrattoVista();
	if (bEraUnFoglio)
	{
		// (19/11) un foglio solo da leggere (il registro della ronda): se non si apre, pazienza
		return;
	}
	if (AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore))
	{
		Nostro->ClientAvviso(LOCTEXT("ContrattoOccupato", "Chiudi quello che hai aperto e chiedi di nuovo il contratto."), 4.f, 0.f);
	}
}

void UValdorsoZainoComponent::ServerFirmaContratto_Implementation(FName Tipo, const FString& Firma)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	const UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || TroppeRichieste())
	{
		return;
	}
	const FName Offerto = ContrattoOfferto;
	AActor* DaChi = ContrattoDa.Get();
	const bool bVale = !Offerto.IsNone() && Offerto == Tipo && Mondo->GetTimeSeconds() <= ContrattoFino
		&& DaChi && FVector::DistSquared(DaChi->GetActorLocation(), Corpo->GetActorLocation()) <= FMath::Square(800.f);
	if (!bVale)
	{
		ContrattoOfferto = NAME_None;
		ContrattoDa.Reset();
		Avvisa(LOCTEXT("ContrattoScaduto", "Il foglio non e' piu' sul tavolo: chiedilo di nuovo."), 4.f);
		return;
	}
	// la firma: disegnata (con i limiti del Registro) o con il nome ("@")
	FString Vera = Firma.Left(ValdorsoRegistro::MassimoLunghezzaFirma);
	if (Vera != ValdorsoRegistro::FirmaColNome && !ValdorsoRegistro::ProblemaFirma(Vera, true).IsEmpty())
	{
		Avvisa(LOCTEXT("ContrattoSenzaFirma", "Senza una firma vera il contratto non vale."), 4.f);
		return;
	}
	// un contratto si firma una volta sola (secondo controllo: una firma respinta non consuma l'offerta)
	ContrattoOfferto = NAME_None;
	ContrattoDa.Reset();
	if (Tipo == ValdorsoMilizia::TipoContratto)
	{
		ValdorsoMilizia::Firmato(Controllore, DaChi, Vera);
	}
}

void UValdorsoZainoComponent::ClientApriBottega_Implementation(uint8 Banco)
{
	ValdorsoBottegaSchermo::Apri(Cast<APlayerController>(GetOwner()),
		static_cast<EValdorsoTipoBanco>(FMath::Min<uint8>(Banco, static_cast<uint8>(EValdorsoTipoBanco::Armaiolo))));
}

// --- (17/12, v0.2.10 voce 1) Le lettere e la posta (ValdorsoPosta.h) ---------------------------------------

void UValdorsoZainoComponent::ApriPosta()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	TesseraDiProva();
	RitiraCassa();
	ClientPosta(ValdorsoPosta::Vista(ValdorsoPosta::Registro(Mondo), Tessera.Nome, FDateTime::UtcNow().ToUnixTimestamp()), true);
}

void UValdorsoZainoComponent::RitiraCassa()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || Tessera.Nome.IsEmpty())
	{
		return;
	}
	// (29/12) le opere da scrivano (accordi registrati firmati quando non c'era)
	const int32 Opere = ValdorsoPosta::RitiraOpere(ValdorsoPosta::Registro(Mondo), Tessera.Nome);
	if (Opere > 0)
	{
		ValdorsoArti::AggiungiOpera(Zaino, EValdorsoArte::Scrivani, Opere);
		Cambiato();
		ValdorsoPosta::Salva(Mondo);
		Avvisa(FText::Format(LOCTEXT("OpereScrivano", "Gli accordi che hai registrato sono stati firmati: {0} opere in piu' da scrivano."), FText::AsNumber(Opere)), 4.f);
	}
	const int32 Quanto = ValdorsoPosta::Ritira(ValdorsoPosta::Registro(Mondo), Tessera.Nome);
	if (Quanto <= 0)
	{
		return;
	}
	ValdorsoMonete::Aggiungi(Zaino.Monete, Zaino.Ghiande, Quanto, 0);
	Cambiato();
	ValdorsoPosta::Salva(Mondo);
	PostaCassa = 0;
	Avvisa(FText::Format(LOCTEXT("Ritirato", "Gemma apre la cassa e ti conta {0} che ti spettano."), FText::FromString(ValdorsoMonete::Testo(Quanto, 0))), 5.f);
}

void UValdorsoZainoComponent::ServerFoglio_Implementation(uint8 Azione, const FString& Id, const FString& A, int32 Numero, int32 Giorni, const FString& Testo)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || Azione > 6 || Id.Len() > 64 || A.Len() > 80 || Testo.Len() > ValdorsoPosta::AccordoLunghezza * 2 || TroppeRichieste())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	if (!ValdorsoPosta::AllaPosta(Corpo))
	{
		Avvisa(LOCTEXT("LontanoFogli", "Sei troppo lontano da Gemma."), 2.5f);
		return;
	}
	TesseraDiProva();
	const FString Io = Tessera.Nome;
	if (Io.IsEmpty())
	{
		return;
	}
	const int64 Ora = FDateTime::UtcNow().ToUnixTimestamp();
	FValdorsoPostaRegistro& Registro = ValdorsoPosta::Registro(Mondo);
	bool bCambiato = false;
	if (Azione <= 1)
	{
		const uint8 Tipo = Azione == 0 ? ValdorsoPosta::FoglioPrestito : ValdorsoPosta::FoglioAccordo;
		bool bEsiste = false;
		const FString Vero = DestinatarioVero(A, bEsiste);
		const FString Pulito = ValdorsoPosta::Pulisci(Testo).Left(ValdorsoPosta::AccordoLunghezza);
		const FText Perche = ValdorsoPosta::PercheNoFoglio(Registro, Tipo, Io, Vero, bEsiste, Numero, Giorni, Pulito);
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 4.f);
		}
		else if (Tipo == ValdorsoPosta::FoglioPrestito && !ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, Numero, 0))
		{
			Avvisa(FText::Format(LOCTEXT("PrestitoNonBastano", "Per prestare {0} devi averli: Gemma li tiene finche' l'altro non firma."),
				FText::FromString(ValdorsoMonete::Testo(Numero, 0))), 4.f);
		}
		else
		{
			if (Tipo == ValdorsoPosta::FoglioPrestito)
			{
				ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, Numero, 0);
				Cambiato();
			}
			const FString NuovoId = ValdorsoPosta::Proponi(Registro, Tipo, Io, Vero, Numero, Giorni, Pulito, Ora);
			bCambiato = true;
			// (29/12) un accordo scritto da uno scrivano Lavorante (o Maestro) e' registrato, come da un notaio
			if (Tipo == ValdorsoPosta::FoglioAccordo && ValdorsoArti::Grado(Zaino, EValdorsoArte::Scrivani) >= EValdorsoGradoArte::Lavorante)
			{
				if (FValdorsoFoglio* Nuovo = ValdorsoPosta::FoglioDi(Registro, NuovoId, Io))
				{
					Nuovo->Notaio = Io;
				}
			}
			ValdorsoRegistroEventi::Annota(Tipo == ValdorsoPosta::FoglioPrestito ? TEXT("PrestitoProposto") : TEXT("AccordoProposto"), Corpo, nullptr,
				Corpo->GetActorLocation(), FString::Printf(TEXT("%s a %s, %d Lucio, %d giorni (%s)"), *Io, *Vero, Numero, Giorni, *NuovoId));
			Avvisa(Tipo == ValdorsoPosta::FoglioPrestito
				? FText::Format(LOCTEXT("PrestitoProposto", "Gemma mette i soldi nella cassa e scrive il foglio: {0} lo trovera' da lei, da firmare."), FText::FromString(Vero))
				: FText::Format(LOCTEXT("AccordoProposto", "Gemma ripone il foglio: {0} lo trovera' da lei, da firmare."), FText::FromString(Vero)), 5.f);
		}
	}
	else if (Azione == 2)
	{
		bCambiato = ValdorsoPosta::Accetta(Registro, Id, Io, Ora);
		if (bCambiato)
		{
			ValdorsoRegistroEventi::Annota(TEXT("FoglioFirmato"), Corpo, nullptr, Corpo->GetActorLocation(), FString::Printf(TEXT("%s firma %s"), *Io, *Id));
			Avvisa(LOCTEXT("Firmato", "Imprimi il tuo sigillo accanto all'altro: il foglio e' firmato."), 4.f);
		}
	}
	else if (Azione == 3 || Azione == 4)
	{
		bCambiato = Azione == 3 ? ValdorsoPosta::Rifiuta(Registro, Id, Io) : ValdorsoPosta::Annulla(Registro, Id, Io);
		if (bCambiato)
		{
			ValdorsoRegistroEventi::Annota(Azione == 3 ? TEXT("FoglioRifiutato") : TEXT("FoglioAnnullato"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s %s"), *Io, *Id));
		}
	}
	else if (Azione == 5)
	{
		FValdorsoFoglio* F = ValdorsoPosta::FoglioDi(Registro, Id, Io);
		const int32 Quanto = F ? FMath::Min(Numero, ValdorsoPosta::Debito(*F)) : 0;
		if (Quanto < 1)
		{
			return;
		}
		if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, Quanto, 0))
		{
			Avvisa(FText::Format(LOCTEXT("RataNonBasta", "Non hai {0}."), FText::FromString(ValdorsoMonete::Testo(Quanto, 0))), 3.f);
		}
		else if (ValdorsoPosta::Restituisci(Registro, Id, Io, Quanto) == Quanto)
		{
			ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, Quanto, 0);
			Cambiato();
			bCambiato = true;
			ValdorsoRegistroEventi::Annota(TEXT("Rata"), Corpo, nullptr, Corpo->GetActorLocation(), FString::Printf(TEXT("%s restituisce %d Lucio (%s)"), *Io, Quanto, *Id));
			Avvisa(FText::Format(LOCTEXT("RataData", "Gemma mette {0} nella cassa, per {1}."), FText::FromString(ValdorsoMonete::Testo(Quanto, 0)), FText::FromString(F->Da)), 4.f);
		}
	}
	else
	{
		bCambiato = ValdorsoPosta::ButtaCopia(Registro, Id, Io);
	}
	if (bCambiato)
	{
		ValdorsoPosta::Salva(Mondo);
	}
	RitiraCassa();
	ClientPosta(ValdorsoPosta::Vista(Registro, Io, Ora), false);
}

void UValdorsoZainoComponent::ClientPosta_Implementation(const FValdorsoPostaVista& Vista, bool bApri)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	if (ValdorsoPostaSchermo::Aperta(Controllore))
	{
		ValdorsoPostaSchermo::Apri(Controllore, Vista);
		return;
	}
	if (!bApri)
	{
		return;
	}
	PostaInArrivo = Vista;
	bPostaInArrivo = true;
	PostaProve = 0;
	ProvaAdAprireLaPosta();
}

void UValdorsoZainoComponent::ProvaAdAprireLaPosta()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UWorld* Mondo = GetWorld();
	if (!Controllore || !Mondo || !bPostaInArrivo)
	{
		return;
	}
	if (ValdorsoPostaSchermo::Apri(Controllore, PostaInArrivo))
	{
		bPostaInArrivo = false;
		return;
	}
	// il dialogo con Gemma si sta ancora chiudendo: si riprova per un paio di secondi
	if (++PostaProve <= 10)
	{
		Mondo->GetTimerManager().SetTimer(PostaTimer, FTimerDelegate::CreateUObject(this, &UValdorsoZainoComponent::ProvaAdAprireLaPosta), 0.2f, false);
		return;
	}
	bPostaInArrivo = false;
	if (AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore))
	{
		Nostro->ClientAvviso(LOCTEXT("PostaOccupata", "Chiudi quello che hai aperto e chiedi di nuovo la posta a Gemma."), 4.f, 0.f);
	}
}

void UValdorsoZainoComponent::ClientLettera_Implementation(const FValdorsoLetteraAperta& Lettera)
{
	ValdorsoPostaSchermo::MostraLettera(Cast<APlayerController>(GetOwner()), Lettera);
}

FString UValdorsoZainoComponent::DestinatarioVero(const FString& A, bool& bEsiste)
{
	bEsiste = false;
	const FString Nome = A.TrimStartAndEnd();
	UWorld* Mondo = GetWorld();
	if (Nome.IsEmpty() || !Mondo)
	{
		return Nome;
	}
	// chi e' nella valle adesso (anche con la tessera di prova dell'editor, e anche se stesso)
	for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
	{
		UValdorsoZainoComponent* Altro = UValdorsoZainoComponent::Di(It->Get());
		if (!Altro || (Altro != this && !Altro->HaPersonaggio()))
		{
			continue;
		}
		const FString Suo = Altro->NomeSullaTessera();
		if (!Suo.IsEmpty() && Suo.Equals(Nome, ESearchCase::IgnoreCase))
		{
			bEsiste = true;
			return Suo;
		}
	}
	// chi ha un personaggio nell'archivio, anche se adesso non c'e'
	if (UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo))
	{
		if (const FValdorsoPersonaggio* Dati = Archivista->PersonaggioPerNome(Nome))
		{
			bEsiste = true;
			return Dati->Nome;
		}
	}
	return Nome;
}

void UValdorsoZainoComponent::ServerPosta_Implementation(uint8 Azione, const FString& Id, const FString& A, const FString& Testo)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || Azione > 6 || Id.Len() > 64 || A.Len() > 80 || Testo.Len() > ValdorsoPosta::LunghezzaMassima * 2 || TroppeRichieste())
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
	FValdorsoPostaRegistro& Registro = ValdorsoPosta::Registro(Mondo);
	// il server non si fida: il colono deve essere davvero da Gemma. (29/12) Una lettera consegnata a mano da un
	// corriere si legge dove si e'.
	if (!ValdorsoPosta::AllaPosta(Corpo))
	{
		// (e il corriere apre di nascosto quelle che porta dove vuole)
		const FValdorsoLettera* AMano = (Azione == 1 || Azione == 6) ? ValdorsoPosta::LetteraPerId(Registro, Id) : nullptr;
		const bool bLaRiceve = AMano && Azione == 1 && !AMano->ConsegnataDa.IsEmpty() && AMano->A.Equals(Io, ESearchCase::IgnoreCase);
		const bool bLaPorta = AMano && Azione == 6 && AMano->bASacca && AMano->Corriere.Equals(Io, ESearchCase::IgnoreCase);
		if (!bLaRiceve && !bLaPorta)
		{
			Avvisa(LOCTEXT("LontanoPosta", "Sei troppo lontano da Gemma e dalla posta."), 2.5f);
			return;
		}
	}
	// (29/12) lo scrivano: da Garzone la bella grafia; l'occhio per i sigilli falsi e la cera rifatta
	const EValdorsoGradoArte GradoScrivano = ValdorsoArti::Grado(Zaino, EValdorsoArte::Scrivani);
	const int32 Occhio = GradoScrivano >= EValdorsoGradoArte::Lavorante ? 100 : (GradoScrivano == EValdorsoGradoArte::Garzone ? 60 : 0);
	bool bSpedita = false;
	if (Azione == 0)
	{
		bool bEsiste = false;
		const FString Vero = DestinatarioVero(A, bEsiste);
		const FString Pulito = ValdorsoPosta::Pulisci(Testo);
		// Id dice come parte: "falso" (con l'anello falso) e/o "g=N" (29/12: al futuro, fra N giorni), separati da ';'
		TArray<FString> Modi;
		Id.ParseIntoArray(Modi, TEXT(";"), true);
		const bool bFalsa = Modi.Contains(TEXT("falso"));
		const bool bAMano = Modi.Contains(TEXT("mano"));
		int32 Giorni = 0;
		for (const FString& Modo : Modi)
		{
			if (Modo.StartsWith(TEXT("g=")))
			{
				LexFromString(Giorni, *Modo.Mid(2));
			}
		}
		FText Perche = ValdorsoPosta::PercheNo(Registro, Io, Vero, Pulito, bEsiste, Ora, Giorni);
		if (Perche.IsEmpty() && bAMano && Giorni > 0)
		{
			Perche = LOCTEXT("ManoFuturo", "Una lettera a mano parte adesso: per il futuro la tiene Gemma.");
		}
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 4.f);
			ClientPosta(ValdorsoPosta::Vista(Registro, Io, Ora), false);
			return;
		}
		const int32 PagaMano = bAMano ? ValdorsoPosta::PagaCorriereLucio : 0;
		if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, PagaMano, ValdorsoPosta::PrezzoGhiande))
		{
			Avvisa(FText::Format(LOCTEXT("PostaCosta2", "Carta, ceralacca e corriere costano {0}: non ti bastano."),
				FText::FromString(ValdorsoMonete::Testo(PagaMano, ValdorsoPosta::PrezzoGhiande))), 4.f);
			ClientPosta(ValdorsoPosta::Vista(Registro, Io, Ora), false);
			return;
		}
		// (28/12 notte) con l'anello falso: chi riceve la vede firmata dall'altro
		const FString Vittima = bFalsa ? ValdorsoPosta::AnelloFalsoDi(Registro, Io) : FString();
		if (bFalsa && Vittima.IsEmpty())
		{
			Avvisa(LOCTEXT("SenzaAnelloFalso", "Non hai un anello falso."), 2.5f);
			return;
		}
		FString NuovoId;
		if (!(bFalsa ? ValdorsoPosta::ScriviFalsa(Registro, Io, Vero, Pulito, Ora, NuovoId, Giorni)
			: ValdorsoPosta::Scrivi(Registro, Io, Vero, Pulito, Ora, NuovoId, Giorni)))
		{
			return;
		}
		ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, PagaMano, ValdorsoPosta::PrezzoGhiande);
		Cambiato();
		if (bAMano)
		{
			ValdorsoPosta::MettiInSacca(Registro, NuovoId, PagaMano, Ora);
		}
		// (29/12) lo scrivano scrive in bella grafia; mandata a un altro e' un'opera (al massimo qualcuna al giorno)
		if (GradoScrivano >= EValdorsoGradoArte::Garzone)
		{
			if (FValdorsoLettera* Scritta = ValdorsoPosta::LetteraPerId(Registro, NuovoId))
			{
				Scritta->Scrivano = Io;
			}
			const int64 GiornoOggi = Ora / ValdorsoMilizia::SecondiPerGiorno;
			if (GiornoOpereScrivano != GiornoOggi)
			{
				GiornoOpereScrivano = GiornoOggi;
				OpereScrivanoOggi = 0;
			}
			if (!Vero.Equals(Io, ESearchCase::IgnoreCase) && OpereScrivanoOggi < ValdorsoPosta::OpereScrivanoGiorno)
			{
				++OpereScrivanoOggi;
				ValdorsoArti::AggiungiOpera(Zaino, EValdorsoArte::Scrivani);
			}
		}
		if (UValdorsoCrescitaComponent* Crescita = UValdorsoCrescitaComponent::Di(Controllore))
		{
			Crescita->Usa(FName(TEXT("Studio")), 1.f);
		}
		ValdorsoPosta::Salva(Mondo);
		// per lo staff: chi scrive a chi (il testo resta nel registro della posta)
		ValdorsoRegistroEventi::Annota(bFalsa ? TEXT("LetteraFalsa") : TEXT("Lettera"), Corpo, nullptr, Corpo->GetActorLocation(),
			(bFalsa ? FString::Printf(TEXT("%s a %s FIRMATA %s (anello falso), %d lettere (%s)"), *Io, *Vero, *Vittima, Pulito.Len(), *NuovoId)
				: FString::Printf(TEXT("%s a %s, %d lettere (%s)"), *Io, *Vero, Pulito.Len(), *NuovoId))
				+ (Giorni > 0 ? FString::Printf(TEXT(", al futuro fra %d giorni"), Giorni) : FString()));
		Avvisa(bAMano
			? FText::Format(LOCTEXT("SpeditaMano", "Gemma mette la lettera per {0} nella sacca dei corrieri: la portera' a mano il primo che la prende."), FText::FromString(Vero))
			: Giorni > 0
			? FText::Format(LOCTEXT("SpeditaFuturo", "Gemma chiude la lettera in fondo alla cassetta: la dara' a {0} fra {1} giorni, non un giorno prima."),
				FText::FromString(Vero), FText::AsNumber(Giorni))
			: FText::Format(LOCTEXT("Spedita", "Gemma sigilla la lettera con il tuo nome e la mette nella sacca del corriere: arriva a {0} fra una decina di minuti."),
				FText::FromString(Vero)), 5.f);
		bSpedita = true;
	}
	else if (Azione == 1)
	{
		FValdorsoLetteraAperta Lettera;
		if (!ValdorsoPosta::Leggi(Registro, Id, Io, Ora, Lettera, Occhio))
		{
			Avvisa(LOCTEXT("LetteraSparita", "Quella lettera non c'e' piu'."), 2.5f);
		}
		else
		{
			if (Lettera.bSigilloRottoAdesso)
			{
				ValdorsoPosta::Salva(Mondo);
			}
			ClientLettera(Lettera);
		}
	}
	else if (Azione == 2)
	{
		if (ValdorsoPosta::Butta(Registro, Id, Io, Ora))
		{
			ValdorsoPosta::Salva(Mondo);
		}
	}
	else if (Azione == 5)
	{
		// (29/12) il corriere prende una lettera dalla sacca
		const FText Perche = ValdorsoPosta::PercheNoPrendi(Registro, Id, Io);
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 3.f);
		}
		else if (ValdorsoPosta::PrendiDallaSacca(Registro, Id, Io, Ora))
		{
			ValdorsoPosta::Salva(Mondo);
			const FValdorsoLettera* Presa = ValdorsoPosta::LetteraPerId(Registro, Id);
			ValdorsoRegistroEventi::Annota(TEXT("CorrierePrende"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s prende la lettera %s per %s"), *Io, *Id, Presa ? *Presa->A : TEXT("?")));
			Avvisa(FText::Format(LOCTEXT("Presa", "Metti nella borsa la lettera per {0}: hai due ore. Quando le arrivi vicino, gliela consegni."),
				FText::FromString(Presa ? Presa->A : FString())), 5.f);
		}
	}
	else if (Azione == 6)
	{
		// (29/12) il corriere la apre di nascosto (e la risigilla: chi la riceve potrebbe accorgersene)
		FValdorsoLetteraAperta Lettera;
		if (ValdorsoPosta::ApriDiNascosto(Registro, Id, Io, Lettera))
		{
			ValdorsoPosta::Salva(Mondo);
			ValdorsoRegistroEventi::Annota(TEXT("ApertaDiNascosto"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s apre di nascosto la lettera %s di %s per %s"), *Io, *Id, *Lettera.Da, *Lettera.A));
			ClientLettera(Lettera);
		}
	}
	else if (Azione == 4)
	{
		// (28/12 notte) l'anello falso: A = di chi copiare il sigillo (un colono che esiste, non se stessi)
		bool bEsiste = false;
		const FString Vittima = DestinatarioVero(A, bEsiste);
		if (!bEsiste || Vittima.Equals(Io, ESearchCase::IgnoreCase))
		{
			Avvisa(bEsiste ? LOCTEXT("FalsoTuo", "Il tuo sigillo ce l'hai gia'.")
				: FText::Format(LOCTEXT("FalsoNessuno", "Nella valle nessuno si chiama {0}."), FText::FromString(A.TrimStartAndEnd())), 3.f);
		}
		else if (!ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, ValdorsoPosta::PrezzoFalsoLucio, 0))
		{
			Avvisa(FText::Format(LOCTEXT("FalsoCosta", "Un incisore che lavora di nascosto vuole {0}: non ti bastano."),
				FText::FromString(ValdorsoMonete::Testo(ValdorsoPosta::PrezzoFalsoLucio, 0))), 4.f);
		}
		else if (ValdorsoPosta::FaiAnelloFalso(Registro, Io, Vittima))
		{
			ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, ValdorsoPosta::PrezzoFalsoLucio, 0);
			Cambiato();
			ValdorsoPosta::Salva(Mondo);
			ValdorsoRegistroEventi::Annota(TEXT("AnelloFalso"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s si fa l'anello falso di %s"), *Io, *Vittima));
			Avvisa(FText::Format(LOCTEXT("FalsoFatto", "In un angolo dell'osteria un incisore di passaggio ti fa, di nascosto, un anello che copia il sigillo di {0}. Non e' perfetto: chi guarda bene potrebbe accorgersene."),
				FText::FromString(Vittima)), 5.f);
		}
	}
	else
	{
		// (28/12, voce «I sigilli di ceralacca») farsi il sigillo: A = il colore della cera, Testo = il simbolo
		int32 Colore = -1, Simbolo = -1;
		LexFromString(Colore, *A);
		LexFromString(Simbolo, *Testo);
		if (Colore < 0 || Colore >= ValdorsoPosta::NumeroColori || Simbolo < 0 || Simbolo >= ValdorsoPosta::NumeroSimboli)
		{
			return;
		}
		const FValdorsoSigillo* Prima = ValdorsoPosta::SigilloDi(Registro, Io);
		if (Prima && Prima->Colore == Colore && Prima->Simbolo == Simbolo)
		{
			Avvisa(LOCTEXT("SigilloUguale", "Il tuo sigillo e' gia' cosi'."), 2.5f);
		}
		else if (Prima && !ValdorsoMonete::Bastano(Zaino.Monete, Zaino.Ghiande, 0, ValdorsoPosta::PrezzoSigillo))
		{
			Avvisa(FText::Format(LOCTEXT("SigilloCosta", "Un anello nuovo dall'incisore costa {0}: non ti bastano."),
				FText::FromString(ValdorsoMonete::Testo(0, ValdorsoPosta::PrezzoSigillo))), 4.f);
		}
		else if (ValdorsoPosta::FaiSigillo(Registro, Io, static_cast<uint8>(Colore), static_cast<uint8>(Simbolo)))
		{
			if (Prima)
			{
				ValdorsoMonete::Togli(Zaino.Monete, Zaino.Ghiande, 0, ValdorsoPosta::PrezzoSigillo);
				Cambiato();
			}
			ValdorsoPosta::Salva(Mondo);
			ValdorsoRegistroEventi::Annota(TEXT("Sigillo"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s: cera %s, %s"), *Io, *ValdorsoPosta::NomeColore(static_cast<uint8>(Colore)), *ValdorsoPosta::NomeSimbolo(static_cast<uint8>(Simbolo))));
			Avvisa(FText::Format(LOCTEXT("SigilloFatto", "Il tuo sigillo: {0}. Le tue lettere partiranno cosi'."),
				FText::FromString(ValdorsoPosta::DescriviSigillo(static_cast<uint8>(Colore), static_cast<uint8>(Simbolo), Io))), 5.f);
		}
	}
	FValdorsoPostaVista Vista = ValdorsoPosta::Vista(Registro, Io, Ora);
	Vista.bSpedita = bSpedita;
	ClientPosta(Vista, false);
}

// --- (10/12, v0.2.9 voce 8) La Loggia degli artigiani: il Libro delle Arti, la bacheca, il registro (ValdorsoLoggia.h) ---

FValdorsoLibroVista UValdorsoZainoComponent::LibroDiAdesso()
{
	TesseraDiProva();
	const UValdorsoCrescitaComponent* Crescita = UValdorsoCrescitaComponent::Di(Cast<APlayerController>(GetOwner()));
	FValdorsoLibroVista Libro = ValdorsoLoggia::Vista(Zaino, Tessera.Nome, [Crescita](EValdorsoArte Arte)
	{
		return Crescita ? ValdorsoCrescere::Punti(Crescita->Contenuto(), ValdorsoArti::Abilita(Arte)) : 0.f;
	});
	// (17/12, v0.2.9 voce 10) la bottega: da maestro gli allievi, la fama e chi c'e' li' vicino; da allievo il maestro;
	// e una proposta da accettare
	UWorld* Mondo = GetWorld();
	if (!Mondo || Tessera.Nome.IsEmpty())
	{
		return Libro;
	}
	const FString Io = Tessera.Nome;
	const FValdorsoBotteghe& Registro = ValdorsoLoggia::Botteghe(Mondo);
	EValdorsoArte ArteMaestro = EValdorsoArte::Fabbri;
	if (ValdorsoArti::ArteDaMaestro(Zaino, ArteMaestro))
	{
		Libro.ArteMaestro = static_cast<uint8>(ArteMaestro);
		ValdorsoLoggia::AllieviDi(Registro, Io, &Libro.Allievi);
		Libro.Fama = ValdorsoLoggia::FamaDi(Registro, Io);
		const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
		const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
		float Migliore = ValdorsoLoggia::Raggio;
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); Corpo && It; ++It)
		{
			UValdorsoZainoComponent* Altro = UValdorsoZainoComponent::Di(It->Get());
			const APawn* SuoCorpo = It->Get() ? It->Get()->GetPawn() : nullptr;
			if (!Altro || Altro == this || !Altro->HaPersonaggio() || !SuoCorpo)
			{
				continue;
			}
			const float Distanza = FVector::Dist(SuoCorpo->GetActorLocation(), Corpo->GetActorLocation());
			if (Distanza > Migliore)
			{
				continue;
			}
			Migliore = Distanza;
			Libro.Vicino = Altro->NomeSullaTessera();
			Libro.PercheNoVicino = ValdorsoArti::PercheNoBottega(EValdorsoGradoArte::Maestro, ValdorsoArti::Grado(Altro->Contenuto(), ArteMaestro), ArteMaestro,
				Libro.Allievi.Num(), ValdorsoLoggia::MaestroDi(Registro, Libro.Vicino) != nullptr, Libro.Vicino == Io).ToString();
		}
	}
	if (const FValdorsoABottega* Mio = ValdorsoLoggia::MaestroDi(Registro, Io))
	{
		Libro.Maestro = Mio->Maestro;
		Libro.ArteBottega = Mio->Arte;
	}
	FString ChiPropone;
	EValdorsoArte ArteProposta = EValdorsoArte::Fabbri;
	if (ValdorsoLoggia::PropostaPer(Io, Mondo->GetTimeSeconds(), ChiPropone, ArteProposta))
	{
		Libro.Proposta = ChiPropone;
		Libro.ArteProposta = static_cast<uint8>(ArteProposta);
	}
	return Libro;
}

UValdorsoZainoComponent* UValdorsoZainoComponent::ColonoDiNome(const FString& Nome)
{
	UWorld* Mondo = GetWorld();
	if (!Mondo || Nome.IsEmpty())
	{
		return nullptr;
	}
	for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
	{
		UValdorsoZainoComponent* Altro = UValdorsoZainoComponent::Di(It->Get());
		if (Altro && (Altro == this || Altro->HaPersonaggio()) && Altro->NomeSullaTessera() == Nome)
		{
			return Altro;
		}
	}
	return nullptr;
}

float UValdorsoZainoComponent::CrescitaABottega(EValdorsoArte Arte)
{
	UWorld* Mondo = GetWorld();
	if (!Mondo)
	{
		return 1.f;
	}
	TesseraDiProva();
	const FValdorsoABottega* Mio = ValdorsoLoggia::MaestroDi(ValdorsoLoggia::Botteghe(Mondo), Tessera.Nome);
	if (!Mio || Mio->Arte != static_cast<uint8>(Arte))
	{
		return 1.f;
	}
	// il maestro e' li' vicino (nella valle adesso, a meno di 15 m)?
	const FString SuoMaestro = Mio->Maestro;
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	const UValdorsoZainoComponent* Lui = ColonoDiNome(SuoMaestro);
	const APlayerController* SuoControllore = Lui ? Cast<APlayerController>(Lui->GetOwner()) : nullptr;
	const APawn* SuoCorpo = SuoControllore ? SuoControllore->GetPawn() : nullptr;
	const bool bVicino = Corpo && SuoCorpo && SuoCorpo != Corpo
		&& FVector::Dist(Corpo->GetActorLocation(), SuoCorpo->GetActorLocation()) <= ValdorsoArti::MaestroVicino;
	return ValdorsoArti::CrescitaABottega(true, bVicino);
}

void UValdorsoZainoComponent::ApriLoggia(uint8 Posto)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	if (!Controllore || !Controllore->HasAuthority())
	{
		return;
	}
	const EValdorsoPostoLoggia Quale = static_cast<EValdorsoPostoLoggia>(FMath::Min<uint8>(Posto, static_cast<uint8>(EValdorsoPostoLoggia::Registro)));
	if (Quale == EValdorsoPostoLoggia::Libro)
	{
		ClientLibro(LibroDiAdesso());
		return;
	}
	FValdorsoContrattoVista Foglio;
	Foglio.Intestazione = TEXT("LOGGIA DI VALDORSO");
	Foglio.Controparte = TEXT("Quello che porta il tuo marchio, porta il tuo nome.");
	if (Quale == EValdorsoPostoLoggia::Bacheca)
	{
		Foglio.Tipo = FName(TEXT("BachecaLoggia"));
		Foglio.Titolo = TEXT("Le Arti di Valdorso");
		Foglio.Righe = ValdorsoLoggia::Regole();
		MostraFoglio(Foglio);
		return;
	}
	// il registro dei marchi: quelli dei coloni che sono nella valle adesso (il colono stesso per primo)
	Foglio.Tipo = FName(TEXT("RegistroMarchi"));
	Foglio.Titolo = TEXT("Il registro dei marchi");
	TesseraDiProva();
	// (17/12, v0.2.9 voce 10) dei maestri anche gli allievi e la fama di maestro
	const FValdorsoBotteghe& RegistroBotteghe = ValdorsoLoggia::Botteghe(GetWorld());
	const FString Mio = ValdorsoLoggia::RigaRegistro(Zaino, Tessera.Nome, RegistroBotteghe);
	if (!Mio.IsEmpty())
	{
		Foglio.Righe.Add(Mio);
	}
	if (UWorld* Mondo = GetWorld())
	{
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			UValdorsoZainoComponent* Altro = UValdorsoZainoComponent::Di(It->Get());
			if (!Altro || Altro == this || !Altro->HaPersonaggio())
			{
				continue;
			}
			const FString Suo = ValdorsoLoggia::RigaRegistro(Altro->Contenuto(), Altro->NomeSullaTessera(), RegistroBotteghe);
			if (!Suo.IsEmpty())
			{
				Foglio.Righe.Add(Suo);
			}
		}
	}
	if (Foglio.Righe.IsEmpty())
	{
		Foglio.Righe.Add(TEXT("Nessun marchio, per ora. Il primo lavorante della valle scrivera' qui il suo."));
	}
	Foglio.Righe.Add(TEXT("(Si leggono i marchi dei coloni che sono nella valle adesso.)"));
	MostraFoglio(Foglio);
}

void UValdorsoZainoComponent::ClientLibro_Implementation(const FValdorsoLibroVista& Vista)
{
	ValdorsoLibroSchermo::Apri(Cast<APlayerController>(GetOwner()), Vista);
}

void UValdorsoZainoComponent::ServerArte_Implementation(uint8 Arte, bool bLascia)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	if (!Corpo || Arte >= ValdorsoArti::NumeroArti || TroppeRichieste())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	// il server non si fida: il colono deve essere davvero al Libro
	if (!ValdorsoLoggia::Vicino(Corpo, EValdorsoPostoLoggia::Libro))
	{
		Avvisa(LOCTEXT("LontanoLibro", "Sei troppo lontano dal Libro delle Arti."), 2.f);
		return;
	}
	const EValdorsoArte Quale = static_cast<EValdorsoArte>(Arte);
	const FText NomeArte = FText::FromString(ValdorsoArti::Nome(Quale));
	TesseraDiProva();
	if (bLascia)
	{
		const EValdorsoGradoArte Era = ValdorsoArti::Grado(Zaino, Quale);
		if (ValdorsoArti::Lascia(Zaino, Quale))
		{
			Cambiato();
			ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("lascia l'Arte dei %s (era %s)"), ValdorsoArti::Nome(Quale), ValdorsoArti::NomeGrado(Era)));
			Avvisa(FText::Format(LOCTEXT("Lasciata", "Hai lasciato l'Arte dei {0}: torni Novizio."), NomeArte), 3.f);
			// (17/12, v0.2.9 voce 10) chi lascia l'Arte in cui era Maestro chiude la sua bottega
			if (Era == EValdorsoGradoArte::Maestro && GetWorld()
				&& ValdorsoLoggia::ChiudiTutte(ValdorsoLoggia::Botteghe(GetWorld()), Tessera.Nome) > 0)
			{
				ValdorsoLoggia::SalvaBotteghe(GetWorld());
			}
		}
	}
	else
	{
		const UValdorsoCrescitaComponent* Crescita = UValdorsoCrescitaComponent::Di(Controllore);
		const float Punti = Crescita ? ValdorsoCrescere::Punti(Crescita->Contenuto(), ValdorsoArti::Abilita(Quale)) : 0.f;
		const int32 Capolavoro = ValdorsoArti::CapolavoroNelloZaino(Zaino, Quale, Tessera.Nome);
		const FText Perche = ValdorsoArti::PercheNoSale(Zaino, Quale, Punti, Capolavoro);
		if (!Perche.IsEmpty() || !ValdorsoArti::Sali(Zaino, Quale, Punti, Capolavoro))
		{
			Avvisa(Perche.IsEmpty() ? LOCTEXT("NonSale", "Il Libro non ti scrive, per ora.") : Perche, 3.f);
		}
		else
		{
			Cambiato();
			const EValdorsoGradoArte Adesso = ValdorsoArti::Grado(Zaino, Quale);
			ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(),
				FString::Printf(TEXT("%s dei %s"), ValdorsoArti::NomeGrado(Adesso), ValdorsoArti::Nome(Quale)));
			Avvisa(Adesso >= EValdorsoGradoArte::Lavorante
				? FText::Format(LOCTEXT("SalitoMarchio", "Il Libro delle Arti ti scrive {0} dei {1}. Da oggi quello che fai porta il tuo marchio."),
					FText::FromString(ValdorsoArti::NomeGrado(Adesso)), NomeArte)
				: FText::Format(LOCTEXT("Salito", "Il Libro delle Arti ti scrive {0} dei {1}."), FText::FromString(ValdorsoArti::NomeGrado(Adesso)), NomeArte), 4.f);
			// (17/12, v0.2.9 voce 10) a bottega: il maestro si fa una fama, e da Lavorante l'allievo ha imparato ed esce
			UWorld* Mondo = GetWorld();
			FValdorsoBotteghe* Registro = Mondo ? &ValdorsoLoggia::Botteghe(Mondo) : nullptr;
			const FValdorsoABottega* Mio = Registro ? ValdorsoLoggia::MaestroDi(*Registro, Tessera.Nome) : nullptr;
			if (Mio && Mio->Arte == Arte)
			{
				const FString SuoMaestro = Mio->Maestro;
				const int32 Fama = ValdorsoLoggia::AggiungiFama(*Registro, SuoMaestro, ValdorsoArti::FamaPerGrado(Adesso));
				const bool bImparato = ValdorsoArti::HaImparato(Adesso);
				if (bImparato)
				{
					ValdorsoLoggia::Chiudi(*Registro, Tessera.Nome);
				}
				ValdorsoLoggia::SalvaBotteghe(Mondo);
				ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(),
					FString::Printf(TEXT("a bottega da %s: %s dei %s%s (fama del maestro %d)"), *SuoMaestro, ValdorsoArti::NomeGrado(Adesso), ValdorsoArti::Nome(Quale),
						bImparato ? TEXT(", ha imparato") : TEXT(""), Fama));
				if (UValdorsoZainoComponent* Lui = ColonoDiNome(SuoMaestro))
				{
					Lui->Avvisa(bImparato
						? FText::Format(LOCTEXT("AllievoImparato", "{0} e' diventato lavorante dei {1}: ha imparato da te ed esce di bottega. La tua fama di maestro sale a {2}."),
							FText::FromString(Tessera.Nome), NomeArte, FText::AsNumber(Fama))
						: FText::Format(LOCTEXT("AllievoSalito", "{0}, a bottega da te, e' diventato {1} dei {2}. La tua fama di maestro sale a {3}."),
							FText::FromString(Tessera.Nome), FText::FromString(FString(ValdorsoArti::NomeGrado(Adesso)).ToLower()), NomeArte, FText::AsNumber(Fama)), 5.f);
					Lui->ClientLibroSeAperto(Lui->LibroDiAdesso());
				}
			}
		}
	}
	// il Libro aperto si rifa' con le righe nuove
	ClientLibro(LibroDiAdesso());
}

void UValdorsoZainoComponent::ClientLibroSeAperto_Implementation(const FValdorsoLibroVista& Vista)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	if (ValdorsoLibroSchermo::Aperto(Controllore))
	{
		ValdorsoLibroSchermo::Apri(Controllore, Vista);
	}
}

void UValdorsoZainoComponent::ServerBottega_Implementation(uint8 Azione, const FString& Chi)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || Azione > 4 || Chi.Len() > 80 || TroppeRichieste())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	// il server non si fida: il colono deve essere davvero al Libro
	if (!ValdorsoLoggia::Vicino(Corpo, EValdorsoPostoLoggia::Libro))
	{
		Avvisa(LOCTEXT("LontanoLibroBottega", "Sei troppo lontano dal Libro delle Arti."), 2.f);
		return;
	}
	TesseraDiProva();
	const FString Io = Tessera.Nome;
	if (Io.IsEmpty())
	{
		return;
	}
	FValdorsoBotteghe& Registro = ValdorsoLoggia::Botteghe(Mondo);
	const double Adesso = Mondo->GetTimeSeconds();
	switch (Azione)
	{
	case 0:
	{
		// il maestro propone: l'altro dev'essere qui al Libro anche lui, e poi accettare
		EValdorsoArte Arte = EValdorsoArte::Fabbri;
		if (!ValdorsoArti::ArteDaMaestro(Zaino, Arte))
		{
			Avvisa(LOCTEXT("BottegaSoloMaestri", "Prende a bottega solo un Maestro, nella sua Arte."), 3.f);
			break;
		}
		UValdorsoZainoComponent* Altro = ColonoDiNome(Chi);
		const APlayerController* SuoControllore = Altro ? Cast<APlayerController>(Altro->GetOwner()) : nullptr;
		const APawn* SuoCorpo = SuoControllore ? SuoControllore->GetPawn() : nullptr;
		if (!Altro || !SuoCorpo || SuoCorpo == Corpo || !ValdorsoLoggia::Vicino(SuoCorpo, EValdorsoPostoLoggia::Libro))
		{
			Avvisa(LOCTEXT("BottegaQui", "Dev'essere qui al Libro anche lui."), 3.f);
			break;
		}
		const FText Perche = ValdorsoArti::PercheNoBottega(EValdorsoGradoArte::Maestro, ValdorsoArti::Grado(Altro->Contenuto(), Arte), Arte,
			ValdorsoLoggia::AllieviDi(Registro, Io), ValdorsoLoggia::MaestroDi(Registro, Chi) != nullptr, Chi == Io);
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 3.f);
			break;
		}
		ValdorsoLoggia::Proponi(Chi, Io, Arte, Adesso + ValdorsoLoggia::SecondiProposta);
		const FText NomeArte = FText::FromString(ValdorsoArti::Nome(Arte));
		Altro->Avvisa(FText::Format(LOCTEXT("BottegaProposta", "{0}, maestro dei {1}, ti vuole a bottega. Apri il Libro delle Arti per accettare (hai tre minuti)."),
			FText::FromString(Io), NomeArte), 6.f);
		Altro->ClientLibroSeAperto(Altro->LibroDiAdesso());
		Avvisa(FText::Format(LOCTEXT("BottegaProposto", "Hai chiesto a {0} di venire a bottega da te: ora deve accettare dal suo Libro."), FText::FromString(Chi)), 4.f);
		break;
	}
	case 1:
	{
		// l'allievo accetta: si ricontrolla tutto (il maestro dev'essere ancora nella valle)
		FString SuoMaestro;
		EValdorsoArte Arte = EValdorsoArte::Fabbri;
		if (!ValdorsoLoggia::PropostaPer(Io, Adesso, SuoMaestro, Arte))
		{
			Avvisa(LOCTEXT("BottegaScaduta", "La proposta non c'e' piu'."), 3.f);
			break;
		}
		ValdorsoLoggia::TogliProposta(Io);
		UValdorsoZainoComponent* Lui = ColonoDiNome(SuoMaestro);
		if (!Lui)
		{
			Avvisa(FText::Format(LOCTEXT("BottegaMaestroVia", "{0} non e' piu' nella valle: la proposta e' caduta."), FText::FromString(SuoMaestro)), 3.f);
			break;
		}
		const FText Perche = ValdorsoArti::PercheNoBottega(ValdorsoArti::Grado(Lui->Contenuto(), Arte), ValdorsoArti::Grado(Zaino, Arte), Arte,
			ValdorsoLoggia::AllieviDi(Registro, SuoMaestro), ValdorsoLoggia::MaestroDi(Registro, Io) != nullptr, SuoMaestro == Io);
		if (!Perche.IsEmpty() || !ValdorsoLoggia::Prendi(Registro, SuoMaestro, Io, Arte))
		{
			Avvisa(Perche.IsEmpty() ? LOCTEXT("BottegaNo", "Non si puo', per ora.") : Perche, 3.f);
			break;
		}
		ValdorsoLoggia::SalvaBotteghe(Mondo);
		const FText NomeArte = FText::FromString(ValdorsoArti::Nome(Arte));
		ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(),
			FString::Printf(TEXT("va a bottega da %s (Arte dei %s)"), *SuoMaestro, ValdorsoArti::Nome(Arte)));
		Avvisa(FText::Format(LOCTEXT("BottegaEntrato", "Sei a bottega da {0}, maestro dei {1}: nell'Arte crescerai piu' in fretta, il doppio lavorando vicino a lui."),
			FText::FromString(SuoMaestro), NomeArte), 5.f);
		Lui->Avvisa(FText::Format(LOCTEXT("BottegaArrivato", "{0} e' venuto a bottega da te."), FText::FromString(Io)), 4.f);
		Lui->ClientLibroSeAperto(Lui->LibroDiAdesso());
		break;
	}
	case 2:
	{
		// l'allievo dice di no
		FString SuoMaestro;
		EValdorsoArte Arte = EValdorsoArte::Fabbri;
		if (ValdorsoLoggia::PropostaPer(Io, Adesso, SuoMaestro, Arte))
		{
			if (UValdorsoZainoComponent* Lui = ColonoDiNome(SuoMaestro))
			{
				Lui->Avvisa(FText::Format(LOCTEXT("BottegaRifiutata", "{0} non viene a bottega da te."), FText::FromString(Io)), 4.f);
			}
		}
		ValdorsoLoggia::TogliProposta(Io);
		break;
	}
	case 3:
	{
		// l'allievo lascia la bottega
		const FValdorsoABottega* Mio = ValdorsoLoggia::MaestroDi(Registro, Io);
		if (!Mio)
		{
			break;
		}
		const FString SuoMaestro = Mio->Maestro;
		ValdorsoLoggia::Chiudi(Registro, Io);
		ValdorsoLoggia::SalvaBotteghe(Mondo);
		ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(), FString::Printf(TEXT("lascia la bottega di %s"), *SuoMaestro));
		Avvisa(FText::Format(LOCTEXT("BottegaLasciata", "Hai lasciato la bottega di {0}."), FText::FromString(SuoMaestro)), 3.f);
		if (UValdorsoZainoComponent* Lui = ColonoDiNome(SuoMaestro))
		{
			Lui->Avvisa(FText::Format(LOCTEXT("BottegaLasciataMaestro", "{0} ha lasciato la tua bottega."), FText::FromString(Io)), 4.f);
			Lui->ClientLibroSeAperto(Lui->LibroDiAdesso());
		}
		break;
	}
	default:
	{
		// il maestro congeda un suo allievo (anche se non e' nella valle)
		const FValdorsoABottega* Suo = ValdorsoLoggia::MaestroDi(Registro, Chi);
		if (!Suo || Suo->Maestro != Io)
		{
			break;
		}
		ValdorsoLoggia::Chiudi(Registro, Chi);
		ValdorsoLoggia::SalvaBotteghe(Mondo);
		ValdorsoRegistroEventi::Annota(TEXT("Arte"), Corpo, nullptr, Corpo->GetActorLocation(), FString::Printf(TEXT("congeda l'allievo %s"), *Chi));
		Avvisa(FText::Format(LOCTEXT("BottegaCongedato", "{0} non e' piu' a bottega da te."), FText::FromString(Chi)), 3.f);
		if (UValdorsoZainoComponent* Altro = ColonoDiNome(Chi))
		{
			Altro->Avvisa(FText::Format(LOCTEXT("BottegaCongedatoAllievo", "{0} ti ha congedato: non sei piu' a bottega da lui."), FText::FromString(Io)), 4.f);
			Altro->ClientLibroSeAperto(Altro->LibroDiAdesso());
		}
		break;
	}
	}
	// il Libro aperto si rifa' con la bottega nuova
	ClientLibro(LibroDiAdesso());
}

void UValdorsoZainoComponent::ServerRicetta_Implementation(FName Ricetta)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	const FValdorsoRicetta* R = ValdorsoBotteghe::Trova(Ricetta);
	if (!Corpo || !R || TroppeRichieste())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	// il server non si fida: il colono deve essere davvero al banco giusto (o vicino a un fuoco acceso)
	if (!ValdorsoBotteghe::BancoVicino(Corpo, R->Banco))
	{
		Avvisa(LOCTEXT("LontanoBanco", "Sei troppo lontano dal banco."), 2.f);
		return;
	}
	const FText Perche = ValdorsoBotteghe::Manca(Zaino, *R);
	// (14/11, v0.2.3) quello che forgia (o fa) il colono: il grado dalla sua mano (l'abilita' "Bottega") e dalla fortuna,
	// e porta il suo nome; quello che si compra ha il grado e la provenienza della bottega
	uint8 Qualita = R->Qualita;
	FString Provenienza = R->Provenienza ? FString(R->Provenienza) : FString();
	UValdorsoCrescitaComponent* Crescita = UValdorsoCrescitaComponent::Di(Controllore);
	if (R->bForgia && Perche.IsEmpty())
	{
		// (08/12, v0.2.9 voce 4) "la mano" della bottega: si forgia come con qualche punto in piu'
		const float Punti = Crescita ? ValdorsoCrescere::Punti(Crescita->Contenuto(), FName(TEXT("Bottega"))) + ValdorsoCrescere::AffinaBottega(Crescita->Contenuto()) : 0.f;
		Qualita = ValdorsoQualita::Forgiata(Punti, FMath::FRand());
		TesseraDiProva();
		Provenienza = Tessera.Nome.IsEmpty() ? FString(TEXT("Forgiata da un colono")) : FString::Printf(TEXT("Forgiata da %s"), *Tessera.Nome);
		// (09/12, v0.2.9 voci 8 e 9) alle botteghe delle Arti (fucina, armaiolo, falegname) il grado dell'artigiano decide
		// quanto spesso esce una cosa Buona o Rara (la tabella del Design), e dal Lavorante in su c'e' il suo marchio
		EValdorsoArte Arte = EValdorsoArte::Fabbri;
		if (ValdorsoArti::ArteDelBanco(R->Banco, Arte))
		{
			const EValdorsoGradoArte GradoArte = ValdorsoArti::Grado(Zaino, Arte);
			Qualita = ValdorsoArti::QualitaFatta(GradoArte, Punti, FMath::FRand());
			Provenienza = ValdorsoArti::Marchio(Tessera.Nome, Arte, GradoArte);
		}
	}
	if (!Perche.IsEmpty() || !ValdorsoBotteghe::FaiCon(Zaino, *R, Qualita, Provenienza))
	{
		Avvisa(Perche.IsEmpty() ? LOCTEXT("NonRiesce", "Non si può fare.") : Perche, 2.5f);
		return;
	}
	if (R->bForgia && Crescita)
	{
		// forgiare fa salire la mano (piu' l'arma e' difficile, piu' si impara); (17/12, v0.2.9 voce 10) a bottega da un
		// maestro di quell'Arte si impara piu' in fretta, il doppio con lui vicino
		EValdorsoArte ArteBanco = EValdorsoArte::Fabbri;
		const float Quanto = ValdorsoArti::ArteDelBanco(R->Banco, ArteBanco) ? CrescitaABottega(ArteBanco) : 1.f;
		Crescita->Usa(FName(TEXT("Bottega")), Quanto);
	}
	if (R->Mestiere)
	{
		// (08/12, v0.2.9) un lavoro del giorno: fatto per oggi; chi l'ha chiesto se ne ricorda, e il mestiere cresce
		ValdorsoBotteghe::SegnaLavoro(Zaino, *R, ValdorsoBotteghe::GiornoLavori());
		// (08/12, v0.2.9 voce 4) "la borsa" di quel mestiere: qualche ghianda in piu'
		const int32 GhiandeInPiu = Crescita && R->Abilita ? ValdorsoCrescere::AffinaGhiande(Crescita->Contenuto(), FName(R->Abilita), R->Guadagno) : 0;
		if (GhiandeInPiu > 0)
		{
			ValdorsoMonete::Aggiungi(Zaino.Monete, Zaino.Ghiande, 0, GhiandeInPiu);
		}
		if (UValdorsoTaccuinoComponent* Taccuino = R->Chiede ? UValdorsoTaccuinoComponent::Di(Controllore) : nullptr)
		{
			Taccuino->CambiaFiducia(FName(R->Chiede), ValdorsoBotteghe::FiduciaLavoro);
		}
		if (Crescita && R->Abilita)
		{
			Crescita->Usa(FName(R->Abilita), 1.f);
		}
		Cambiato();
		Avvisa(FText::Format(LOCTEXT("LavoroConsegnato", "Consegnato a {0}: {1}. Se ne ricorderà."),
			FText::FromString(R->ChiedeNome ? R->ChiedeNome : TEXT("chi l'ha chiesto")), ValdorsoMonete::Scritto(R->Guadagno)), 3.5f);
		return;
	}
	if (Crescita && FCString::Strcmp(R->Verbo, TEXT("Cuoci")) == 0)
	{
		// (08/12, v0.2.9) cucinare (al fuoco, da Bruno, da Gemma) fa crescere la cucina
		Crescita->Usa(FName(TEXT("Cucina")), 0.4f);
		// (08/12, v0.2.9 voce 4) "la mano" del cuoco: ogni tanto ne viene una porzione in piu' (se c'e' posto)
		if (R->Risultato && FMath::FRand() < ValdorsoCrescere::AffinaInPiu(Crescita->Contenuto(), FName(TEXT("Cucina"))))
		{
			ValdorsoZaino::Aggiungi(Zaino, R->Risultato, 1);
		}
	}
	Cambiato();
	if (R->bForgia && R->Risultato)
	{
		const FValdorsoTipoOggetto* Fatto = ValdorsoOggetti::Trova(R->Risultato);
		Avvisa(FText::Format(LOCTEXT("Forgiato", "{0}: {1}, {2}."), FText::FromString(R->Verbo),
			FText::FromString(Fatto ? Fatto->Nome : R->Risultato), FText::FromString(FString(ValdorsoQualita::Nome(Qualita)).ToLower())), 3.f);
		return;
	}
	if (R->Ripara != 0)
	{
		Avvisa(LOCTEXT("Riparata", "Rimessa a posto: torna come nuova."), 2.5f);
		return;
	}
	Avvisa(FText::Format(LOCTEXT("Fatto", "{0}: {1}"), FText::FromString(R->Verbo), R->Guadagno > 0 && !R->Risultato
		? ValdorsoBotteghe::TestoServe(*R) : ValdorsoBotteghe::TestoDa(*R)), 2.f);
}

void UValdorsoZainoComponent::ClientTessera_Implementation(const FValdorsoTesseraVista& Vista, APawn* Colono, bool bPropria)
{
	ValdorsoTesseraSchermo::Apri(Cast<APlayerController>(GetOwner()), Vista, Colono, bPropria);
}

void UValdorsoZainoComponent::ArmiInMano()
{
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	if (!Controllore || !Controllore->HasAuthority())
	{
		return;
	}
	if (UValdorsoArmiComponent* Armi = UValdorsoArmiComponent::Di(Controllore->GetPawn()))
	{
		Armi->Imposta(Zaino.Destra, Zaino.Sinistra);
		// (09/12, v0.2.9 voce 5) e l'armatura addosso
		Armi->ImpostaArmatura(Zaino.Indossati);
	}
}

void UValdorsoZainoComponent::Cambiato()
{
	// (09/11) quello che non c'e' piu' nello zaino non resta in mano (gettato, dato, consumato)
	ValdorsoZaino::SistemaMani(Zaino);
	ArmiInMano();
	++NumeroCambiamenti;
	if (!bDaSalvare)
	{
		bDaSalvare = true;
		const UWorld* Mondo = GetWorld();
		SalvaDopo = (Mondo ? Mondo->GetTimeSeconds() : 0.0) + ZainoSecondiSalvataggio;
	}
}

bool UValdorsoZainoComponent::TroppeRichieste()
{
	const UWorld* Mondo = GetWorld();
	const double Adesso = Mondo ? Mondo->GetTimeSeconds() : 0.0;
	if (Adesso - InizioRichieste >= 1.0)
	{
		InizioRichieste = Adesso;
		RichiesteFatte = 0;
	}
	return ++RichiesteFatte > ZainoRichiesteAlSecondo;
}

bool UValdorsoZainoComponent::Cambia(TFunctionRef<bool(FValdorsoZaino&)> Cosa)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || !Cosa(Zaino))
	{
		return false;
	}
	ValdorsoZaino::Sistema(Zaino);
	Cambiato();
	return true;
}

void UValdorsoZainoComponent::Avvisa(const FText& Testo, float Secondi)
{
	if (AValdorsoPlayerController* Controllore = Cast<AValdorsoPlayerController>(GetOwner()))
	{
		Controllore->ClientAvviso(Testo, Secondi, 0.f);
	}
}

void UValdorsoZainoComponent::ServerUsa_Implementation(int32 Posto)
{
	if (!TroppeRichieste())
	{
		Usa(Posto);
	}
}

void UValdorsoZainoComponent::ServerUsaAzione_Implementation(int32 Tasto)
{
	if (TroppeRichieste() || !Zaino.Azioni.IsValidIndex(Tasto) || Zaino.Azioni[Tasto].IsNone())
	{
		return;
	}
	const FName Id = Zaino.Azioni[Tasto];
	// (11/11, v0.1.5) una tecnica (ValdorsoScherma.h): la fa il colono, se puo'
	if (ValdorsoScherma::DaBarra(Id))
	{
		const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
		if (UValdorsoSchermaComponent* Scherma = UValdorsoSchermaComponent::Di(Controllore ? Controllore->GetPawn() : nullptr))
		{
			Scherma->UsaTecnica(Id);
		}
		return;
	}
	const int32 Posto = ValdorsoZaino::PostoDi(Zaino, Id);
	if (Posto == INDEX_NONE)
	{
		const UWorld* Mondo = GetWorld();
		const double Adesso = Mondo ? Mondo->GetTimeSeconds() : 0.0;
		if (Adesso < ProssimoUso)
		{
			return;
		}
		ProssimoUso = Adesso + ZainoSecondiUso;
		const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Id);
		Avvisa(FText::Format(LOCTEXT("Finito", "Non hai più: {0}"), FText::FromString(Tipo ? Tipo->Nome : TEXT("?"))));
		return;
	}
	Usa(Posto);
}

void UValdorsoZainoComponent::ServerSposta_Implementation(int32 Da, int32 A)
{
	if (!TroppeRichieste() && ValdorsoZaino::Sposta(Zaino, Da, A))
	{
		Cambiato();
	}
}

void UValdorsoZainoComponent::ServerGetta_Implementation(int32 Posto)
{
	if (TroppeRichieste() || !Zaino.Posti.IsValidIndex(Posto) || Zaino.Posti[Posto].Vuoto())
	{
		return;
	}
	const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Zaino.Posti[Posto].Id);
	if (!ValdorsoZaino::SiPuoGettare(Zaino, Posto))
	{
		Avvisa(FText::Format(LOCTEXT("NonSiGetta", "{0}: questo non lo getti."), FText::FromString(Tipo ? Tipo->Nome : TEXT("?"))), 3.f);
		return;
	}
	// per ora gettare vuol dire lasciarlo lì: non resta per terra (gli oggetti nel mondo arriveranno più avanti)
	Zaino.Posti[Posto] = FValdorsoPostoZaino();
	Cambiato();
	if (Tipo)
	{
		Avvisa(FText::Format(LOCTEXT("Gettato", "Lasci: {0}"), FText::FromString(Tipo->Nome)));
	}
}

void UValdorsoZainoComponent::ServerAssegna_Implementation(int32 Tasto, int32 Posto)
{
	if (TroppeRichieste())
	{
		return;
	}
	FName Id = NAME_None;
	if (Posto != INDEX_NONE)
	{
		if (!Zaino.Posti.IsValidIndex(Posto) || Zaino.Posti[Posto].Vuoto())
		{
			return;
		}
		Id = Zaino.Posti[Posto].Id;
		if (!ValdorsoZaino::DaBarra(Id))
		{
			const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Id);
			Avvisa(FText::Format(LOCTEXT("NonDaBarra", "{0} non si usa: nella barra non serve."), FText::FromString(Tipo ? Tipo->Nome : TEXT("?"))), 3.f);
			return;
		}
	}
	if (ValdorsoZaino::Assegna(Zaino, Tasto, Id))
	{
		Cambiato();
	}
}

void UValdorsoZainoComponent::Usa(int32 Posto)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	UWorld* Mondo = GetWorld();
	if (!Corpo || !Mondo || !Zaino.Posti.IsValidIndex(Posto) || Zaino.Posti[Posto].Vuoto())
	{
		return;
	}
	const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
	if (Pericoli && Pericoli->Caduto())
	{
		return;
	}
	const double Adesso = Mondo->GetTimeSeconds();
	if (Adesso < ProssimoUso)
	{
		return;
	}
	FValdorsoPostoZaino& Dove = Zaino.Posti[Posto];
	const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(Dove.Id);
	if (!Tipo)
	{
		return;
	}
	const FText Nome = FText::FromString(Tipo->Nome);
	// (14/11, v0.2.3) il cibo (e l'acqua) di un grado migliore ristora di piu'
	const float Ristoro = ValdorsoQualita::Ristoro(Dove.Qualita);
	// anche gli avvisi aspettano il secondo: un PC che preme di continuo non riempie lo schermo
	ProssimoUso = Adesso + ZainoSecondiUso;
	UAbilitySystemComponent* Abilita = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Corpo);
	// quanto ridarebbe davvero (salute, stamina, equilibrio già pieni: niente)
	auto Manca = [Abilita](const FGameplayAttribute& Attributo, const FGameplayAttribute& Massimo, float Quanto)
	{
		if (!Abilita || Quanto <= 0.f || !Abilita->HasAttributeSetForAttribute(Attributo))
		{
			return 0.f;
		}
		return FMath::Min(Quanto, FMath::Max(0.f, Abilita->GetNumericAttribute(Massimo) - Abilita->GetNumericAttributeBase(Attributo)));
	};
	const float Guadagno = Manca(UValdorsoAttributeSet::GetSaluteAttribute(), UValdorsoAttributeSet::GetSaluteMaxAttribute(), Tipo->Salute * Ristoro)
		+ Manca(UValdorsoAttributeSet::GetStaminaAttribute(), UValdorsoAttributeSet::GetStaminaMaxAttribute(), Tipo->Stamina * Ristoro)
		+ Manca(UValdorsoAttributeSet::GetEquilibrioAttribute(), UValdorsoAttributeSet::GetEquilibrioMaxAttribute(), Tipo->Equilibrio * Ristoro);
	const bool bSiConsuma = Tipo->Uso == EValdorsoUso::Mangia || Tipo->Uso == EValdorsoUso::Bevi || Tipo->Uso == EValdorsoUso::Cura;
	if (bSiConsuma && Guadagno < 0.5f && !(Tipo->Uso == EValdorsoUso::Bevi && Dove.Cariche <= 0))
	{
		Avvisa(Tipo->Uso == EValdorsoUso::Cura ? LOCTEXT("NonFerito", "Non hai ferite da medicare.")
			: LOCTEXT("NonServe", "Adesso non ne hai bisogno: tienilo per dopo."), 2.f);
		return;
	}
	// (10/11) il foglio di un incarico: si legge quello che c'e' scritto (lo sa la Gilda del colono)
	if (Dove.Id == ValdorsoGilda::IdFoglio)
	{
		const UValdorsoGildaComponent* Gilda = UValdorsoGildaComponent::Di(Controllore);
		Avvisa(Gilda ? Gilda->LetturaFoglio(Dove.Numero) : FText::FromString(Tipo->Lettura), 8.f);
		return;
	}
	switch (Tipo->Uso)
	{
	case EValdorsoUso::Niente:
		Avvisa(FText::Format(LOCTEXT("NonSiUsa", "{0}: per adesso non serve a niente. Tienilo da conto."), Nome), 3.f);
		return;
	case EValdorsoUso::Leggi:
		Avvisa(FText::FromString(Tipo->Lettura), 7.f);
		return;
	case EValdorsoUso::Documento:
	{
		// (09/11) la tessera: si apre come un foglio vero sul PC di chi gioca (con la sua faccia)
		TesseraDiProva();
		ClientTessera(TesseraDiAdesso(), Corpo, true);
		return;
	}
	case EValdorsoUso::Accendi:
	{
		// (08/11) il falò: servono i rami secchi; dove e se si può lo decide AValdorsoFalo::Accendi
		const FValdorsoTipoOggetto* Rami = ValdorsoOggetti::Trova(TEXT("Rami_Secchi"));
		if (ValdorsoZaino::Conta(Zaino, TEXT("Rami_Secchi")) < ValdorsoOggetti::RamiPerFalo)
		{
			Avvisa(FText::Format(LOCTEXT("SenzaRami", "Per un falò servono {0} fasci di {1}: nei boschi se ne trovano."),
				FText::AsNumber(ValdorsoOggetti::RamiPerFalo), FText::FromString(Rami ? FString(Rami->Nome).ToLower() : FString(TEXT("rami secchi")))), 3.5f);
			return;
		}
		const FText Perche = AValdorsoFalo::Accendi(Corpo);
		if (!Perche.IsEmpty())
		{
			Avvisa(Perche, 3.5f);
			return;
		}
		ValdorsoZaino::TogliOggetto(Zaino, TEXT("Rami_Secchi"), ValdorsoOggetti::RamiPerFalo);
		Cambiato();
		Avvisa(LOCTEXT("Acceso", "Accendi il falò. Al fuoco ti asciughi e ti scaldi."), 3.f);
		return;
	}
	case EValdorsoUso::Impugna:
	{
		// (09/11) le armi: in mano o via; il modello lo mette il tick (ArmiInMano), qui solo lo zaino
		const bool bInMano = ValdorsoZaino::Impugna(Zaino, Dove.Id);
		Cambiato();
		const bool bSinistra = Tipo->Posto == EValdorsoPosto::ManoSinistra;
		Avvisa(bInMano ? FText::Format(bSinistra ? LOCTEXT("Imbracci", "Imbracci: {0}") : LOCTEXT("Impugni", "Impugni: {0}"), Nome)
			: FText::Format(LOCTEXT("RimettiVia", "Rimetti via: {0}"), Nome), 2.f);
		return;
	}
	case EValdorsoUso::Indossa:
	{
		// (08/12, v0.2.9 voce 5) un pezzo d'armatura: addosso o via (protegge e pesa finche' e' addosso)
		const bool bAddosso = ValdorsoZaino::Indossa(Zaino, Dove.Id);
		Cambiato();
		Avvisa(bAddosso ? FText::Format(LOCTEXT("Indossi", "Indossi: {0}. L'armatura ora ferma il {1}% dei colpi."), Nome,
				FText::AsNumber(FMath::RoundToInt32(ValdorsoZaino::Protezione(Zaino) * 100.f)))
			: FText::Format(LOCTEXT("TiTogli", "Ti togli: {0}"), Nome), 3.f);
		return;
	}
	case EValdorsoUso::Bevi:
		if (Dove.Cariche <= 0)
		{
			Avvisa(FText::Format(LOCTEXT("Vuota", "{0} è vuota: riempila entrando nel lago o nel fiume."), Nome), 3.f);
			return;
		}
		--Dove.Cariche;
		// (11/11, v0.2) il secchio finito torna vuoto
		if (Dove.Cariche <= 0 && FCString::Strlen(Tipo->Vuoto) > 0 && ValdorsoOggetti::Trova(FName(Tipo->Vuoto)))
		{
			const FName Prima = Dove.Id;
			Dove.Id = FName(Tipo->Vuoto);
			Dove.Cariche = 0;
			// (anche nella barra delle azioni)
			for (FName& Azione : Zaino.Azioni)
			{
				Azione = Azione == Prima ? Dove.Id : Azione;
			}
		}
		break;
	case EValdorsoUso::Raccogli:
	{
		// (11/11, v0.2 "L'acqua della valle") il secchio: dentro l'acqua almeno fino alle ginocchia; quale acqua, lo dice
		// il nome dello specchio o del corso (ValdorsoAcqua::Qualita)
		const ACharacter* Colono = Cast<ACharacter>(Corpo);
		const UValdorsoMovementComponent* Movimento = Colono ? Cast<UValdorsoMovementComponent>(Colono->GetCharacterMovement()) : nullptr;
		const bool bDentro = Movimento && (Movimento->IsSwimming() || Movimento->ImmersioneNellaValle() >= ZainoAcquaPerBorraccia);
		// (11/11) fuori dall'acqua, sotto la pioggia vera e senza un tetto sopra: l'acqua piovana (pura, ma poca)
		if (!bDentro && Corpo && GetWorld())
		{
			const AValdorsoTempo* Tempo = AValdorsoTempo::Di(GetWorld());
			const FVector Testa = Corpo->GetActorLocation() + FVector(0.f, 0.f, 80.f);
			FHitResult Tetto;
			const FCollisionQueryParams Parametri(SCENE_QUERY_STAT(ValdorsoSecchioPioggia), false, Corpo);
			if (Tempo && Tempo->AriaAdesso().Pioggia >= 0.35f
				&& !GetWorld()->LineTraceSingleByChannel(Tetto, Testa, Testa + FVector(0.f, 0.f, 3000.f), ECC_Visibility, Parametri))
			{
				for (FName& Azione : Zaino.Azioni)
				{
					Azione = Azione == Dove.Id ? FName(TEXT("Secchio_Acqua_Pura")) : Azione;
				}
				Dove.Id = TEXT("Secchio_Acqua_Pura");
				Dove.Cariche = 3;
				Cambiato();
				Avvisa(LOCTEXT("SecchioPioggia", "Lasci il secchio sotto la pioggia: un fondo d'acqua piovana, pura (3 sorsi)."), 3.f);
				return;
			}
		}
		if (!bDentro)
		{
			Avvisa(LOCTEXT("SecchioFuori", "Per riempire il secchio entra nell'acqua, almeno fino alle ginocchia (la pozza della cascata, il lago, il fiume), tiralo su dal pozzo del villaggio, o lascialo sotto la pioggia."), 3.5f);
			return;
		}
		const AValdorsoAcque* Acque = AValdorsoAcque::Di(GetWorld());
		const FString Dove2D = Acque ? Acque->NomeQui(FVector2D(Corpo->GetActorLocation())) : FString();
		static const TCHAR* Pieni[] = { TEXT("Secchio_Acqua_Torbida"), TEXT("Secchio_Acqua_Chiara"), TEXT("Secchio_Acqua_Pura") };
		const FName Pieno(Pieni[FMath::Clamp(ValdorsoAcqua::Qualita(Dove2D), 0, 2)]);
		const FValdorsoTipoOggetto* TipoPieno = ValdorsoOggetti::Trova(Pieno);
		if (!TipoPieno)
		{
			return;
		}
		for (FName& Azione : Zaino.Azioni)
		{
			Azione = Azione == Dove.Id ? Pieno : Azione;
		}
		Dove.Id = Pieno;
		Dove.Cariche = TipoPieno->Cariche;
		Cambiato();
		Avvisa(FText::Format(LOCTEXT("SecchioPieno", "Riempi il secchio: {0}."), FText::FromString(FString(TipoPieno->Nome).ToLower())), 3.f);
		return;
	}
	case EValdorsoUso::Mangia:
	case EValdorsoUso::Cura:
		ValdorsoZaino::Togli(Zaino, Posto, 1);
		break;
	}

	// le statistiche: come Valdorso.Ferisci (UValdorsoPericoliComponent::Ferisci), dentro i massimi
	if (Abilita)
	{
		auto AggiungiA = [Abilita](const FGameplayAttribute& Attributo, const FGameplayAttribute& Massimo, float Quanto)
		{
			if (Quanto != 0.f && Abilita->HasAttributeSetForAttribute(Attributo))
			{
				const float Prima = Abilita->GetNumericAttributeBase(Attributo);
				const float Tetto = Abilita->GetNumericAttribute(Massimo);
				Abilita->SetNumericAttributeBase(Attributo, FMath::Clamp(Prima + Quanto, 0.f, Tetto));
			}
		};
		// (il cibo cattivo resta cattivo: il grado moltiplica solo quello che fa bene)
		AggiungiA(UValdorsoAttributeSet::GetSaluteAttribute(), UValdorsoAttributeSet::GetSaluteMaxAttribute(), Tipo->Salute > 0.f ? Tipo->Salute * Ristoro : Tipo->Salute);
		AggiungiA(UValdorsoAttributeSet::GetStaminaAttribute(), UValdorsoAttributeSet::GetStaminaMaxAttribute(), Tipo->Stamina > 0.f ? Tipo->Stamina * Ristoro : Tipo->Stamina);
		AggiungiA(UValdorsoAttributeSet::GetEquilibrioAttribute(), UValdorsoAttributeSet::GetEquilibrioMaxAttribute(), Tipo->Equilibrio > 0.f ? Tipo->Equilibrio * Ristoro : Tipo->Equilibrio);
	}
	Cambiato();
	switch (Tipo->Uso)
	{
	case EValdorsoUso::Mangia: Avvisa(FText::Format(LOCTEXT("Mangi", "Mangi: {0}"), Nome), 2.f); break;
	case EValdorsoUso::Bevi: Avvisa(FText::Format(LOCTEXT("Bevi", "Bevi un sorso ({0} rimasti)."), FText::AsNumber(Zaino.Posti[Posto].Cariche)), 2.f); break;
	case EValdorsoUso::Cura: Avvisa(FText::Format(LOCTEXT("Curi", "Ti medichi: {0}"), Nome), 2.f); break;
	default: break;
	}
}

void UValdorsoZainoComponent::ControllaAcqua()
{
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const ACharacter* Corpo = Controllore ? Cast<ACharacter>(Controllore->GetPawn()) : nullptr;
	const UValdorsoMovementComponent* Movimento = Corpo ? Cast<UValdorsoMovementComponent>(Corpo->GetCharacterMovement()) : nullptr;
	if (!Movimento)
	{
		return;
	}
	if ((Movimento->IsSwimming() || Movimento->ImmersioneNellaValle() >= ZainoAcquaPerBorraccia) && ValdorsoZaino::RiempiBorracce(Zaino))
	{
		Cambiato();
		Avvisa(LOCTEXT("Riempita", "Riempi la borraccia."), 2.5f);
	}
}

void UValdorsoZainoComponent::ApplicaPeso()
{
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const ACharacter* Corpo = Controllore ? Cast<ACharacter>(Controllore->GetPawn()) : nullptr;
	UValdorsoMovementComponent* Movimento = Corpo ? Cast<UValdorsoMovementComponent>(Corpo->GetCharacterMovement()) : nullptr;
	if (!Movimento)
	{
		return;
	}
	const float Kg = Peso();
	Movimento->FattoreCarico = ValdorsoOggetti::FattoreVelocita(Kg);
	Movimento->bCaricoPermetteCorsa = ValdorsoOggetti::PuoCorrere(Kg);
}

void UValdorsoZainoComponent::OnRep_Zaino()
{
	++NumeroCambiamenti;
	ApplicaPeso();
}

// ------------------------------------------------------------------------------------------------- lo schermo

namespace ValdorsoZainoSchermo
{
	bool Aperto(const APlayerController* Controllore)
	{
		const UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		return Zaino && Zaino->Schermata.IsValid();
	}

	bool Apri(APlayerController* Controllore)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		UWorld* Mondo = Controllore ? Controllore->GetWorld() : nullptr;
		UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr;
		if (!Zaino || !Viewport || !Controllore->IsLocalController() || !Controllore->GetPawn() || Zaino->Schermata.IsValid()
			|| ValdorsoFoto::Aperta(Controllore) || ValdorsoTaccuino::Aperto(Controllore)
			|| ValdorsoBauleSchermo::Aperto(Controllore))
		{
			return false;
		}
		TWeakObjectPtr<APlayerController> Debole(Controllore);
		SAssignNew(Zaino->Schermata, SValdorsoZaino)
			.Controllore(Controllore)
			.Zaino(Zaino)
			.OnChiudi(FSimpleDelegate::CreateLambda([Debole]()
			{
				if (APlayerController* Chi = Debole.Get())
				{
					Chiudi(Chi);
				}
			}));
		// come il taccuino (57): sopra le scritte del gioco, sotto la pausa
		Viewport->AddViewportWidgetContent(Zaino->Schermata.ToSharedRef(), 57);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Zaino->Schermata);
		Controllore->SetInputMode(Modo);
		Controllore->bShowMouseCursor = true;
		return true;
	}

	void Chiudi(APlayerController* Controllore)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		if (!Zaino || !Zaino->Schermata.IsValid())
		{
			return;
		}
		const TSharedRef<SValdorsoZaino> Schermo = Zaino->Schermata.ToSharedRef();
		Zaino->Schermata.Reset();
		UWorld* Mondo = Controllore->GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Schermo);
		}
		// lo zaino si apre solo quando non c'è nient'altro: chiudendolo si torna al gioco
		Controllore->SetInputMode(FInputModeGameOnly());
		Controllore->bShowMouseCursor = false;
	}

	void Alterna(APlayerController* Controllore)
	{
		if (Aperto(Controllore))
		{
			Chiudi(Controllore);
		}
		else
		{
			Apri(Controllore);
		}
	}
}

#undef LOCTEXT_NAMESPACE
