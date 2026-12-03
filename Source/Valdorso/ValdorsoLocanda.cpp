// Valdorso - Le camere della Locanda di Bruno. Vedi ValdorsoLocanda.h. Scritto da Claude il 20/11/2026.

#include "ValdorsoLocanda.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoZaino.h"
#include "ValdorsoZainoDati.h"
#include "Valdorso.h"
#include "Containers/Ticker.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/IConsoleManager.h"
#include "Misc/DateTime.h"
#include "Misc/DelayedAutoRegister.h"

#define LOCTEXT_NAMESPACE "ValdorsoLocanda"

namespace
{
	void LocandaAvvisa(APlayerController* Chi, const FText& Testo)
	{
		if (AValdorsoPlayerController* Giocatore = Cast<AValdorsoPlayerController>(Chi))
		{
			Giocatore->ClientAvviso(Testo, 6.f, 0.f);
		}
	}

	int64 LocandaAdesso()
	{
		return FDateTime::UtcNow().ToUnixTimestamp();
	}

	/** (03/12) Chi tiene le chiavi di quella camera: Bruno, o l'ostessa dell'osteria di posta. */
	FText LocandaOste(int32 Camera)
	{
		return ValdorsoLocanda::EDellOsteria(Camera) ? LOCTEXT("OsteOsteria", "Gemma") : LOCTEXT("OsteBruno", "Bruno");
	}

	/** (03/12) Come si scrive la camera nel registro degli eventi: "camera 2" da Bruno, "osteria, camera 2" all'osteria. */
	FString LocandaCameraScritta(int32 Camera)
	{
		return FString::Printf(TEXT("%scamera %d"), ValdorsoLocanda::EDellOsteria(Camera) ? TEXT("osteria, ") : TEXT(""), ValdorsoLocanda::NumeroSullaPorta(Camera));
	}

	// --- (02/12, v0.2.8 voce 14) il registro delle camere, sul server ---------------------------------------------

	/** Il registro in memoria e il file da cui viene (se il mondo cambia cartella, per esempio dall'editor, si rilegge). */
	TArray<FValdorsoCameraPresa> LocandaRegistroCamere;
	FString LocandaRegistroFile;

