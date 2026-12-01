// Valdorso - Il diario della serata (vedi il .h). Scritto da Claude l'01/12/2026.
// Unity build: le cose del namespace anonimo cominciano con Diario.

#include "ValdorsoDiario.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/Archive.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	constexpr int64 DiarioMassimoByte = 2 * 1024 * 1024;
	constexpr int32 DiarioMassimoLettere = 200;

	/** Una voce per colono, nell'ordine in cui compaiono (cosi' il diario e' sempre uguale a parita' di registro). */
	struct FDiarioPerColono
	{
		TArray<FString> Chi;
		TArray<TArray<FString>> Cose;

		TArray<FString>& Di(const FString& Nome)
		{
			int32 I = Chi.IndexOfByKey(Nome);
			if (I == INDEX_NONE)
			{
				I = Chi.Add(Nome);
				Cose.AddDefaulted();
			}
			return Cose[I];
		}
	};

	/** Il pezzo di Testo tra Prima e Dopo (Dopo cercato dalla fine); vuoto se non c'e'. */
	FString DiarioTra(const FString& Testo, const FString& Prima, const FString& Dopo)
	{
		const int32 Da = Testo.Find(Prima, ESearchCase::CaseSensitive);
		if (Da == INDEX_NONE)
		{
			return FString();
		}
		const int32 Inizio = Da + Prima.Len();
		const int32 Fine = Dopo.IsEmpty() ? Testo.Len() : Testo.Find(Dopo, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
		if (Fine == INDEX_NONE || Fine <= Inizio)
		{
			return FString();
		}
		return Testo.Mid(Inizio, Fine - Inizio).TrimStartAndEnd();
	}

	void DiarioAggiungi(TArray<FString>& Righe, const FString& Riga)
	{
		if (Righe.Num() < ValdorsoDiario::MassimoRighe && !Riga.IsEmpty())
		{
			Righe.Add(Riga.Left(DiarioMassimoLettere));
		}
	}

	TSharedRef<FJsonObject> DiarioOggetto(const FValdorsoDiarioGiorno& Giorno)
	{
		TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
		Oggetto->SetStringField(TEXT("giorno"), Giorno.Giorno);
		Oggetto->SetNumberField(TEXT("coloni"), Giorno.Coloni);
		TArray<TSharedPtr<FJsonValue>> Righe;
		for (const FString& Riga : Giorno.Righe)
		{
			Righe.Add(MakeShared<FJsonValueString>(Riga));
		}
		Oggetto->SetArrayField(TEXT("righe"), Righe);
		return Oggetto;
	}
}

namespace ValdorsoDiario
{
	bool NomeDiColono(const FString& Nome)
	{
		if (Nome.IsEmpty() || Nome.Len() > 24)
		{
			return false;
		}
		int32 Dove = INDEX_NONE;
		// gli attori del mondo si chiamano "ValdorsoPNG_UAID_...", "BP_ThirdPersonPlayerController_C_1"
		return !Nome.FindChar(TEXT('_'), Dove);
	}

	FString Elenco(const TArray<FString>& Nomi, int32 Massimo)
	{
		const int32 N = Nomi.Num();
		if (N == 0)
		{
			return FString();
		}
		if (N == 1)
		{
			return Nomi[0];
		}
		Massimo = FMath::Max(2, Massimo);
		if (N > Massimo)
		{
			TArray<FString> Primi(Nomi.GetData(), Massimo - 1);
			return FString::Printf(TEXT("%s e altri %d"), *FString::Join(Primi, TEXT(", ")), N - (Massimo - 1));
		}
		TArray<FString> Primi(Nomi.GetData(), N - 1);
		return FString::Printf(TEXT("%s e %s"), *FString::Join(Primi, TEXT(", ")), *Nomi[N - 1]);
	}

