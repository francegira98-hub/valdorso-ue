// Valdorso - Le cartoline della valle (v0.2.8 voce 4, 01/12/2026). Scritto da Claude.
// Idea approvata da Fra il 15/11: "un comando che scatta foto dai punti fissi della valle, di giorno e di notte, e le
// mette in Saved/Claude: Claude le guarda da solo e confronta prima e dopo ogni cambio, senza chiedere screenshot".
// Come il fotografo delle armi (ValdorsoFotografo.cpp), ma per i posti. E' uno strumento nostro, non per i giocatori.
//
// Valdorso.Cartoline [giorno|notte] [pezzo del nome di un luogo ...]
//   (in Play, giocando da soli: solo dove il server e lo schermo sono lo stesso gioco)
//   Per ogni luogo di ValdorsoLuoghi (i 15 del taccuino: piazza, tempio, mulino, ponte, rovine, lago, passo...), o solo
//   per quelli scritti: porta li' il colono in volo (la valle si carica intorno a chi gioca), aspetta 3 secondi che il
//   posto si carichi, e scatta due foto dall'alto, da sud-ovest e da nord-est. Prima tutti i luoghi di giorno (ore 13),
//   poi tutti di notte (ore 23); con "giorno" o "notte" solo quella passata.
//   Foto: Saved/Claude/Cartoline/<NN>_<luogo>_<giorno|notte>_<so|ne>.png (960 x 540); i numeri in cartoline.txt.
//   Alla fine il colono torna dov'era e l'ora torna quella di prima. Circa 4 secondi per luogo e per passata.
// Il custode del Battito (ValdorsoCustode.h) guarda chi si sposta di colpo: ogni spostamento si annota come "Staff"
// (cosi' i passi per sei secondi non contano, e nel diario della serata non entra).
// Unity build: le cose del namespace anonimo cominciano con Cartoline.

#include "ValdorsoCielo.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoTaccuinoDati.h"
#include "Valdorso.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "ImageUtils.h"
#include "TextureResource.h"

namespace
{
	constexpr float CartolineOraGiorno = 13.f;
	constexpr float CartolineOraNotte = 23.f;
	constexpr int32 CartolineLarga = 960;
	constexpr int32 CartolineAlta = 540;
	/** Quanto sopra il punto del luogo resta sospeso il colono (cm), e quanto si aspetta che il posto si carichi (s). */
	constexpr float CartolineQuotaColono = 1200.f;
	constexpr float CartolineAttesaCarico = 3.f;

	/** Il lavoro in corso (uno alla volta). */
	struct FCartolineLavoro
	{
		TWeakObjectPtr<APlayerController> Chi;
		TWeakObjectPtr<ASceneCapture2D> Macchina;
		TWeakObjectPtr<UTextureRenderTarget2D> Pellicola;
		/** Gli indici in ValdorsoLuoghi::Tutti() da fotografare, e le ore delle passate. */
		TArray<int32> Luoghi;
		TArray<float> Ore;
		int32 Passata = 0;
		int32 Prossimo = 0;
		int32 Foto = 0;
		FVector PostoPrima = FVector::ZeroVector;
		FRotator VersoPrima = FRotator::ZeroRotator;
		float OraPrima = -1.f;
		TArray<FString> Righe;
		FTimerHandle Timer;
	};

	TSharedPtr<FCartolineLavoro>& CartolineLavoro()
	{
		static TSharedPtr<FCartolineLavoro> Lavoro;
		return Lavoro;
	}

	FString CartolineCartella()
	{
		return FPaths::ProjectSavedDir() / TEXT("Claude") / TEXT("Cartoline");
	}

	AValdorsoCielo* CartolineCielo(UWorld* Mondo)
	{
		if (Mondo)
		{
			for (TActorIterator<AValdorsoCielo> It(Mondo); It; ++It)
			{
				return *It;
			}
		}
		return nullptr;
	}

	/** "Collina dell'Orso" -> "Collina_dell_Orso" (per il nome del file). */
	FString CartolineNomeFile(const FString& Nome)
	{
		FString Fuori;
		for (const TCHAR Lettera : Nome)
		{
			Fuori.AppendChar(FChar::IsAlnum(Lettera) && Lettera < 128 ? Lettera : TEXT('_'));
		}
		return Fuori;
	}

	/** Sposta il colono di colpo, sospeso in aria, e lo dice al registro (per il custode: vedi in cima). */
	void CartolineSposta(ACharacter* Colono, const FVector& Dove, const FString& Perche)
	{
		if (UCharacterMovementComponent* Passi = Colono->GetCharacterMovement())
		{
			Passi->StopMovementImmediately();
			Passi->SetMovementMode(MOVE_Flying);
		}
		ValdorsoRegistroEventi::Annota(TEXT("Staff"), Colono, nullptr, Dove, Perche);
		Colono->SetActorLocation(Dove, false, nullptr, ETeleportType::TeleportPhysics);
	}