	FString LocandaFileRegistro(const UWorld* Mondo)
	{
		const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo);
		const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
		return FPaths::ProjectSavedDir() / Cartella / TEXT("Camere.json");
	}

	TArray<FValdorsoCameraPresa>& LocandaRegistro(const UWorld* Mondo)
	{
		const FString File = LocandaFileRegistro(Mondo);
		if (File != LocandaRegistroFile || LocandaRegistroCamere.Num() != ValdorsoLocanda::CamereTutte)
		{
			LocandaRegistroFile = File;
			FString Testo;
			FFileHelper::LoadFileToString(Testo, *File);
			LocandaRegistroCamere = ValdorsoLocanda::RegistroDaJson(Testo, ValdorsoLocanda::CamereTutte);
		}
		return LocandaRegistroCamere;
	}

	void LocandaSalvaRegistro(const UWorld* Mondo)
	{
		const FString File = LocandaFileRegistro(Mondo);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		if (!FFileHelper::SaveStringToFile(ValdorsoLocanda::RegistroInJson(LocandaRegistro(Mondo), ValdorsoLocanda::CamereTutte), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Locanda: non riesco a scrivere il registro delle camere in %s"), *File);
		}
	}

	FString LocandaNome(const APlayerController* Chi)
	{
		return Chi && Chi->PlayerState ? Chi->PlayerState->GetPlayerName() : FString();
	}

	/** Scrive nel registro che quella camera e' di Chi fino a Fino (Fino 0 = la libera, ma solo se era sua). Vero se e' cambiato. */
	bool LocandaSegnaCamera(const UWorld* Mondo, int32 Camera, const FString& Chi, int64 Fino)
	{
		TArray<FValdorsoCameraPresa>& Registro = LocandaRegistro(Mondo);
		if (!Registro.IsValidIndex(Camera - 1) || Chi.IsEmpty())
		{
			return false;
		}
		FValdorsoCameraPresa& Riga = Registro[Camera - 1];
		if (Fino <= 0)
		{
			if (Riga.Chi != Chi)
			{
				return false;
			}
			Riga = FValdorsoCameraPresa();
			return true;
		}
		if (Riga.Chi == Chi && Riga.FinoUtc == Fino)
		{
			return false;
		}
		Riga.Chi = Chi;
		Riga.FinoUtc = Fino;
		return true;
	}

	/** Toglie dallo zaino tutte le chiavi di camera tranne quella di Tieni (0 = tutte). Vero se ha tolto qualcosa. */
	bool LocandaTogliChiavi(FValdorsoZaino& Zaino, int32 Tieni)
	{
		bool bTolto = false;
		for (int32 N = 1; N <= ValdorsoLocanda::CamereTutte; ++N)
		{
			if (N == Tieni)
			{
				continue;
			}
			const FName Chiave = ValdorsoLocanda::ChiaveDellaCamera(N);
			const int32 Quante = ValdorsoZaino::Conta(Zaino, Chiave);
			if (Quante > 0 && ValdorsoZaino::TogliOggetto(Zaino, Chiave, Quante))
			{
				bTolto = true;
			}
		}
		return bTolto;
	}

	/** Vero se quel giocatore e' accanto alla porta chiusa da quella chiave (allora non gliela si toglie: resterebbe dentro). */
	bool LocandaAccantoAllaPorta(const APlayerController* Chi, FName Chiave)
	{
		const APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
		UWorld* Mondo = Corpo ? Corpo->GetWorld() : nullptr;
		if (!Mondo)
		{
			return false;
		}
		for (TActorIterator<AValdorsoPorta> It(Mondo); It; ++It)
		{
			const FVector Porta = It->GetActorLocation();
			const FVector Lui = Corpo->GetActorLocation();
			if (It->Chiave == Chiave && FVector::Dist2D(Porta, Lui) < ValdorsoLocanda::RaggioPorta
				&& FMath::Abs(Porta.Z - Lui.Z) < ValdorsoLocanda::AltezzaPorta + 100.f)
			{
				return true;
			}
		}
		return false;
	}

	/** Ogni 5 secondi, sul server: a chi e' scaduta la notte Bruno riprende la chiave; e le chiavi di camera "orfane"
	 *  (di una camera che non e' la sua) spariscono. */
	bool LocandaGiro(float)
	{
		if (!GEngine)
		{
			return true;
		}
		const int64 Adesso = LocandaAdesso();
		for (const FWorldContext& Contesto : GEngine->GetWorldContexts())
		{
			UWorld* Mondo = Contesto.World();
			if (!Mondo || !Mondo->IsGameWorld() || Mondo->GetNetMode() == NM_Client)
			{
				continue;
			}
			for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerController* Chi = It->Get();
				UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Chi);
				if (!Zaino)
				{
					continue;
				}
				const FValdorsoZaino& Dentro = Zaino->Contenuto();
				const int32 Camera = Dentro.CameraLocanda;
				const bool bScaduta = Camera > 0 && Adesso >= Dentro.CameraFinoUtc;
				// (02/12, voce 14) una notte valida presa prima del registro (o dopo un file perso) ci viene scritta,
				// se la riga e' libera o gia' sua
				if (Camera > 0 && !bScaduta)
				{
					const TArray<FValdorsoCameraPresa>& Registro = LocandaRegistro(Mondo);
					const FString Nome = LocandaNome(Chi);
					if (Registro.IsValidIndex(Camera - 1) && (Registro[Camera - 1].Chi == Nome || Registro[Camera - 1].FinoUtc <= Adesso)
						&& LocandaSegnaCamera(Mondo, Camera, Nome, Dentro.CameraFinoUtc))
					{
						LocandaSalvaRegistro(Mondo);
					}
				}
				if (bScaduta && (!Chi->GetPawn() || LocandaAccantoAllaPorta(Chi, ValdorsoLocanda::ChiaveDellaCamera(Camera))))
				{
					continue;   // e' in camera (o sulla soglia): Bruno aspetta che esca
				}
				bool bAvvisa = false;
				Zaino->Cambia([Camera, bScaduta, &bAvvisa](FValdorsoZaino& Z)
				{
					bool bCambiato = LocandaTogliChiavi(Z, bScaduta ? 0 : Camera);
					if (bScaduta)
					{
						Z.CameraLocanda = 0;
						Z.CameraFinoUtc = 0;
						bCambiato = true;
						bAvvisa = true;
					}
					return bCambiato;
				});
				if (bAvvisa)
				{
					// (02/12, voce 14) la camera torna libera anche nel registro
					if (LocandaSegnaCamera(Mondo, Camera, LocandaNome(Chi), 0))
					{
						LocandaSalvaRegistro(Mondo);
					}
					LocandaAvvisa(Chi, FText::Format(ValdorsoLocanda::EDellOsteria(Camera)
						? LOCTEXT("ScadutaOsteria", "La notte all'osteria è finita: {1} si è ripresa la chiave della camera {0}.")
						: LOCTEXT("Scaduta", "La notte alla locanda è finita: {1} si è ripreso la chiave della camera {0}."),
						FText::AsNumber(ValdorsoLocanda::NumeroSullaPorta(Camera)), LocandaOste(Camera)));
					ValdorsoRegistroEventi::Annota(TEXT("Locanda"), Chi ? Chi->GetPawn() : nullptr, nullptr, FVector::ZeroVector, LocandaCameraScritta(Camera) + TEXT(": notte finita"));
				}
			}
		}
		return true;
	}

	FDelayedAutoRegisterHelper LocandaAvvio(EDelayedRegisterRunPhase::EndOfEngineInit, []()
	{
		FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&LocandaGiro), 5.f);
	});

	/** La prima camera che nessuno di quelli in gioco ha (0 = tutte prese). (secondo controllo) Conta anche chi ha la
	 *  notte scaduta ma e' ancora in camera con la chiave: finche' Bruno non se la riprende, la camera e' sua. */
	int32 LocandaCameraLibera(UWorld* Mondo, bool bOsteria)
	{
		TSet<int32> Prese;
		if (Mondo)
		{
			for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
			{
				if (const UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(It->Get()))
				{
					const FValdorsoZaino& Dentro = Zaino->Contenuto();
					if (Dentro.CameraLocanda > 0)
					{
						Prese.Add(Dentro.CameraLocanda);
					}
				}
			}
		}
		// (02/12, voce 14) e il registro: anche chi non e' in gioco adesso tiene la sua camera finche' la notte vale
		// (03/12, voce 13) da Bruno si cerca tra le sue cinque, all'osteria tra le sue tre
		return ValdorsoLocanda::CameraLibera(LocandaRegistro(Mondo), Prese, LocandaAdesso(),
			bOsteria ? ValdorsoLocanda::Camere + 1 : 1, bOsteria ? ValdorsoLocanda::CamereTutte : ValdorsoLocanda::Camere);
	}
}

