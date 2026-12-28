// Valdorso - Le lettere e la posta (v0.2.10 voce 1, 17/12/2026). Scritto da Claude. Vedi ValdorsoPosta.h.

#include "ValdorsoPosta.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoMonete.h"
#include "ValdorsoPNG.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"

#define LOCTEXT_NAMESPACE "ValdorsoPosta"

namespace
{
	bool PostaStessoNome(const FString& Uno, const FString& Altro)
	{
		return !Uno.IsEmpty() && Uno.TrimStartAndEnd().Equals(Altro.TrimStartAndEnd(), ESearchCase::IgnoreCase);
	}
}

namespace ValdorsoPosta
{
	FString Pulisci(const FString& Testo)
	{
		FString Fuori;
		Fuori.Reserve(FMath::Min(Testo.Len(), LunghezzaMassima) + 1);
		int32 Righe = 1;
		for (int32 i = 0; i < Testo.Len() && Fuori.Len() < LunghezzaMassima; ++i)
		{
			TCHAR C = Testo[i];
			if (C == TEXT('\r'))
			{
				// "\r\n" e "\r" diventano un a capo solo
				if (i + 1 < Testo.Len() && Testo[i + 1] == TEXT('\n'))
				{
					continue;
				}
				C = TEXT('\n');
			}
			if (C == TEXT('\t'))
			{
				C = TEXT(' ');
			}
			if (C == TEXT('\n'))
			{
				if (Righe >= RigheMassime)
				{
					C = TEXT(' ');
				}
				else
				{
					++Righe;
				}
			}
			else if (C < 32 || C == 127)
			{
				continue;  // gli altri caratteri di controllo non si scrivono
			}
			Fuori.AppendChar(C);
		}
		return Fuori.TrimStartAndEnd();
	}

	FText PercheNo(const FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo,
		bool bDestinatarioEsiste, int64 Adesso)
	{
		if (Da.IsEmpty())
		{
			return LOCTEXT("SenzaNome", "Senza un nome sulla tessera non si spedisce niente.");
		}
		if (A.TrimStartAndEnd().IsEmpty())
		{
			return LOCTEXT("SenzaDestinatario", "Scrivi a chi va la lettera: il nome come sulla sua tessera.");
		}
		if (Testo.IsEmpty())
		{
			return LOCTEXT("Vuota", "La lettera e' vuota.");
		}
		if (!bDestinatarioEsiste)
		{
			return FText::Format(LOCTEXT("NessunoCosi", "Nella valle nessuno si chiama {0}: scrivi il nome come sulla sua tessera."), FText::FromString(A.TrimStartAndEnd()));
		}
		if (InViaggioDa(Registro, Da, Adesso) >= InViaggioMassime)
		{
			return FText::Format(LOCTEXT("TroppeInViaggio", "Hai gia' {0} lettere per strada: aspetta che il corriere ne consegni qualcuna."), FText::AsNumber(InViaggioMassime));
		}
		if (Arrivate(Registro, A, Adesso).Num() + InViaggioPer(Registro, A, Adesso) >= CasellaMassima)
		{
			return FText::Format(LOCTEXT("CasellaPiena", "La casella di {0} da Gemma e' piena: deve prima buttare qualche lettera."), FText::FromString(A.TrimStartAndEnd()));
		}
		return FText::GetEmpty();
	}

	bool Scrivi(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso, FString& OutId)
	{
		const FString Pulito = Pulisci(Testo);
		if (Da.IsEmpty() || A.TrimStartAndEnd().IsEmpty() || Pulito.IsEmpty())
		{
			return false;
		}
		FValdorsoLettera& Nuova = Registro.Lettere.AddDefaulted_GetRef();
		Nuova.Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		Nuova.Da = Da;
		Nuova.A = A.TrimStartAndEnd();
		Nuova.Testo = Pulito;
		Nuova.ScrittaUtc = Adesso;
		Nuova.ArrivaUtc = Adesso + SecondiViaggio;
		Nuova.bAperta = false;
		OutId = Nuova.Id;
		return true;
	}

