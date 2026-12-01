// Valdorso - Lo stato del mondo che il server racconta (vedi il .h).

#include "ValdorsoStatoMondo.h"
#include "ValdorsoCielo.h"
#include "ValdorsoDiario.h"
#include "ValdorsoTempo.h"
#include "ValdorsoVersione.h"
#include "Valdorso.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameSession.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopeLock.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "CoreGlobals.h"
#include "HttpServerModule.h"
#include "IHttpRouter.h"
#include "HttpServerRequest.h"
#include "HttpServerResponse.h"
#include "HttpServerConstants.h"
#include "HttpPath.h"

#define LOCTEXT_NAMESPACE "ValdorsoStatoMondo"

namespace ValdorsoStatoMondo
{
	FString InJson(const FValdorsoStatoMondo& Stato)
	{
		TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
		Oggetto->SetStringField(TEXT("gioco"), TEXT("Valdorso"));
		Oggetto->SetStringField(TEXT("versione"), Stato.Versione);
		Oggetto->SetStringField(TEXT("nome_versione"), Stato.NomeVersione);
		Oggetto->SetNumberField(TEXT("ora"), FMath::RoundToFloat(Stato.Ora * 100.f) / 100.f);
		Oggetto->SetStringField(TEXT("tempo"), Stato.Tempo);
		Oggetto->SetStringField(TEXT("stagione"), Stato.Stagione);
		Oggetto->SetNumberField(TEXT("coloni"), Stato.Coloni);
		Oggetto->SetNumberField(TEXT("posti"), Stato.Posti);
		Oggetto->SetStringField(TEXT("notizia"), Stato.Notizia);
		Oggetto->SetStringField(TEXT("aggiornato"), Stato.Aggiornato);
		Oggetto->SetBoolField(TEXT("aperto"), Stato.bAperto);

		FString Testo;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Scrittore = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Testo);
		FJsonSerializer::Serialize(Oggetto, Scrittore);
		return Testo;
	}

	bool DaJson(const FString& Testo, FValdorsoStatoMondo& OutStato)
	{
		TSharedPtr<FJsonObject> Oggetto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		if (!FJsonSerializer::Deserialize(Lettore, Oggetto) || !Oggetto.IsValid())
		{
			return false;
		}
		FString Gioco;
		if (!Oggetto->TryGetStringField(TEXT("gioco"), Gioco) || Gioco != TEXT("Valdorso"))
		{
			return false;
		}
		FValdorsoStatoMondo Stato;
		Oggetto->TryGetStringField(TEXT("versione"), Stato.Versione);
		Oggetto->TryGetStringField(TEXT("nome_versione"), Stato.NomeVersione);
		double Numero = -1.0;
		if (Oggetto->TryGetNumberField(TEXT("ora"), Numero))
		{
			Stato.Ora = static_cast<float>(Numero);
		}
		Oggetto->TryGetStringField(TEXT("tempo"), Stato.Tempo);
		Oggetto->TryGetStringField(TEXT("stagione"), Stato.Stagione);
		if (Oggetto->TryGetNumberField(TEXT("coloni"), Numero))
		{
			Stato.Coloni = FMath::Max(0, FMath::RoundToInt(Numero));
		}
		if (Oggetto->TryGetNumberField(TEXT("posti"), Numero))
		{
			Stato.Posti = FMath::Max(0, FMath::RoundToInt(Numero));
		}
		Oggetto->TryGetStringField(TEXT("notizia"), Stato.Notizia);
		Stato.Notizia = Stato.Notizia.Left(200);
		Oggetto->TryGetStringField(TEXT("aggiornato"), Stato.Aggiornato);
		Oggetto->TryGetBoolField(TEXT("aperto"), Stato.bAperto);
		OutStato = Stato;
		return true;
	}

	FString OraLeggibile(float Ora)
	{
		if (Ora < 0.f)
		{
			return FString();
		}
		int32 Minuti = FMath::FloorToInt(FMath::Fmod(Ora, 24.f) * 60.f + 0.001f);
		Minuti = FMath::Clamp(Minuti, 0, 24 * 60 - 1);
		return FString::Printf(TEXT("%02d:%02d"), Minuti / 60, Minuti % 60);
	}

	FString StagioneDi(const FDateTime& Quando)
	{
		// come i contadini della valle: l'inverno da dicembre a febbraio, e così via
		switch (Quando.GetMonth())
		{
		case 12: case 1: case 2: return TEXT("inverno");
		case 3: case 4: case 5:  return TEXT("primavera");
		case 6: case 7: case 8:  return TEXT("estate");
		default:                 return TEXT("autunno");
		}
	}

	FText Riga(const FValdorsoStatoMondo& Stato)
	{
		if (!Stato.bAperto)
		{
			return LOCTEXT("Chiusa", "La valle è chiusa per lavori: lo staff la riapre presto.");
		}
		TArray<FString> Pezzi;
		const FString Ora = OraLeggibile(Stato.Ora);
		if (!Ora.IsEmpty())
		{
			Pezzi.Add(FText::Format(LOCTEXT("Ore", "Nella valle sono le {0}"), FText::FromString(Ora)).ToString());
		}
		if (!Stato.Tempo.IsEmpty())
		{
			Pezzi.Add(Stato.Tempo.ToLower());
		}
		if (!Stato.Stagione.IsEmpty())
		{
			Pezzi.Add(Stato.Stagione);
		}
		if (Stato.Coloni == 1)
		{
			Pezzi.Add(LOCTEXT("UnColono", "un colono").ToString());
		}
		else if (Stato.Coloni > 1)
		{
			Pezzi.Add(FText::Format(LOCTEXT("Coloni", "{0} coloni"), FText::AsNumber(Stato.Coloni)).ToString());
		}
		else
		{
			Pezzi.Add(LOCTEXT("NessunColono", "nessun colono in giro").ToString());
		}
		return FText::FromString(FString::Join(Pezzi, TEXT(" · ")));
	}

	FString IndirizzoStato(const FString& IndirizzoServer, int32 Porta)
	{
		FString Host = IndirizzoServer.TrimStartAndEnd();
		if (Host.IsEmpty())
		{
			return FString();
		}
		// via un eventuale "unreal://" o "http://" e la porta del gioco (l'IPv6 tra parentesi quadre resta intero)
		int32 Doppi = INDEX_NONE;
		if (Host.FindChar(TEXT('/'), Doppi))
		{
			Host.Split(TEXT("://"), nullptr, &Host);
		}
		if (Host.StartsWith(TEXT("[")))
		{
			int32 Chiusa = INDEX_NONE;
			if (Host.FindChar(TEXT(']'), Chiusa))
			{
				Host = Host.Left(Chiusa + 1);
			}
		}
		else
		{
			int32 DuePunti = INDEX_NONE;
			if (Host.FindLastChar(TEXT(':'), DuePunti))
			{
				Host = Host.Left(DuePunti);
			}
		}
		Host.RemoveFromEnd(TEXT("/"));
		return Host.IsEmpty() ? FString() : FString::Printf(TEXT("http://%s:%d/stato"), *Host, Porta);
	}

	bool SegnalazioneValida(const FString& Testo, FString& OutMotivo, FString& OutTipo, FString& OutVersione)
	{
		OutMotivo.Reset();
		OutTipo.Reset();
		OutVersione.Reset();
		if (Testo.IsEmpty())
		{
			OutMotivo = TEXT("la segnalazione è vuota");
			return false;
		}
		if (Testo.Len() > SegnalazioneMassimoByte)
		{
			OutMotivo = TEXT("la segnalazione è troppo grande");
			return false;
		}
		TSharedPtr<FJsonObject> Oggetto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		if (!FJsonSerializer::Deserialize(Lettore, Oggetto) || !Oggetto.IsValid())
		{
			OutMotivo = TEXT("la segnalazione non si legge");
			return false;
		}
		FString Gioco;
		if (!Oggetto->TryGetStringField(TEXT("gioco"), Gioco) || Gioco != TEXT("Valdorso"))
		{
			OutMotivo = TEXT("non è una segnalazione di Valdorso");
			return false;
		}
		FString Tipo;
		Oggetto->TryGetStringField(TEXT("tipo"), Tipo);
		if (Tipo != TEXT("crash") && Tipo != TEXT("chiusura"))
		{
			OutMotivo = TEXT("tipo di segnalazione sconosciuto");
			return false;
		}
		FString Versione;
		Oggetto->TryGetStringField(TEXT("versione"), Versione);
		if (Versione.Len() > 32)
		{
			OutMotivo = TEXT("la versione è scritta male");
			return false;
		}
		OutTipo = Tipo;
		OutVersione = Versione.IsEmpty() ? FString(TEXT("?")) : Versione;
		return true;
	}

	FString NomeFileSegnalazione(const FDateTime& Quando, int32 Numero)
	{
		return FString::Printf(TEXT("Crash_%s_%d.json"), *Quando.ToString(TEXT("%Y%m%d_%H%M%S")), FMath::Max(1, Numero));
	}

	FString CartellaSegnalazioni()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("CrashGiocatori"));
	}

	FString NotiziaDaFile(const FString& Testo)
	{
		TArray<FString> Righe;
		Testo.ParseIntoArrayLines(Righe, true);
		for (int32 I = Righe.Num() - 1; I >= 0; --I)
		{
			const FString Riga = Righe[I].TrimStartAndEnd();
			if (!Riga.IsEmpty() && !Riga.StartsWith(TEXT("#")))
			{
				return Riga.Left(200);
			}
		}
		return FString();
	}
}