namespace ValdorsoLocanda
{
	FName ChiaveDellaCamera(int32 Camera)
	{
		if (EDellOsteria(Camera))
		{
			return FName(*FString::Printf(TEXT("Chiave_Osteria_%d"), NumeroSullaPorta(Camera)));
		}
		return Camera >= 1 && Camera <= Camere ? FName(*FString::Printf(TEXT("Chiave_Camera_%d"), Camera)) : FName();
	}

	bool EChiaveDiCamera(FName Id)
	{
		const FString Nome = Id.ToString();
		return Nome.StartsWith(TEXT("Chiave_Camera_")) || Nome.StartsWith(TEXT("Chiave_Osteria_"));
	}

	int32 CameraLibera(const TArray<FValdorsoCameraPresa>& Registro, const TSet<int32>& DiChiGioca, int64 Adesso, int32 Da, int32 A)
	{
		for (int32 N = FMath::Max(1, Da); N <= FMath::Min(A, CamereTutte); ++N)
		{
			const bool bNelRegistro = Registro.IsValidIndex(N - 1) && !Registro[N - 1].Chi.IsEmpty() && Registro[N - 1].FinoUtc > Adesso;
			if (!bNelRegistro && !DiChiGioca.Contains(N))
			{
				return N;
			}
		}
		return 0;
	}