	TArray<int32> Arrivate(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		TArray<int32> Fuori;
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			if (L.ArrivaUtc <= Adesso && PostaStessoNome(L.A, Nome))
			{
				Fuori.Add(i);
			}
		}
		// dalla piu' nuova (a pari ora, l'ultima scritta)
		Fuori.Sort([&Registro](int32 Uno, int32 Altro)
		{
			const FValdorsoLettera& U = Registro.Lettere[Uno];
			const FValdorsoLettera& V = Registro.Lettere[Altro];
			return U.ArrivaUtc != V.ArrivaUtc ? U.ArrivaUtc > V.ArrivaUtc : Uno > Altro;
		});
		return Fuori;
	}

	int32 InViaggioPer(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		int32 Quante = 0;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			Quante += (L.ArrivaUtc > Adesso && PostaStessoNome(L.A, Nome)) ? 1 : 0;
		}
		return Quante;
	}

	int32 InViaggioDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		int32 Quante = 0;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			Quante += (L.ArrivaUtc > Adesso && PostaStessoNome(L.Da, Nome)) ? 1 : 0;
		}
		return Quante;
	}

	FValdorsoLettera* Sua(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		for (FValdorsoLettera& L : Registro.Lettere)
		{
			if (L.Id == Id)
			{
				return (L.ArrivaUtc <= Adesso && PostaStessoNome(L.A, Nome)) ? &L : nullptr;
			}
		}
		return nullptr;
	}

	bool Leggi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso, FValdorsoLetteraAperta& Out)
	{
		FValdorsoLettera* L = Sua(Registro, Id, Nome, Adesso);
		if (!L)
		{
			return false;
		}
		Out = FValdorsoLetteraAperta();
		Out.Id = L->Id;
		Out.Da = L->Da;
		Out.A = L->A;
		Out.Testo = L->Testo;
		Out.Quando = Quando(L->ScrittaUtc, Adesso);
		Out.bSigilloRottoAdesso = !L->bAperta;
		L->bAperta = true;
		return true;
	}

	bool Butta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso)
	{
		for (int32 i = 0; i < Registro.Lettere.Num(); ++i)
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			if (L.Id == Id)
			{
				if (L.ArrivaUtc > Adesso || !PostaStessoNome(L.A, Nome))
				{
					return false;
				}
				Registro.Lettere.RemoveAt(i);
				return true;
			}
		}
		return false;
	}

	FValdorsoPostaVista Vista(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso)
	{
		FValdorsoPostaVista Fuori;
		Fuori.Nome = Nome;
		for (const int32 i : Arrivate(Registro, Nome, Adesso))
		{
			const FValdorsoLettera& L = Registro.Lettere[i];
			FValdorsoLetteraVista& Riga = Fuori.Lettere.AddDefaulted_GetRef();
			Riga.Id = L.Id;
			Riga.Da = L.Da;
			Riga.Quando = Quando(L.ArrivaUtc, Adesso);
			Riga.bAperta = L.bAperta;
		}
		Fuori.InViaggioPerTe = InViaggioPer(Registro, Nome, Adesso);
		Fuori.InViaggioTue = InViaggioDa(Registro, Nome, Adesso);
		Fuori.Prezzo = ValdorsoMonete::Testo(0, PrezzoGhiande);
		return Fuori;
	}

	FString Quando(int64 Allora, int64 Adesso)
	{
		const int64 Secondi = FMath::Max<int64>(0, Adesso - Allora);
		if (Secondi < 120)
		{
			return TEXT("poco fa");
		}
		if (Secondi < 3600)
		{
			return FString::Printf(TEXT("%lld minuti fa"), Secondi / 60);
		}
		if (Secondi < 7200)
		{
			return TEXT("un'ora fa");
		}
		if (Secondi < 86400)
		{
			return FString::Printf(TEXT("%lld ore fa"), Secondi / 3600);
		}
		if (Secondi < 172800)
		{
			return TEXT("ieri");
		}
		return FString::Printf(TEXT("%lld giorni fa"), Secondi / 86400);
	}

	FString RegistroInJson(const FValdorsoPostaRegistro& Registro)
	{
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (const FValdorsoLettera& L : Registro.Lettere)
		{
			TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
			Oggetto->SetStringField(TEXT("id"), L.Id);
			Oggetto->SetStringField(TEXT("da"), L.Da);
			Oggetto->SetStringField(TEXT("a"), L.A);
			Oggetto->SetStringField(TEXT("testo"), L.Testo);
			// i secondi come testo: un double non perde niente fino al 2255, ma cosi' si legge meglio
			Oggetto->SetStringField(TEXT("scritta"), LexToString(L.ScrittaUtc));
			Oggetto->SetStringField(TEXT("arriva"), LexToString(L.ArrivaUtc));
			Oggetto->SetBoolField(TEXT("aperta"), L.bAperta);
			Righe.Add(MakeShared<FJsonValueObject>(Oggetto));
		}
		TSharedRef<FJsonObject> Tutto = MakeShared<FJsonObject>();
		Tutto->SetNumberField(TEXT("versione"), 1);
		Tutto->SetArrayField(TEXT("lettere"), Righe);
		FString Testo;
		const TSharedRef<TJsonWriter<>> Scrittore = TJsonWriterFactory<>::Create(&Testo);
		FJsonSerializer::Serialize(Tutto, Scrittore);
		return Testo;
	}

	FValdorsoPostaRegistro RegistroDaJson(const FString& Testo)
	{
		FValdorsoPostaRegistro Registro;
		TSharedPtr<FJsonObject> Tutto;
		const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Testo);
		if (Testo.IsEmpty() || !FJsonSerializer::Deserialize(Lettore, Tutto) || !Tutto.IsValid())
		{
			return Registro;
		}
		const TArray<TSharedPtr<FJsonValue>>* Righe = nullptr;
		if (!Tutto->TryGetArrayField(TEXT("lettere"), Righe) || !Righe)
		{
			return Registro;
		}
		for (const TSharedPtr<FJsonValue>& Valore : *Righe)
		{
			const TSharedPtr<FJsonObject>* Oggetto = nullptr;
			if (!Valore.IsValid() || !Valore->TryGetObject(Oggetto) || !Oggetto || !Oggetto->IsValid())
			{
				continue;
			}
			FValdorsoLettera L;
			FString Scritta, Arriva;
			(*Oggetto)->TryGetStringField(TEXT("id"), L.Id);
			(*Oggetto)->TryGetStringField(TEXT("da"), L.Da);
			(*Oggetto)->TryGetStringField(TEXT("a"), L.A);
			(*Oggetto)->TryGetStringField(TEXT("testo"), L.Testo);
			(*Oggetto)->TryGetStringField(TEXT("scritta"), Scritta);
			(*Oggetto)->TryGetStringField(TEXT("arriva"), Arriva);
			(*Oggetto)->TryGetBoolField(TEXT("aperta"), L.bAperta);
			LexFromString(L.ScrittaUtc, *Scritta);
			LexFromString(L.ArrivaUtc, *Arriva);
			// le stesse regole di quando si scrive: niente righe storte
			L.Testo = Pulisci(L.Testo);
			if (L.Id.IsEmpty() || L.Da.IsEmpty() || L.A.IsEmpty() || L.Testo.IsEmpty())
			{
				continue;
			}
			Registro.Lettere.Add(MoveTemp(L));
		}
		return Registro;
	}
}

