// Valdorso - La Loggia degli artigiani (v0.2.9 voce 8, 10/12/2026). Scritto da Claude. Vedi ValdorsoLoggia.h.

#include "ValdorsoLoggia.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoZaino.h"
#include "ValdorsoZainoDati.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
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
		// (17/12, v0.2.9 voce 10)
		Righe.Add(TEXT("Un Maestro prende a bottega fino a tre allievi della sua Arte: si fa al Libro, tutti e due li' davanti, e l'allievo deve accettare. A bottega si cresce piu' in fretta, il doppio lavorando vicino al maestro; da lavorante si ha imparato. Ogni allievo che sale da' fama al maestro."));
		Righe.Add(TEXT("Accolgono gia': i fabbri (la fucina di Marta), gli armaioli (il banco di Ansaldo) e i falegnami. I conciatori, i cuochi e gli erboristi aspettano i loro capolavori."));
		// (29/12, v0.2.10 voce 7)
		Righe.Add(TEXT("Scrivani e corrieri, alla posta di Gemma: al posto del capolavoro contano le opere. Lavorante: 10 opere; Maestro: 40. Per gli scrivani le lettere in bella grafia mandate ad altri e gli accordi registrati; per i corrieri le lettere consegnate a mano."));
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

	// --- (17/12, v0.2.9 voce 10) A bottega ---

	int32 AllieviDi(const FValdorsoBotteghe& Registro, const FString& Maestro, TArray<FString>* OutNomi)
	{
		int32 Quanti = 0;
		for (const FValdorsoABottega& Riga : Registro.Righe)
		{
			if (!Maestro.IsEmpty() && Riga.Maestro == Maestro)
			{
				++Quanti;
				if (OutNomi)
				{
					OutNomi->Add(Riga.Allievo);
				}
			}
		}
		return Quanti;
	}

	const FValdorsoABottega* MaestroDi(const FValdorsoBotteghe& Registro, const FString& Allievo)
	{
		if (Allievo.IsEmpty())
		{
			return nullptr;
		}
		return Registro.Righe.FindByPredicate([&Allievo](const FValdorsoABottega& Riga) { return Riga.Allievo == Allievo; });
	}

	bool Prendi(FValdorsoBotteghe& Registro, const FString& Maestro, const FString& Allievo, EValdorsoArte Arte)
	{
		if (Maestro.IsEmpty() || Allievo.IsEmpty() || Maestro == Allievo || MaestroDi(Registro, Allievo)
			|| AllieviDi(Registro, Maestro) >= ValdorsoArti::AllieviMassimi || static_cast<int32>(Arte) >= ValdorsoArti::NumeroArti)
		{
			return false;
		}
		FValdorsoABottega& Riga = Registro.Righe.AddDefaulted_GetRef();
		Riga.Maestro = Maestro;
		Riga.Allievo = Allievo;
		Riga.Arte = static_cast<uint8>(Arte);
		return true;
	}

	bool Chiudi(FValdorsoBotteghe& Registro, const FString& Allievo)
	{
		return !Allievo.IsEmpty() && Registro.Righe.RemoveAll([&Allievo](const FValdorsoABottega& Riga) { return Riga.Allievo == Allievo; }) > 0;
	}

	int32 ChiudiTutte(FValdorsoBotteghe& Registro, const FString& Maestro)
	{
		return Maestro.IsEmpty() ? 0 : Registro.Righe.RemoveAll([&Maestro](const FValdorsoABottega& Riga) { return Riga.Maestro == Maestro; });
	}

	int32 AggiungiFama(FValdorsoBotteghe& Registro, const FString& Maestro, int32 Quanta)
	{
		if (Maestro.IsEmpty())
		{
			return 0;
		}
		int32& Sua = Registro.Fama.FindOrAdd(Maestro);
		Sua = FMath::Max(0, Sua + Quanta);
		return Sua;
	}

	int32 FamaDi(const FValdorsoBotteghe& Registro, const FString& Maestro)
	{
		const int32* Sua = Registro.Fama.Find(Maestro);
		return Sua ? *Sua : 0;
	}

	FString BottegheInJson(const FValdorsoBotteghe& Registro)
	{
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (const FValdorsoABottega& Riga : Registro.Righe)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("maestro"), Riga.Maestro);
			Oggetto->SetStringField(TEXT("allievo"), Riga.Allievo);
			Oggetto->SetNumberField(TEXT("arte"), Riga.Arte);
			Righe.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		TArray<TSharedPtr<FJsonValue>> Fame;
		for (const TPair<FString, int32>& Coppia : Registro.Fama)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("maestro"), Coppia.Key);
			Oggetto->SetNumberField(TEXT("fama"), Coppia.Value);
			Fame.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		TSharedRef<FJsonObject> Tutto = MakeShared<FJsonObject>();
		Tutto->SetNumberField(TEXT("versione"), 1);
		Tutto->SetArrayField(TEXT("botteghe"), Righe);
		Tutto->SetArrayField(TEXT("fama"), Fame);
		FString Testo;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Testo);
		FJsonSerializer::Serialize(Tutto, Scrittore);
		return Testo;
	}

	FValdorsoBotteghe BottegheDaJson(const FString& Testo)
	{
		FValdorsoBotteghe Registro;
		TSharedPtr<FJsonObject> Tutto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		if (Testo.IsEmpty() || !FJsonSerializer::Deserialize(Lettore, Tutto) || !Tutto.IsValid())
		{
			return Registro;
		}
		const TArray<TSharedPtr<FJsonValue>>* Righe = nullptr;
		if (Tutto->TryGetArrayField(TEXT("botteghe"), Righe) && Righe)
		{
			for (const TSharedPtr<FJsonValue>& Valore : *Righe)
			{
				const TSharedPtr<FJsonObject>* Oggetto = nullptr;
				if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
				{
					continue;
				}
				FString Maestro, Allievo;
				int32 Arte = 0;
				(*Oggetto)->TryGetStringField(TEXT("maestro"), Maestro);
				(*Oggetto)->TryGetStringField(TEXT("allievo"), Allievo);
				(*Oggetto)->TryGetNumberField(TEXT("arte"), Arte);
				// le stesse regole di quando si scrive: niente righe doppie o storte
				Prendi(Registro, Maestro, Allievo, static_cast<EValdorsoArte>(FMath::Clamp(Arte, 0, ValdorsoArti::NumeroArti - 1)));
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Fame = nullptr;
		if (Tutto->TryGetArrayField(TEXT("fama"), Fame) && Fame)
		{
			for (const TSharedPtr<FJsonValue>& Valore : *Fame)
			{
				const TSharedPtr<FJsonObject>* Oggetto = nullptr;
				if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
				{
					continue;
				}
				FString Maestro;
				int32 Fama = 0;
				(*Oggetto)->TryGetStringField(TEXT("maestro"), Maestro);
				(*Oggetto)->TryGetNumberField(TEXT("fama"), Fama);
				if (!Maestro.IsEmpty() && Fama > 0)
				{
					Registro.Fama.Add(Maestro, Fama);
				}
			}
		}
		return Registro;
	}
}

namespace
{
	/** (17/12) Il registro delle botteghe in memoria, il file da cui viene (se il mondo cambia cartella si rilegge), e le
	 *  proposte in attesa. */
	FValdorsoBotteghe LoggiaRegistroBotteghe;
	FString LoggiaRegistroFile;
	bool bLoggiaRegistroLetto = false;

	struct FLoggiaProposta
	{
		FString Maestro;
		uint8 Arte = 0;
		double Fino = 0.0;
	};
	TMap<FString, FLoggiaProposta> LoggiaProposte;

	FString LoggiaFileBotteghe(const UWorld* Mondo)
	{
		const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo);
		const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
		return FPaths::ProjectSavedDir() / Cartella / TEXT("Botteghe.json");
	}
}