// ------------------------------------------------------------------------------------------------
// (30/11) La cassetta delle segnalazioni dei crash
// ------------------------------------------------------------------------------------------------

namespace
{
	/** Quante segnalazioni sono arrivate nell'ultima ora (le risposte della pagina vengono dal giro del motore, sul
	 *  filo principale; il lucchetto è solo per sicurezza). */
	struct FValdorsoCassettaCrash
	{
		FCriticalSection Lucchetto;
		TArray<double> Arrivi;
		int32 Contatore = 0;
	};

	TUniquePtr<FHttpServerResponse> RispostaSegnalazione(EHttpServerResponseCodes Codice, bool bFatto, const FString& Testo)
	{
		TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
		Oggetto->SetBoolField(TEXT("ok"), bFatto);
		Oggetto->SetStringField(bFatto ? TEXT("numero") : TEXT("motivo"), Testo);
		FString Json;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Scrittore = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json);
		FJsonSerializer::Serialize(Oggetto, Scrittore);
		TUniquePtr<FHttpServerResponse> Risposta = FHttpServerResponse::Create(Json, TEXT("application/json"));
		Risposta->Code = Codice;
		Risposta->Headers.Add(TEXT("Cache-Control"), { TEXT("no-store") });
		return Risposta;
	}

	TUniquePtr<FHttpServerResponse> RiceviSegnalazione(const FHttpServerRequest& Richiesta, FValdorsoCassettaCrash& Cassetta)
	{
		const TArray<uint8>& Corpo = Richiesta.Body;
		if (Corpo.Num() <= 0)
		{
			return RispostaSegnalazione(EHttpServerResponseCodes::BadRequest, false, TEXT("la segnalazione è vuota"));
		}
		if (Corpo.Num() > ValdorsoStatoMondo::SegnalazioneMassimoByte)
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Segnalazione di crash rifiutata: troppo grande (%d byte)"), Corpo.Num());
			return RispostaSegnalazione(EHttpServerResponseCodes::RequestTooLarge, false, TEXT("la segnalazione è troppo grande"));
		}
		const FUTF8ToTCHAR Convertito(reinterpret_cast<const ANSICHAR*>(Corpo.GetData()), Corpo.Num());
		const FString Testo(Convertito.Length(), Convertito.Get());

		FString Motivo;
		FString Tipo;
		FString Versione;
		if (!ValdorsoStatoMondo::SegnalazioneValida(Testo, Motivo, Tipo, Versione))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Segnalazione di crash rifiutata: %s"), *Motivo);
			return RispostaSegnalazione(EHttpServerResponseCodes::BadRequest, false, Motivo);
		}

		int32 Numero = 0;
		{
			FScopeLock Chiuso(&Cassetta.Lucchetto);
			const double Adesso = FPlatformTime::Seconds();
			Cassetta.Arrivi.RemoveAll([Adesso](double Quando) { return Adesso - Quando > 3600.0; });
			if (Cassetta.Arrivi.Num() >= ValdorsoStatoMondo::SegnalazioniMassimoOra)
			{
				UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Segnalazione di crash rifiutata: già %d nell'ultima ora"), Cassetta.Arrivi.Num());
				return RispostaSegnalazione(EHttpServerResponseCodes::TooManyRequests, false, TEXT("troppe segnalazioni in poco tempo: riprova più tardi"));
			}
			Cassetta.Arrivi.Add(Adesso);
			Numero = ++Cassetta.Contatore;
		}

		const FString Cartella = ValdorsoStatoMondo::CartellaSegnalazioni();
		IFileManager& File = IFileManager::Get();
		File.MakeDirectory(*Cartella, true);
		TArray<FString> Gia;
		File.FindFiles(Gia, *(Cartella / TEXT("Crash_*.json")), true, false);
		if (Gia.Num() >= ValdorsoStatoMondo::SegnalazioniMassimoCartella)
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Segnalazione di crash rifiutata: in %s ce ne sono già %d (svuotala)"), *Cartella, Gia.Num());
			return RispostaSegnalazione(EHttpServerResponseCodes::ServiceUnavail, false, TEXT("la cassetta delle segnalazioni è piena: avvisa lo staff"));
		}

		// Si salva com'è arrivata, dentro una busta con l'ora d'arrivo e la versione del server.
		TSharedPtr<FJsonObject> Dentro;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		FJsonSerializer::Deserialize(Lettore, Dentro);
		const FDateTime Arrivo = FDateTime::UtcNow();
		TSharedRef<FJsonObject> Busta = MakeShared<FJsonObject>();
		Busta->SetStringField(TEXT("ricevuta"), Arrivo.ToIso8601());
		Busta->SetStringField(TEXT("versione_server"), FString(ValdorsoVersione::Numero()));
		if (!Dentro.IsValid())
		{
			Dentro = MakeShared<FJsonObject>();
		}
		Busta->SetObjectField(TEXT("segnalazione"), Dentro);
		FString Scritto;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Scritto);
		FJsonSerializer::Serialize(Busta, Scrittore);

		FString Nome = ValdorsoStatoMondo::NomeFileSegnalazione(Arrivo, Numero);
		const FString Percorso = Cartella / Nome;
		if (!FFileHelper::SaveStringToFile(Scritto, *Percorso, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Segnalazione di crash non salvata in %s"), *Percorso);
			return RispostaSegnalazione(EHttpServerResponseCodes::ServerError, false, TEXT("il server non è riuscito a salvarla"));
		}
		UE_LOG(LogValdorso, Log, TEXT("[Valdorso] Segnalazione di crash ricevuta: %s, versione %s, %d byte -> %s"), *Tipo, *Versione, Corpo.Num(), *Percorso);
		Nome.RemoveFromEnd(TEXT(".json"));
		return RispostaSegnalazione(EHttpServerResponseCodes::Ok, true, Nome);
	}
}