namespace
{
	/** Il registro della posta in memoria, e il file da cui viene (se il mondo cambia cartella si rilegge). */
	FValdorsoPostaRegistro PostaRegistro;
	FString PostaRegistroFile;
	bool bPostaRegistroLetto = false;

	FString PostaFile(const UWorld* Mondo)
	{
		const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(Mondo);
		const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
		return FPaths::ProjectSavedDir() / Cartella / TEXT("Posta.json");
	}
}

namespace ValdorsoPosta
{
	FValdorsoPostaRegistro& Registro(const UWorld* Mondo)
	{
		const FString File = PostaFile(Mondo);
		if (!bPostaRegistroLetto || File != PostaRegistroFile)
		{
			bPostaRegistroLetto = true;
			PostaRegistroFile = File;
			FString Testo;
			FFileHelper::LoadFileToString(Testo, *File);
			PostaRegistro = RegistroDaJson(Testo);
		}
		return PostaRegistro;
	}

	void Salva(const UWorld* Mondo)
	{
		const FString File = PostaFile(Mondo);
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(File), true);
		if (!FFileHelper::SaveStringToFile(RegistroInJson(Registro(Mondo)), *File, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Posta: non riesco a scrivere il registro della posta in %s"), *File);
		}
	}

	bool AllaPosta(const APawn* Chi)
	{
		UWorld* Mondo = Chi ? Chi->GetWorld() : nullptr;
		if (!Mondo)
		{
			return false;
		}
		const FName Dialogo(DialogoPosta);
		bool bGemmaC = false;
		for (TActorIterator<AValdorsoPNG> It(Mondo); It; ++It)
		{
			if (!*It || It->Dialogo != Dialogo || It->Via())
			{
				continue;
			}
			bGemmaC = true;
			if (FVector::Dist(It->GetActorLocation(), Chi->GetActorLocation()) <= RaggioPosta)
			{
				return true;
			}
		}
		// in una mappa di prova senza Gemma la posta vale dappertutto
		return !bGemmaC && Mondo->IsPlayInEditor();
	}
}

#undef LOCTEXT_NAMESPACE