	FValdorsoDiarioGiorno Componi(const FString& RegistroDelGiorno, const FString& Giorno)
	{
		FValdorsoDiarioGiorno Diario;
		Diario.Giorno = Giorno;

		TArray<FString> Entrati;
		TArray<FString> Arrivi;
		TArray<FString> Cittadini;
		TArray<FString> Arruolati;
		TArray<FString> Segni;
		TArray<FString> Gradi;
		TArray<FString> Storie;
		FDiarioPerColono Incarichi;
		FDiarioPerColono Luoghi;
		FDiarioPerColono Crescite;
		TArray<FString> Cacciatori;
		TArray<int32> Prede;
		int32 Scheletri = 0;
		int32 Rinascite = 0;
		int32 Multe = 0;
		int32 Arresti = 0;
		int32 Corruzioni = 0;
		bool bFranaAperta = false;

		TArray<FString> Linee;
		RegistroDelGiorno.ParseIntoArrayLines(Linee, true);
		for (const FString& Linea : Linee)
		{
			TSharedPtr<FJsonObject> Evento;
			const TSharedRef<TJsonReader<TCHAR>> Lettore = TJsonReaderFactory<TCHAR>::Create(Linea);
			if (!FJsonSerializer::Deserialize(Lettore, Evento) || !Evento.IsValid())
			{
				continue;
			}
			++Diario.Eventi;
			FString Tipo;
			FString Chi;
			FString Dettagli;
			Evento->TryGetStringField(TEXT("tipo"), Tipo);
			Evento->TryGetStringField(TEXT("chi"), Chi);
			Evento->TryGetStringField(TEXT("dettagli"), Dettagli);
			const bool bColono = NomeDiColono(Chi);

			// --- senza nome: si contano soltanto
			if (Tipo == TEXT("Rinascita"))
			{
				++Rinascite;
				continue;
			}
			if (Tipo == TEXT("Multa"))
			{
				++Multe;
				continue;
			}
			if (Tipo == TEXT("Arresto"))
			{
				++Arresti;
				continue;
			}
			if (Tipo == TEXT("Corruzione"))
			{
				++Corruzioni;
				continue;
			}
			if (Tipo == TEXT("Scheletro"))
			{
				++Scheletri;
				continue;
			}
			if (Tipo == TEXT("Grotta"))
			{
				if (Dettagli.Contains(TEXT("aperta")))
				{
					bFranaAperta = true;
				}
				else if (Dettagli.Contains(TEXT("chiusa")))
				{
					bFranaAperta = false;
				}
				continue;
			}
			if (!bColono)
			{
				continue;
			}

			// --- con il nome del personaggio: le cose belle o neutre
			if (Tipo == TEXT("Entra"))
			{
				Entrati.AddUnique(Chi);
			}
			else if (Tipo == TEXT("PrimaOra"))
			{
				Arrivi.AddUnique(Dettagli.IsEmpty() ? Chi : FString::Printf(TEXT("%s (%s)"), *Chi, *Dettagli.Left(60)));
			}
			else if (Tipo == TEXT("Cerimonia"))
			{
				Cittadini.AddUnique(Chi);
			}
			else if (Tipo == TEXT("Milizia"))
			{
				if (Dettagli.StartsWith(TEXT("arruolato")))
				{
					Arruolati.AddUnique(Chi);
				}
			}
			else if (Tipo == TEXT("Segno"))
			{
				Segni.AddUnique(Chi);
			}
			else if (Tipo == TEXT("Gilda"))
			{
				if (Dettagli.StartsWith(TEXT("compiuto il n.")))
				{
					// "compiuto il n. 3: Titolo (12 Lucio, 2 punti)"
					const FString Titolo = DiarioTra(Dettagli, TEXT(": "), TEXT(" ("));
					Incarichi.Di(Chi).AddUnique(Titolo.IsEmpty() ? FString(TEXT("un incarico")) : Titolo.Left(60));
				}
				else if (Dettagli.StartsWith(TEXT("grado da ")))
				{
					// "grado da Novizio a Apprendista, da Lucia (...)"
					const FString Nuovo = DiarioTra(Dettagli.Left(Dettagli.Find(TEXT(", da "))), TEXT(" a "), FString());
					if (!Nuovo.IsEmpty())
					{
						Gradi.Add(FString::Printf(TEXT("%s (%s)"), *Chi, *Nuovo.Left(30)));
					}
				}
			}
			else if (Tipo == TEXT("Animale"))
			{
				const int32 I = Cacciatori.AddUnique(Chi);
				if (!Prede.IsValidIndex(I))
				{
					Prede.SetNumZeroed(I + 1);
				}
				++Prede[I];
			}
			else if (Tipo == TEXT("ScopreLuogo"))
			{
				if (!Dettagli.IsEmpty())
				{
					Luoghi.Di(Chi).AddUnique(Dettagli.Left(50));
				}
			}
			else if (Tipo == TEXT("Crescere"))
			{
				if (!Dettagli.IsEmpty())
				{
					Crescite.Di(Chi).AddUnique(Dettagli.Left(60));
				}
			}
			else if (Tipo == TEXT("Storia"))
			{
				// "Battito: Titolo (rarita', finale 2)" oppure "Quelli che non tornarono: finita (...)"
				if (Dettagli.StartsWith(TEXT("Battito: ")))
				{
					const FString Titolo = DiarioTra(Dettagli, TEXT("Battito: "), TEXT(" ("));
					if (!Titolo.IsEmpty())
					{
						Storie.AddUnique(FString::Printf(TEXT("%s («%s»)"), *Chi, *Titolo.Left(50)));
					}
				}
				else if (Dettagli.Contains(TEXT(": finita")))
				{
					Storie.AddUnique(FString::Printf(TEXT("%s («%s»)"), *Chi, *Dettagli.Left(Dettagli.Find(TEXT(": finita"))).Left(50)));
				}
			}
			// tutto il resto (Chat, Dialogo, Staff, porte, sedie, colpi, segnalazioni...) nel diario non entra
		}

		Diario.Coloni = Entrati.Num();
		TArray<FString>& R = Diario.Righe;
		if (Entrati.Num() == 0)
		{
			DiarioAggiungi(R, TEXT("Una giornata quieta: nessun colono è passato dalla valle."));
		}
		else if (Entrati.Num() == 1)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Nella valle c'era %s."), *Entrati[0]));
		}
		else
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Nella valle c'erano %s."), *Elenco(Entrati)));
		}
		if (Arrivi.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("%s: %s."), Arrivi.Num() == 1 ? TEXT("Un colono nuovo") : TEXT("Coloni nuovi"), *Elenco(Arrivi, 4)));
		}
		if (Cittadini.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Dopo un anno e un giorno, cittadinanza di Valdorso per %s."), *Elenco(Cittadini)));
		}
		for (int32 I = 0; I < Incarichi.Chi.Num(); ++I)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Alla Gilda, %s ha compiuto: %s."), *Incarichi.Chi[I], *Elenco(Incarichi.Cose[I], 3)));
		}
		if (Gradi.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Nuovo grado alla Gilda per %s."), *Elenco(Gradi, 4)));
		}
		if (Arruolati.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("La milizia ha una recluta in più: %s."), *Elenco(Arruolati)));
		}
		if (Cacciatori.Num() > 0)
		{
			TArray<FString> Voci;
			for (int32 I = 0; I < Cacciatori.Num(); ++I)
			{
				Voci.Add(FString::Printf(TEXT("%s (%d)"), *Cacciatori[I], Prede[I]));
			}
			DiarioAggiungi(R, FString::Printf(TEXT("A caccia: %s."), *Elenco(Voci, 5)));
		}
		if (Scheletri > 0)
		{
			DiarioAggiungi(R, Scheletri == 1 ? FString(TEXT("Nelle rovine uno scheletro è tornato polvere."))
				: FString::Printf(TEXT("Nelle rovine %d scheletri sono tornati polvere."), Scheletri));
		}
		if (Storie.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Una storia arrivata alla fine: %s."), *Elenco(Storie, 3)));
		}
		for (int32 I = 0; I < Luoghi.Chi.Num(); ++I)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("%s ha scoperto: %s."), *Luoghi.Chi[I], *Elenco(Luoghi.Cose[I], 4)));
		}
		for (int32 I = 0; I < Crescite.Chi.Num(); ++I)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("%s cresce: %s."), *Crescite.Chi[I], *Elenco(Crescite.Cose[I], 3)));
		}
		if (Segni.Num() > 0)
		{
			DiarioAggiungi(R, FString::Printf(TEXT("Sulla pietra dei segni c'è un segno nuovo: quello di %s."), *Elenco(Segni)));
		}
		if (bFranaAperta)
		{
			DiarioAggiungi(R, TEXT("La frana del nord è aperta."));
		}
		// --- senza nomi
		if (Rinascite > 0)
		{
			DiarioAggiungi(R, Rinascite == 1 ? FString(TEXT("Qualcuno è tornato dal Tempio del Cuore."))
				: FString::Printf(TEXT("%d volte qualcuno è tornato dal Tempio del Cuore."), Rinascite));
		}
		if (Multe + Arresti > 0)
		{
			DiarioAggiungi(R, TEXT("Le guardie hanno avuto da fare."));
		}
		if (Corruzioni > 0)
		{
			DiarioAggiungi(R, TEXT("Si dice che qualcuno abbia provato a comprare una guardia."));
		}
		return Diario;
	}

	FString InJson(const FValdorsoDiarioGiorno& Oggi, const FValdorsoDiarioGiorno& Ieri, const FString& Aggiornato)
	{
		TSharedRef<FJsonObject> Oggetto = MakeShared<FJsonObject>();
		Oggetto->SetStringField(TEXT("gioco"), TEXT("Valdorso"));
		Oggetto->SetStringField(TEXT("aggiornato"), Aggiornato);
		Oggetto->SetObjectField(TEXT("oggi"), DiarioOggetto(Oggi));
		Oggetto->SetObjectField(TEXT("ieri"), DiarioOggetto(Ieri));
		FString Testo;
		const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Scrittore = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Testo);
		FJsonSerializer::Serialize(Oggetto, Scrittore);
		return Testo;
	}

	FString FileEventi(const FDateTime& Giorno)
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Server") / TEXT("Eventi")
			/ FString::Printf(TEXT("Eventi_%s.jsonl"), *Giorno.ToString(TEXT("%Y-%m-%d"))));
	}

	FString CartellaDiari()
	{
		return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Server") / TEXT("Diario"));
	}

	FValdorsoDiarioGiorno DelGiorno(const FDateTime& Giorno)
	{
		const FString Nome = Giorno.ToString(TEXT("%Y-%m-%d"));
		FString Testo;
		TUniquePtr<FArchive> Lettore(IFileManager::Get().CreateFileReader(*FileEventi(Giorno), FILEREAD_AllowWrite | FILEREAD_Silent));
		if (Lettore)
		{
			const int64 Tutto = Lettore->TotalSize();
			const int64 Da = FMath::Max<int64>(0, Tutto - DiarioMassimoByte);
			TArray<uint8> Byte;
			Byte.SetNumUninitialized(static_cast<int32>(Tutto - Da));
			Lettore->Seek(Da);
			Lettore->Serialize(Byte.GetData(), Byte.Num());
			Lettore->Close();
			if (Byte.Num() > 0)
			{
				const FUTF8ToTCHAR Convertito(reinterpret_cast<const ANSICHAR*>(Byte.GetData()), Byte.Num());
				Testo = FString(Convertito.Length(), Convertito.Get());
			}
		}
		return Componi(Testo, Nome);
	}
}