// ------------------------------------------------------------------------------------------------
// L'attore sul server
// ------------------------------------------------------------------------------------------------

AValdorsoStatoMondo::AValdorsoStatoMondo()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 1.f;
	// Vive solo sul server: ai PC non serve (lo chiedono alla pagina, prima di entrare).
	bReplicates = false;
	SetCanBeDamaged(false);
	JsonPronto = MakeShared<FString, ESPMode::ThreadSafe>();
	JsonDiario = MakeShared<FString, ESPMode::ThreadSafe>();
}

void AValdorsoStatoMondo::BeginPlay()
{
	Super::BeginPlay();
	if (!HasAuthority() || GetNetMode() == NM_Client)
	{
		SetActorTickEnabled(false);
		return;
	}
	// Solo il server dedicato (o la prova, se chiesta): sul PC di chi gioca da solo non serve.
	if (!(IsRunningDedicatedServer() || bServiAncheInProva))
	{
		SetActorTickEnabled(false);
		return;
	}
	Componi();
	ComponiDiario();
	ApriPagina();
}

void AValdorsoStatoMondo::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ChiudiPagina();
	Super::EndPlay(EndPlayReason);
}

void AValdorsoStatoMondo::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Attesa += DeltaSeconds;
	if (Attesa >= Intervallo)
	{
		Attesa = 0.f;
		Componi();
	}
	// (01/12) il diario della serata si rifà ogni minuto: legge il registro eventi di oggi e di ieri
	AttesaDiario += DeltaSeconds;
	if (AttesaDiario >= 60.f)
	{
		AttesaDiario = 0.f;
		ComponiDiario();
	}
}