	/** Due foto del luogo dall'alto: da sud-ovest e da nord-est (nel mondo X va a est e Y a sud). */
	void CartolineScatta(FCartolineLavoro& L, const FValdorsoLuogo& Luogo, int32 Numero, bool bNotte)
	{
		ASceneCapture2D* Macchina = L.Macchina.Get();
		if (!Macchina || !L.Pellicola.IsValid())
		{
			return;
		}
		const FVector Centro = Luogo.Posizione + FVector(0.f, 0.f, 150.f);
		const float Lontano = FMath::Clamp(Luogo.Raggio * 0.6f, 2500.f, 7000.f);
		struct FLato { const TCHAR* Nome; FVector Verso; };
		const FLato Lati[] = {
			{ TEXT("so"), FVector(-1.f, 1.f, 0.f).GetSafeNormal() },
			{ TEXT("ne"), FVector(1.f, -1.f, 0.f).GetSafeNormal() },
		};
		for (const FLato& Lato : Lati)
		{
			const FVector Dove = Centro + Lato.Verso * Lontano + FVector(0.f, 0.f, Lontano * 0.45f + 500.f);
			Macchina->SetActorLocationAndRotation(Dove, (Centro - Dove).Rotation());
			USceneCaptureComponent2D* Cattura = Macchina->GetCaptureComponent2D();
			// tre volte: le prime "scaldano" la luce, l'esposizione e l'antialiasing, l'ultima e' la foto
			Cattura->CaptureScene();
			Cattura->CaptureScene();
			Cattura->CaptureScene();
			FTextureRenderTargetResource* Risorsa = L.Pellicola->GameThread_GetRenderTargetResource();
			TArray<FColor> Punti;
			const FString File = FString::Printf(TEXT("%02d_%s_%s_%s.png"), Numero, *CartolineNomeFile(Luogo.Nome),
				bNotte ? TEXT("notte") : TEXT("giorno"), Lato.Nome);
			if (!Risorsa || !Risorsa->ReadPixels(Punti) || Punti.Num() == 0)
			{
				L.Righe.Add(FString::Printf(TEXT("  %s: FOTO NON RIUSCITA"), *File));
				continue;
			}
			// l'alfa piena (la cattura la lascia a zero: sembrerebbe vuota)
			for (FColor& Punto : Punti)
			{
				Punto.A = 255;
			}
			TArray64<uint8> Png;
			FImageUtils::PNGCompressImageArray(L.Pellicola->SizeX, L.Pellicola->SizeY, TArrayView64<const FColor>(Punti.GetData(), Punti.Num()), Png);
			if (FFileHelper::SaveArrayToFile(Png, *(CartolineCartella() / File)))
			{
				++L.Foto;
				L.Righe.Add(FString::Printf(TEXT("  %s: macchina in %s, a %.0f m dal centro"), *File, *Dove.ToCompactString(), Lontano / 100.f));
			}
			else
			{
				L.Righe.Add(FString::Printf(TEXT("  %s: FILE NON SCRITTO"), *File));
			}
		}
	}