	FString RegistroInJson(const TArray<FValdorsoCameraPresa>& Registro, int32 Quante)
	{
		Quante = FMath::Clamp(Quante, 1, CamereTutte);
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (int32 N = 1; N <= Quante; ++N)
		{
			TSharedRef<FJsonObject> Riga = MakeShared<FJsonObject>();
			Riga->SetNumberField(TEXT("camera"), N);
			Riga->SetStringField(TEXT("chi"), Registro.IsValidIndex(N - 1) ? Registro[N - 1].Chi : FString());
			// (come testo: un numero cosi' grande in JSON perderebbe cifre)
			Riga->SetStringField(TEXT("fino_utc"), LexToString(Registro.IsValidIndex(N - 1) ? Registro[N - 1].FinoUtc : static_cast<int64>(0)));
			Righe.Add(MakeShared<FJsonValueObject>(Riga));
		}
		TSharedRef<FJsonObject> Tutto = MakeShared<FJsonObject>();
		Tutto->SetNumberField(TEXT("versione"), 1);
		Tutto->SetArrayField(TEXT("camere"), Righe);
		FString Testo;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Testo);
		FJsonSerializer::Serialize(Tutto, Scrittore);
		return Testo;
	}

	TArray<FValdorsoCameraPresa> RegistroDaJson(const FString& Testo, int32 Quante)
	{
		TArray<FValdorsoCameraPresa> Registro;
		Registro.SetNum(FMath::Clamp(Quante, 1, CamereTutte));
		TSharedPtr<FJsonObject> Tutto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		const TArray<TSharedPtr<FJsonValue>>* Righe = nullptr;
		if (Testo.IsEmpty() || !FJsonSerializer::Deserialize(Lettore, Tutto) || !Tutto.IsValid() || !Tutto->TryGetArrayField(TEXT("camere"), Righe) || !Righe)
		{
			return Registro;
		}
		for (const TSharedPtr<FJsonValue>& Valore : *Righe)
		{
			const TSharedPtr<FJsonObject>* Riga = nullptr;
			if (!Valore.IsValid() || !Valore->TryGetObject(Riga) || !Riga || !Riga->IsValid())
			{
				continue;
			}
			int32 N = 0;
			FString Chi;
			FString Fino;
			(*Riga)->TryGetNumberField(TEXT("camera"), N);
			(*Riga)->TryGetStringField(TEXT("chi"), Chi);
			(*Riga)->TryGetStringField(TEXT("fino_utc"), Fino);
			if (Registro.IsValidIndex(N - 1) && !Chi.IsEmpty())
			{
				Registro[N - 1].Chi = Chi.Left(64);
				Registro[N - 1].FinoUtc = FCString::Atoi64(*Fino);
			}
		}
		return Registro;
	}

	bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo)
	{
		static const FName EvCamera(TEXT("LocandaCamera"));
		static const FName EvRendi(TEXT("LocandaRendi"));
		// (03/12, v0.2.8 voce 13) gli stessi due eventi dall'ostessa dell'osteria di posta: tre camere, meta' prezzo
		static const FName EvCameraOsteria(TEXT("OsteriaCamera"));
		static const FName EvRendiOsteria(TEXT("OsteriaRendi"));
		const bool bOsteria = Evento == EvCameraOsteria || Evento == EvRendiOsteria;
		if (Evento != EvCamera && Evento != EvRendi && !bOsteria)
		{
			return false;
		}
		const bool bRendi = Evento == EvRendi || Evento == EvRendiOsteria;
		const int32 Prezzo = bOsteria ? PrezzoNotteOsteria : PrezzoNotte;
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Chi);
		if (!Chi || !Zaino)
		{
			InOutProssimo = FName(TEXT("ancora"));
			return true;
		}
		const int64 Adesso = LocandaAdesso();
		const FValdorsoZaino& Dentro = Zaino->Contenuto();
		// la sua camera (anche con la notte scaduta, finche' Bruno non si e' ripreso la chiave) e se la notte vale ancora
		const int32 Sua = Dentro.CameraLocanda;
		const bool bVale = Sua > 0 && Adesso < Dentro.CameraFinoUtc;
		// (03/12) una camera sola alla volta: quella che ha e' dell'altra locanda?
		const bool bAltrove = Sua > 0 && EDellOsteria(Sua) != bOsteria;

		if (bRendi)
		{
			if (Sua == 0 || bAltrove)
			{
				InOutProssimo = FName(TEXT("camera_nessuna"));
				return true;
			}
			Zaino->Cambia([](FValdorsoZaino& Z)
			{
				LocandaTogliChiavi(Z, 0);
				Z.CameraLocanda = 0;
				Z.CameraFinoUtc = 0;
				return true;
			});
			// (02/12, voce 14) la camera torna libera anche nel registro
			if (LocandaSegnaCamera(Chi->GetWorld(), Sua, LocandaNome(Chi), 0))
			{
				LocandaSalvaRegistro(Chi->GetWorld());
			}
			ValdorsoRegistroEventi::Annota(TEXT("Locanda"), Chi->GetPawn(), Png, Png ? Png->GetActorLocation() : FVector::ZeroVector, LocandaCameraScritta(Sua) + TEXT(": chiave resa"));
			InOutProssimo = FName(TEXT("camera_resa"));
			return true;
		}

		// (03/12) ha gia' una camera dall'altro oste: prima la rende (o aspetta che la notte finisca)
		if (bAltrove)
		{
			InOutProssimo = FName(TEXT("camera_altrove"));
			return true;
		}
		// ha gia' la camera ma non la chiave (lo zaino era pieno, o l'ha svuotato): Bruno gliela rida', senza pagare
		if (bVale && ValdorsoZaino::Conta(Dentro, ChiaveDellaCamera(Sua)) == 0)
		{
			// (Dai avvisa da solo: "Ricevi..." o "Lo zaino e' pieno")
			InOutProssimo = FName(Zaino->Dai(ChiaveDellaCamera(Sua), 1, true) < 1 ? TEXT("ancora") : TEXT("camera_presa"));
			return true;
		}
		// una camera: nuova, o un'altra notte in quella che ha gia'
		if (Dentro.Monete < Prezzo)
		{
			InOutProssimo = FName(TEXT("camera_soldi"));
			return true;
		}
		const int32 Camera = Sua > 0 ? Sua : LocandaCameraLibera(Chi->GetWorld(), bOsteria);
		if (Camera == 0)
		{
			InOutProssimo = FName(TEXT("camera_piena"));
			return true;
		}
		const FName Chiave = ChiaveDellaCamera(Camera);
		bool bPagato = false;
		Zaino->Cambia([Camera, Sua, Adesso, Prezzo, &bPagato](FValdorsoZaino& Z)
		{
			if (Z.Monete < Prezzo)
			{
				return false;
			}
			Z.Monete -= Prezzo;
			Z.CameraLocanda = static_cast<uint8>(Camera);
			// un'altra notte si aggiunge a quella che resta
			Z.CameraFinoUtc = (Sua > 0 ? FMath::Max(Z.CameraFinoUtc, Adesso) : Adesso) + SecondiPerNotte;
			LocandaTogliChiavi(Z, Camera);
			bPagato = true;
			return true;
		});
		if (!bPagato)
		{
			InOutProssimo = FName(TEXT("camera_soldi"));
			return true;
		}
		// (02/12, voce 14) Bruno scrive nel registro di chi e' la camera e fino a quando
		if (LocandaSegnaCamera(Chi->GetWorld(), Camera, LocandaNome(Chi), Zaino->Contenuto().CameraFinoUtc))
		{
			LocandaSalvaRegistro(Chi->GetWorld());
		}
		if (ValdorsoZaino::Conta(Zaino->Contenuto(), Chiave) == 0 && Zaino->Dai(Chiave, 1, false) < 1)
		{
			// zaino pieno: la notte e' pagata e segnata, la chiave la ritira tornando da Bruno (qui sopra)
			LocandaAvvisa(Chi, FText::Format(LOCTEXT("ZainoPieno", "Lo zaino è pieno: fai posto e torna da {0}, la chiave ti aspetta."), LocandaOste(Camera)));
		}
		else if (Sua > 0)
		{
			LocandaAvvisa(Chi, FText::Format(LOCTEXT("Allungata", "Camera {0}: un'altra notte pagata."), FText::AsNumber(NumeroSullaPorta(Camera))));
		}
		else
		{
			LocandaAvvisa(Chi, FText::Format(LOCTEXT("Presa", "Camera {0}, al piano di sopra: è tua fino a domani a quest'ora."), FText::AsNumber(NumeroSullaPorta(Camera))));
		}
		ValdorsoRegistroEventi::Annota(TEXT("Locanda"), Chi->GetPawn(), Png, Png ? Png->GetActorLocation() : FVector::ZeroVector,
			FString::Printf(TEXT("%s: %s, %d Lucio"), *LocandaCameraScritta(Camera), Sua > 0 ? TEXT("un'altra notte") : TEXT("presa"), Prezzo));
		InOutProssimo = FName(Sua > 0 ? TEXT("camera_ancora") : TEXT("camera_presa"));
		return true;
	}
}