void AValdorsoStatoMondo::ComponiDiario()
{
	const UWorld* Mondo = GetWorld();
	if (!Mondo || !Mondo->IsGameWorld())
	{
		return;
	}
	const FDateTime Adesso = FDateTime::UtcNow();
	const FValdorsoDiarioGiorno Oggi = ValdorsoDiario::DelGiorno(Adesso);
	const FValdorsoDiarioGiorno Ieri = ValdorsoDiario::DelGiorno(Adesso - FTimespan::FromDays(1.0));
	const FString Json = ValdorsoDiario::InJson(Oggi, Ieri, Adesso.ToIso8601());
	if (JsonDiario.IsValid())
	{
		*JsonDiario = Json;
	}
	// una copia su disco, un file al giorno (la legge il bot di Discord; resta anche dopo che il registro è vecchio)
	const FString Cartella = ValdorsoDiario::CartellaDiari();
	IFileManager::Get().MakeDirectory(*Cartella, true);
	FFileHelper::SaveStringToFile(Json, *(Cartella / FString::Printf(TEXT("Diario_%s.json"), *Oggi.Giorno)), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

void AValdorsoStatoMondo::Componi()
{
	UWorld* Mondo = GetWorld();
	if (!Mondo)
	{
		return;
	}
	FValdorsoStatoMondo Stato;
	Stato.Versione = ValdorsoVersione::Numero();
	Stato.NomeVersione = ValdorsoVersione::Nome();
	for (TActorIterator<AValdorsoCielo> It(Mondo); It; ++It)
	{
		Stato.Ora = It->Ora();
		break;
	}
	if (const AValdorsoTempo* Tempo = AValdorsoTempo::Di(Mondo))
	{
		Stato.Tempo = ValdorsoTempo::Nome(Tempo->GetTempo());
	}
	const FDateTime Adesso = FDateTime::UtcNow();
	Stato.Stagione = ValdorsoStatoMondo::StagioneDi(Adesso);
	if (AGameModeBase* Modo = Mondo->GetAuthGameMode())
	{
		Stato.Coloni = Modo->GetNumPlayers();
		if (Modo->GameSession)
		{
			Stato.Posti = Modo->GameSession->MaxPlayers;
		}
	}
	// La notizia dello staff: Saved/Server/Notizie.txt (si legge ogni volta: si può cambiare mentre il server gira).
	const FString FileNotizie = FPaths::ProjectSavedDir() / TEXT("Server") / TEXT("Notizie.txt");
	FString TestoNotizie;
	if (FFileHelper::LoadFileToString(TestoNotizie, *FileNotizie))
	{
		Stato.Notizia = ValdorsoStatoMondo::NotiziaDaFile(TestoNotizie);
	}
	Stato.Aggiornato = Adesso.ToIso8601();
	Ultimo = Stato;
	*JsonPronto = ValdorsoStatoMondo::InJson(Stato);

	// Una copia su disco (la può leggere anche lo staff o un programma che la pubblica sul sito).
	if (Mondo->IsGameWorld())
	{
		const FString File = FPaths::ProjectSavedDir() / TEXT("Server") / TEXT("StatoMondo.json");
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		FFileHelper::SaveStringToFile(*JsonPronto, *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}
}

void AValdorsoStatoMondo::ApriPagina()
{
	if (Router.IsValid())
	{
		return;
	}
	FHttpServerModule& Modulo = FHttpServerModule::Get();
	Router = Modulo.GetHttpRouter(static_cast<uint32>(FMath::Clamp(PortaStato, 1, 65535)), /*bFailOnBindFailure*/ true);
	if (!Router.IsValid())
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Stato del mondo: non riesco ad aprire la porta %d (è già usata?)"), PortaStato);
		return;
	}
	// La pagina tiene una copia del puntatore al JSON: se risponde mentre l'attore sparisce, non tocca memoria morta.
	TSharedPtr<FString, ESPMode::ThreadSafe> Json = JsonPronto;
	Maniglia = Router->BindRoute(FHttpPath(TEXT("/stato")), EHttpServerRequestVerbs::VERB_GET,
		FHttpRequestHandler::CreateLambda([Json](const FHttpServerRequest& Richiesta, const FHttpResultCallback& Fatto)
		{
			TUniquePtr<FHttpServerResponse> Risposta = FHttpServerResponse::Create(Json.IsValid() ? *Json : FString(TEXT("{}")), TEXT("application/json"));
			// il launcher e il sito possono leggerla anche da un'altra pagina
			Risposta->Headers.Add(TEXT("Access-Control-Allow-Origin"), { TEXT("*") });
			Risposta->Headers.Add(TEXT("Cache-Control"), { TEXT("no-store") });
			Fatto(MoveTemp(Risposta));
			return true;
		}));
	if (!Maniglia.IsValid())
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Stato del mondo: la pagina /stato è già legata sulla porta %d"), PortaStato);
		return;
	}
	// (30/11) La cassetta delle segnalazioni dei crash: il launcher ci manda un JSON piccolo con POST.
	TSharedRef<FValdorsoCassettaCrash, ESPMode::ThreadSafe> Cassetta = MakeShared<FValdorsoCassettaCrash, ESPMode::ThreadSafe>();
	ManigliaSegnalazione = Router->BindRoute(FHttpPath(TEXT("/segnalazione")), EHttpServerRequestVerbs::VERB_POST,
		FHttpRequestHandler::CreateLambda([Cassetta](const FHttpServerRequest& Richiesta, const FHttpResultCallback& Fatto)
		{
			Fatto(RiceviSegnalazione(Richiesta, *Cassetta));
			return true;
		}));
	if (!ManigliaSegnalazione.IsValid())
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Stato del mondo: la pagina /segnalazione non si apre sulla porta %d"), PortaStato);
	}
	// (01/12) Il diario della serata: sola lettura, come /stato.
	TSharedPtr<FString, ESPMode::ThreadSafe> Diario = JsonDiario;
	ManigliaDiario = Router->BindRoute(FHttpPath(TEXT("/diario")), EHttpServerRequestVerbs::VERB_GET,
		FHttpRequestHandler::CreateLambda([Diario](const FHttpServerRequest& Richiesta, const FHttpResultCallback& Fatto)
		{
			TUniquePtr<FHttpServerResponse> Risposta = FHttpServerResponse::Create(Diario.IsValid() && !Diario->IsEmpty() ? *Diario : FString(TEXT("{}")), TEXT("application/json"));
			Risposta->Headers.Add(TEXT("Access-Control-Allow-Origin"), { TEXT("*") });
			Risposta->Headers.Add(TEXT("Cache-Control"), { TEXT("no-store") });
			Fatto(MoveTemp(Risposta));
			return true;
		}));
	if (!ManigliaDiario.IsValid())
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Stato del mondo: la pagina /diario non si apre sulla porta %d"), PortaStato);
	}
	Modulo.StartAllListeners();
	UE_LOG(LogValdorso, Log, TEXT("[Valdorso] Stato del mondo: pagina aperta su http://<questo PC>:%d/stato (e /diario; /segnalazione per i crash, in %s)"),
		PortaStato, *ValdorsoStatoMondo::CartellaSegnalazioni());
}

void AValdorsoStatoMondo::ChiudiPagina()
{
	if (Router.IsValid() && ManigliaDiario.IsValid())
	{
		Router->UnbindRoute(ManigliaDiario);
	}
	ManigliaDiario.Reset();
	if (Router.IsValid() && ManigliaSegnalazione.IsValid())
	{
		Router->UnbindRoute(ManigliaSegnalazione);
	}
	ManigliaSegnalazione.Reset();
	if (Router.IsValid() && Maniglia.IsValid())
	{
		Router->UnbindRoute(Maniglia);
	}
	Maniglia.Reset();
	Router.Reset();
}

#undef LOCTEXT_NAMESPACE