namespace ValdorsoLoggia
{
	FValdorsoBotteghe& Botteghe(const UWorld* Mondo)
	{
		const FString File = LoggiaFileBotteghe(Mondo);
		if (!bLoggiaRegistroLetto || File != LoggiaRegistroFile)
		{
			bLoggiaRegistroLetto = true;
			LoggiaRegistroFile = File;
			FString Testo;
			FFileHelper::LoadFileToString(Testo, *File);
			LoggiaRegistroBotteghe = BottegheDaJson(Testo);
			LoggiaProposte.Reset();
		}
		return LoggiaRegistroBotteghe;
	}

	void SalvaBotteghe(const UWorld* Mondo)
	{
		const FString File = LoggiaFileBotteghe(Mondo);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		if (!FFileHelper::SaveStringToFile(BottegheInJson(Botteghe(Mondo)), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Loggia: non riesco a scrivere il registro delle botteghe in %s"), *File);
		}
	}

	void Proponi(const FString& Allievo, const FString& Maestro, EValdorsoArte Arte, double Fino)
	{
		if (Allievo.IsEmpty() || Maestro.IsEmpty())
		{
			return;
		}
		FLoggiaProposta& Proposta = LoggiaProposte.FindOrAdd(Allievo);
		Proposta.Maestro = Maestro;
		Proposta.Arte = static_cast<uint8>(Arte);
		Proposta.Fino = Fino;
	}

	bool PropostaPer(const FString& Allievo, double Adesso, FString& OutMaestro, EValdorsoArte& OutArte)
	{
		const FLoggiaProposta* Proposta = LoggiaProposte.Find(Allievo);
		if (!Proposta || Adesso > Proposta->Fino)
		{
			return false;
		}
		OutMaestro = Proposta->Maestro;
		OutArte = static_cast<EValdorsoArte>(FMath::Min<uint8>(Proposta->Arte, static_cast<uint8>(ValdorsoArti::NumeroArti - 1)));
		return true;
	}

	void TogliProposta(const FString& Allievo)
	{
		LoggiaProposte.Remove(Allievo);
	}

	FString RigaRegistro(const FValdorsoZaino& Zaino, const FString& Nome, const FValdorsoBotteghe& Registro)
	{
		FString Riga = MarchioDi(Zaino, Nome);
		EValdorsoArte Arte = EValdorsoArte::Fabbri;
		if (!Riga.IsEmpty() && ValdorsoArti::ArteDaMaestro(Zaino, Arte))
		{
			const int32 Allievi = AllieviDi(Registro, Nome);
			Riga += FString::Printf(TEXT(" - %d %s a bottega, fama di maestro %d"), Allievi, Allievi == 1 ? TEXT("allievo") : TEXT("allievi"), FamaDi(Registro, Nome));
		}
		return Riga;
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