// ---------------------------------------------------------------------------------------------------------- console

namespace
{
	FAutoConsoleCommandWithWorldArgsAndOutputDevice LocandaComandoScade(TEXT("Valdorso.Locanda.Scade"),
		TEXT("Valdorso.Locanda.Scade [nome]: la notte alla locanda finisce subito (per le prove). Sul server o da soli."),
		FConsoleCommandWithWorldArgsAndOutputDeviceDelegate::CreateLambda([](const TArray<FString>& Parole, UWorld* Mondo, FOutputDevice& Uscita)
		{
			if (!Mondo || Mondo->GetNetMode() == NM_Client)
			{
				Uscita.Log(TEXT("Valdorso.Locanda.Scade: solo sul server (o giocando da soli)."));
				return;
			}
			for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
			{
				APlayerController* Chi = It->Get();
				const FString Nome = Chi && Chi->PlayerState ? Chi->PlayerState->GetPlayerName() : FString();
				if (Parole.Num() > 0 && !Nome.Equals(Parole[0], ESearchCase::IgnoreCase))
				{
					continue;
				}
				if (UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Chi))
				{
					Zaino->Cambia([](FValdorsoZaino& Z)
					{
						if (Z.CameraLocanda == 0)
						{
							return false;
						}
						Z.CameraFinoUtc = 1;
						return true;
					});
					Uscita.Logf(TEXT("Valdorso.Locanda.Scade: %s, notte finita (la chiave sparisce entro 5 secondi, se non e' accanto alla porta)."), *Nome);
				}
			}
		}));
}

#undef LOCTEXT_NAMESPACE