	void CartolineFine(bool bTutto)
	{
		TSharedPtr<FCartolineLavoro> L = CartolineLavoro();
		CartolineLavoro().Reset();
		if (!L.IsValid())
		{
			return;
		}
		APlayerController* Chi = L->Chi.Get();
		ACharacter* Colono = Chi ? Cast<ACharacter>(Chi->GetPawn()) : nullptr;
		if (Colono)
		{
			CartolineSposta(Colono, L->PostoPrima, TEXT("cartoline: torna dov'era"));
			Colono->SetActorRotation(L->VersoPrima);
			if (UCharacterMovementComponent* Passi = Colono->GetCharacterMovement())
			{
				Passi->SetMovementMode(MOVE_Walking);
			}
			if (AValdorsoCielo* Cielo = CartolineCielo(Colono->GetWorld()))
			{
				if (L->OraPrima >= 0.f)
				{
					Cielo->ImpostaOra(L->OraPrima);
				}
			}
		}
		if (ASceneCapture2D* Macchina = L->Macchina.Get())
		{
			Macchina->Destroy();
		}
		L->Righe.Add(FString::Printf(TEXT("%s: %d foto. Il colono e l'ora sono tornati com'erano."),
			bTutto ? TEXT("FINITO") : TEXT("INTERROTTO (il colono non c'e' piu')"), L->Foto));
		const FString File = CartolineCartella() / TEXT("cartoline.txt");
		FFileHelper::SaveStringToFile(FString::Join(L->Righe, TEXT("\n")) + TEXT("\n"), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
		UE_LOG(LogValdorso, Display, TEXT("[Valdorso] Cartoline: fatto, %d foto in %s"), L->Foto, *CartolineCartella());
	}

	/** Un passo del lavoro: 0 mette l'ora della passata, 1 porta il colono sul luogo, 2 scatta e passa al prossimo. */
	void CartolinePasso(int32 Fase)
	{
		TSharedPtr<FCartolineLavoro> L = CartolineLavoro();
		APlayerController* Chi = L.IsValid() ? L->Chi.Get() : nullptr;
		ACharacter* Colono = Chi ? Cast<ACharacter>(Chi->GetPawn()) : nullptr;
		UWorld* Mondo = Colono ? Colono->GetWorld() : nullptr;
		if (!L.IsValid() || !Colono || !Mondo)
		{
			CartolineFine(false);
			return;
		}
		if (!L->Ore.IsValidIndex(L->Passata))
		{
			CartolineFine(true);
			return;
		}
		const TArray<FValdorsoLuogo>& Tutti = ValdorsoLuoghi::Tutti();
		const bool bNotte = L->Ore[L->Passata] >= 20.f || L->Ore[L->Passata] < 5.f;
		float Attesa = 0.5f;
		int32 Dopo = Fase + 1;
		if (Fase == 0)
		{
			if (AValdorsoCielo* Cielo = CartolineCielo(Mondo))
			{
				Cielo->ImpostaOra(L->Ore[L->Passata]);
			}
			L->Righe.Add(FString::Printf(TEXT("--- %s (ore %.0f)"), bNotte ? TEXT("di notte") : TEXT("di giorno"), L->Ore[L->Passata]));
			Attesa = 1.5f;
		}
		else if (Fase == 1)
		{
			if (!L->Luoghi.IsValidIndex(L->Prossimo) || !Tutti.IsValidIndex(L->Luoghi[L->Prossimo]))
			{
				// la passata e' finita: si ricomincia dal primo luogo con l'ora dopo
				++L->Passata;
				L->Prossimo = 0;
				Dopo = 0;
				Attesa = 0.1f;
			}
			else
			{
				const FValdorsoLuogo& Luogo = Tutti[L->Luoghi[L->Prossimo]];
				CartolineSposta(Colono, Luogo.Posizione + FVector(0.f, 0.f, CartolineQuotaColono), FString::Printf(TEXT("cartoline: %s"), *Luogo.Nome));
				L->Righe.Add(FString::Printf(TEXT("%s (%s, raggio %.0f m):"), *Luogo.Nome, *Luogo.Posizione.ToCompactString(), Luogo.Raggio / 100.f));
				Attesa = CartolineAttesaCarico;
			}
		}
		else
		{
			const int32 Indice = L->Luoghi[L->Prossimo];
			CartolineScatta(*L, Tutti[Indice], Indice + 1, bNotte);
			++L->Prossimo;
			Dopo = 1;
			Attesa = 0.2f;
		}
		Mondo->GetTimerManager().SetTimer(L->Timer, FTimerDelegate::CreateLambda([Dopo]() { CartolinePasso(Dopo); }), Attesa, false);
	}

	void CartolineComando(const TArray<FString>& Argomenti, UWorld* Mondo, FOutputDevice& Uscita)
	{
		// un lavoro rimasto a meta' (il Play fermato mentre fotografava): si chiude
		if (CartolineLavoro().IsValid() && (!CartolineLavoro()->Chi.IsValid() || !CartolineLavoro()->Macchina.IsValid()))
		{
			CartolineLavoro().Reset();
		}
		if (CartolineLavoro().IsValid())
		{
			Uscita.Log(TEXT("Le cartoline sono gia' in corso."));
			return;
		}
		APlayerController* Chi = nullptr;
		if (Mondo)
		{
			for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
			{
				if (It->Get() && It->Get()->IsLocalController() && It->Get()->HasAuthority())
				{
					Chi = It->Get();
					break;
				}
			}
		}
		ACharacter* Colono = Chi ? Cast<ACharacter>(Chi->GetPawn()) : nullptr;
		if (!Colono)
		{
			Uscita.Log(TEXT("Valdorso.Cartoline: in Play, giocando da soli, con il colono nella valle."));
			return;
		}
		TSharedPtr<FCartolineLavoro> L = MakeShared<FCartolineLavoro>();
		L->Chi = Chi;
		L->PostoPrima = Colono->GetActorLocation();
		L->VersoPrima = Colono->GetActorRotation();
		if (const AValdorsoCielo* Cielo = CartolineCielo(Mondo))
		{
			L->OraPrima = Cielo->Ora();
		}
		// gli argomenti: "giorno" o "notte" scelgono la passata, il resto sono pezzi di nomi di luoghi
		bool bGiorno = true;
		bool bNotte = true;
		TArray<FString> Pezzi;
		for (const FString& Scritto : Argomenti)
		{
			if (Scritto.Equals(TEXT("giorno"), ESearchCase::IgnoreCase))
			{
				bNotte = false;
			}
			else if (Scritto.Equals(TEXT("notte"), ESearchCase::IgnoreCase))
			{
				bGiorno = false;
			}
			else if (!Scritto.IsEmpty())
			{
				Pezzi.Add(Scritto);
			}
		}
		if (bGiorno)
		{
			L->Ore.Add(CartolineOraGiorno);
		}
		if (bNotte)
		{
			L->Ore.Add(CartolineOraNotte);
		}
		if (L->Ore.Num() == 0)
		{
			L->Ore.Add(CartolineOraGiorno);
			L->Ore.Add(CartolineOraNotte);
		}
		const TArray<FValdorsoLuogo>& Tutti = ValdorsoLuoghi::Tutti();
		for (int32 I = 0; I < Tutti.Num(); ++I)
		{
			bool bPreso = Pezzi.Num() == 0;
			for (const FString& Pezzo : Pezzi)
			{
				bPreso = bPreso || Tutti[I].Nome.Contains(Pezzo, ESearchCase::IgnoreCase);
			}
			if (bPreso)
			{
				L->Luoghi.Add(I);
			}
		}
		if (L->Luoghi.Num() == 0)
		{
			Uscita.Log(TEXT("Valdorso.Cartoline: nessun luogo con quel nome (per esempio: Valdorso.Cartoline giorno Piazza Mulino)."));
			return;
		}
		// la macchina fotografica: 960 x 540, la luce del gioco
		FActorSpawnParameters Come;
		Come.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ASceneCapture2D* Macchina = Mondo->SpawnActor<ASceneCapture2D>(ASceneCapture2D::StaticClass(), Colono->GetActorLocation(), FRotator::ZeroRotator, Come);
		if (!Macchina)
		{
			Uscita.Log(TEXT("Valdorso.Cartoline: non riesco a creare la macchina fotografica."));
			return;
		}
		// la pellicola e' della macchina (la tiene viva lei, e se ne va con lei)
		UTextureRenderTarget2D* Pellicola = NewObject<UTextureRenderTarget2D>(Macchina);
		Pellicola->RenderTargetFormat = RTF_RGBA8;
		Pellicola->InitAutoFormat(CartolineLarga, CartolineAlta);
		Pellicola->UpdateResourceImmediate(true);
		L->Pellicola = Pellicola;
		USceneCaptureComponent2D* Cattura = Macchina->GetCaptureComponent2D();
		Cattura->TextureTarget = Pellicola;
		Cattura->CaptureSource = ESceneCaptureSource::SCS_FinalColorLDR;
		Cattura->FOVAngle = 75.f;
		Cattura->bCaptureEveryFrame = false;
		Cattura->bCaptureOnMovement = false;
		// il colono sospeso sopra il luogo nella cartolina non si deve vedere
		Cattura->HideActorComponents(Colono);
		L->Macchina = Macchina;
		IFileManager::Get().MakeDirectory(*CartolineCartella(), true);
		L->Righe.Add(FString::Printf(TEXT("Le cartoline della valle, %s: %d luoghi, %d passate. Foto: <NN>_<luogo>_<giorno|notte>_<so|ne>.png"),
			*FDateTime::Now().ToString(TEXT("%d/%m/%Y %H:%M")), L->Luoghi.Num(), L->Ore.Num()));
		CartolineLavoro() = L;
		Uscita.Logf(TEXT("Le cartoline cominciano: %d luoghi, %d passate, circa %.0f secondi. Non muovere il colono. Le foto in %s"),
			L->Luoghi.Num(), L->Ore.Num(), L->Luoghi.Num() * L->Ore.Num() * (CartolineAttesaCarico + 1.f), *CartolineCartella());
		CartolinePasso(0);
	}

	FAutoConsoleCommandWithWorldArgsAndOutputDevice CartolineComandoValle(TEXT("Valdorso.Cartoline"),
		TEXT("Fotografa i luoghi della valle dall'alto, di giorno e di notte, in Saved/Claude/Cartoline. Valdorso.Cartoline [giorno|notte] [luogo ...]"),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateStatic(&CartolineComando));
}
