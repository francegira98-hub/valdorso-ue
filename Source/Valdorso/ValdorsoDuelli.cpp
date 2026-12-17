// Valdorso - I duelli e il torneo della settimana (v0.2.9 voce 3, 08/12/2026). Scritto da Claude. Vedi ValdorsoDuelli.h.

#include "ValdorsoDuelli.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoAttributeSet.h"
#include "ValdorsoGilda.h"
#include "ValdorsoGildaDati.h"
#include "ValdorsoPericoli.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoPNG.h"
#include "ValdorsoRegistroEventi.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString DuelliNome(const APlayerController* Chi)
	{
		return Chi && Chi->PlayerState ? Chi->PlayerState->GetPlayerName() : FString();
	}

	void DuelliAvviso(APlayerController* Chi, const FString& Testo, float Secondi = 4.f)
	{
		if (AValdorsoPlayerController* Giocatore = Cast<AValdorsoPlayerController>(Chi))
		{
			Giocatore->ClientAvviso(FText::FromString(Testo), Secondi, 0.f);
		}
	}

	/** Dov'e' Livia (falso se nel livello non c'e'). */
	bool DuelliLivia(UWorld* Mondo, FVector& OutDove)
	{
		for (TActorIterator<AValdorsoPNG> It(Mondo); It; ++It)
		{
			if (It->Dialogo == FName(TEXT("Livia")))
			{
				OutDove = It->GetActorLocation();
				return true;
			}
		}
		return false;
	}

	/** (17/12) Dov'e' il mezzo del recinto dei duelli (falso se nel livello non c'e'). */
	bool DuelliRecinto(UWorld* Mondo, FVector& OutDove)
	{
		const FName Etichetta(ValdorsoDuelli::EtichettaRecinto);
		for (TActorIterator<AActor> It(Mondo); It; ++It)
		{
			if (It->ActorHasTag(Etichetta))
			{
				OutDove = It->GetActorLocation();
				return true;
			}
		}
		return false;
	}

	bool DuelliCaduto(const APawn* Corpo)
	{
		const UValdorsoPericoliComponent* Pericoli = UValdorsoPericoliComponent::Di(Corpo);
		return Pericoli && Pericoli->Caduto();
	}

	void DuelliRistora(APawn* Corpo, float Quanto)
	{
		UAbilitySystemComponent* Abilita = Corpo ? UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Corpo) : nullptr;
		const FGameplayAttribute Salute = UValdorsoAttributeSet::GetSaluteAttribute();
		if (Abilita && Abilita->HasAttributeSetForAttribute(Salute))
		{
			const float Tetto = Abilita->GetNumericAttribute(UValdorsoAttributeSet::GetSaluteMaxAttribute());
			Abilita->SetNumericAttributeBase(Salute, FMath::Clamp(Abilita->GetNumericAttributeBase(Salute) + Quanto, 0.f, Tetto));
		}
	}
}

namespace ValdorsoDuelli
{
	int32 Settimana(int64 Unix)
	{
		// il primo gennaio 1970 era un giovedi': tre giorni dopo il lunedi'
		const int64 Giorni = FMath::Max<int64>(0, Unix) / 86400;
		return static_cast<int32>((Giorni + 3) / 7);
	}

	TArray<FValdorsoDuellante> InOrdine(const FValdorsoTorneoSalvato& Torneo)
	{
		TArray<FValdorsoDuellante> Lista = Torneo.Classifica;
		Lista.Sort([](const FValdorsoDuellante& A, const FValdorsoDuellante& B)
		{
			if (A.Vinti != B.Vinti)
			{
				return A.Vinti > B.Vinti;
			}
			if (A.Persi != B.Persi)
			{
				return A.Persi < B.Persi;
			}
			return A.Nome < B.Nome;
		});
		return Lista;
	}

	bool CambiaSettimana(FValdorsoTorneoSalvato& Torneo, int64 Adesso)
	{
		const int32 Questa = Settimana(Adesso);
		if (Torneo.Settimana == Questa)
		{
			return false;
		}
		bool bCampione = false;
		if (Torneo.Settimana != 0)
		{
			const TArray<FValdorsoDuellante> Lista = InOrdine(Torneo);
			if (Lista.Num() > 0 && Lista[0].Vinti > 0)
			{
				Torneo.Campione = Lista[0].Nome;
				Torneo.VittorieCampione = Lista[0].Vinti;
				bCampione = true;
			}
			else
			{
				Torneo.Campione.Reset();
				Torneo.VittorieCampione = 0;
			}
		}
		Torneo.Settimana = Questa;
		Torneo.Classifica.Reset();
		return bCampione;
	}

	bool Registra(FValdorsoTorneoSalvato& Torneo, const FString& Vincitore, const FString& Perdente, int64 Adesso)
	{
		if (Vincitore.IsEmpty() || Perdente.IsEmpty() || Vincitore.Equals(Perdente, ESearchCase::IgnoreCase))
		{
			return false;
		}
		CambiaSettimana(Torneo, Adesso);
		const int32 Oggi = static_cast<int32>(FMath::Max<int64>(0, Adesso) / 86400);
		if (Torneo.Giorno != Oggi)
		{
			Torneo.Giorno = Oggi;
			Torneo.CoppieOggi.Reset();
		}
		const FString Coppia = Vincitore.ToLower() + TEXT(">") + Perdente.ToLower();
		if (Torneo.CoppieOggi.Contains(Coppia))
		{
			return false;
		}
		Torneo.CoppieOggi.Add(Coppia);
		auto Riga = [&Torneo](const FString& Nome) -> FValdorsoDuellante&
		{
			for (FValdorsoDuellante& D : Torneo.Classifica)
			{
				if (D.Nome.Equals(Nome, ESearchCase::IgnoreCase))
				{
					return D;
				}
			}
			FValdorsoDuellante& Nuovo = Torneo.Classifica.AddDefaulted_GetRef();
			Nuovo.Nome = Nome;
			return Nuovo;
		};
		// (uno alla volta: aggiungere una riga puo' spostare le altre)
		Riga(Vincitore).Vinti += 1;
		Riga(Perdente).Persi += 1;
		return true;
	}

	FString RigaClassifica(const FValdorsoTorneoSalvato& Torneo, int32 Quanti)
	{
		const TArray<FValdorsoDuellante> Lista = InOrdine(Torneo);
		FString Testo;
		if (Lista.IsEmpty())
		{
			Testo = TEXT("Questa settimana nessuno si e' ancora battuto.");
		}
		else
		{
			TArray<FString> Parti;
			for (int32 i = 0; i < Lista.Num() && i < Quanti; ++i)
			{
				Parti.Add(FString::Printf(TEXT("%d. %s (%d %s, %d %s)"), i + 1, *Lista[i].Nome, Lista[i].Vinti, Lista[i].Vinti == 1 ? TEXT("vinto") : TEXT("vinti"),
					Lista[i].Persi, Lista[i].Persi == 1 ? TEXT("perso") : TEXT("persi")));
			}
			Testo = TEXT("Il torneo di questa settimana: ") + FString::Join(Parti, TEXT(" · ")) + TEXT(".");
		}
		if (!Torneo.Campione.IsEmpty())
		{
			Testo += FString::Printf(TEXT(" Campione della settimana scorsa: %s."), *Torneo.Campione);
		}
		return Testo;
	}

	bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo)
	{
		if (!Chi || Evento != FName(EventoClassifica))
		{
			return false;
		}
		if (UValdorsoDuelliSubsystem* Duelli = UValdorsoDuelliSubsystem::Di(Chi))
		{
			DuelliAvviso(Chi, Duelli->Classifica(), 9.f);
		}
		return true;
	}
}

UValdorsoDuelliSubsystem* UValdorsoDuelliSubsystem::Di(const UObject* Contesto)
{
	UWorld* Mondo = Contesto ? Contesto->GetWorld() : nullptr;
	return Mondo ? Mondo->GetSubsystem<UValdorsoDuelliSubsystem>() : nullptr;
}

bool UValdorsoDuelliSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Mondo = Cast<UWorld>(Outer);
	return Mondo && (Mondo->WorldType == EWorldType::Game || Mondo->WorldType == EWorldType::PIE);
}

TStatId UValdorsoDuelliSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UValdorsoDuelliSubsystem, STATGROUP_Tickables);
}

bool UValdorsoDuelliSubsystem::Server() const
{
	const UWorld* Mondo = GetWorld();
	return Mondo && Mondo->GetNetMode() != NM_Client;
}

bool UValdorsoDuelliSubsystem::Impegnato(const APlayerController* Chi) const
{
	for (const FDuello& D : Duelli)
	{
		if (D.Uno.Get() == Chi || D.Due.Get() == Chi)
		{
			return true;
		}
	}
	return false;
}

bool UValdorsoDuelliSubsystem::InDuello(const AActor* Uno, const AActor* Due) const
{
	const APawn* CorpoUno = Cast<APawn>(Uno);
	const APawn* CorpoDue = Cast<APawn>(Due);
	const AController* A = CorpoUno ? CorpoUno->GetController() : nullptr;
	const AController* B = CorpoDue ? CorpoDue->GetController() : nullptr;
	if (!A || !B)
	{
		return false;
	}
	for (const FDuello& D : Duelli)
	{
		if (D.bPartito && ((D.Uno.Get() == A && D.Due.Get() == B) || (D.Uno.Get() == B && D.Due.Get() == A)))
		{
			return true;
		}
	}
	return false;
}

void UValdorsoDuelliSubsystem::Finito(AActor* Vincitore, AActor* Perdente)
{
	const APawn* CorpoV = Cast<APawn>(Vincitore);
	const APawn* CorpoP = Cast<APawn>(Perdente);
	APlayerController* V = CorpoV ? Cast<APlayerController>(CorpoV->GetController()) : nullptr;
	APlayerController* P = CorpoP ? Cast<APlayerController>(CorpoP->GetController()) : nullptr;
	for (int32 i = 0; i < Duelli.Num(); ++i)
	{
		const FDuello& D = Duelli[i];
		if (V && P && D.bPartito && ((D.Uno.Get() == V && D.Due.Get() == P) || (D.Uno.Get() == P && D.Due.Get() == V)))
		{
			Chiudi(i, V, P, TEXT("l'altro non ne aveva piu'"));
			return;
		}
	}
}

void UValdorsoDuelliSubsystem::Chiudi(int32 Indice, APlayerController* Vincitore, APlayerController* Perdente, const FString& Come)
{
	if (!Duelli.IsValidIndex(Indice))
	{
		return;
	}
	const FVector Centro = Duelli[Indice].Centro;
	APlayerController* Primo = Duelli[Indice].Uno.Get();
	APlayerController* Secondo = Duelli[Indice].Due.Get();
	Duelli.RemoveAt(Indice);
	UWorld* Mondo = GetWorld();
	const FString NomeV = DuelliNome(Vincitore);
	const FString NomeP = DuelliNome(Perdente);
	if (!Vincitore || !Perdente)
	{
		// pari (il tempo e' finito) o uno dei due non c'e' piu' e non si sa chi: nessuno vince
		for (APlayerController* Chi : { Primo, Secondo })
		{
			DuelliAvviso(Chi, FString::Printf(TEXT("Livia: «Basta cosi'.» Il duello finisce pari (%s)."), *Come));
		}
		return;
	}
	Carica();
	Settimana();
	const bool bConta = ValdorsoDuelli::Registra(Torneo, NomeV, NomeP, FDateTime::UtcNow().ToUnixTimestamp());
	Salva();
	if (APawn* Corpo = Perdente->GetPawn())
	{
		DuelliRistora(Corpo, ValdorsoDuelli::SaluteDopo);
	}
	if (APawn* Corpo = Vincitore->GetPawn())
	{
		ValdorsoRegistroEventi::Annota(TEXT("Duello"), Corpo, Perdente->GetPawn(), Corpo->GetActorLocation(),
			FString::Printf(TEXT("vince contro %s (%s)%s"), *NomeP, *Come, bConta ? TEXT("") : TEXT(", non conta per il torneo")));
	}
	const FString Annuncio = FString::Printf(TEXT("Livia: «Basta cosi'!» Il duello e' di %s, contro %s.%s"), *NomeV, *NomeP,
		bConta ? TEXT(" Vale per il torneo.") : TEXT(" Oggi contro di lui aveva gia' vinto: per il torneo non conta."));
	// lo sentono i due e chi sta a guardare intorno al campo
	if (Mondo)
	{
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Chi = It->Get();
			const APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
			if (Chi == Vincitore || Chi == Perdente || (Corpo && FVector::Dist(Corpo->GetActorLocation(), Centro) <= ValdorsoDuelli::RaggioArena))
			{
				DuelliAvviso(Chi, Annuncio, 6.f);
			}
		}
	}
}

void UValdorsoDuelliSubsystem::Settimana()
{
	// a settimana finita il campione va sulla bacheca del Balivo
	if (ValdorsoDuelli::CambiaSettimana(Torneo, FDateTime::UtcNow().ToUnixTimestamp()))
	{
		if (UValdorsoBacheche* Bacheche = UValdorsoBacheche::Di(this))
		{
			const FString Testo = FString::Printf(TEXT("Il campione dei duelli della settimana e' %s, con %d %s. Chi vuole il suo posto si presenti alla casermetta."),
				*Torneo.Campione, Torneo.VittorieCampione, Torneo.VittorieCampione == 1 ? TEXT("vittoria") : TEXT("vittorie"));
			ValdorsoGilda::Proclama(Bacheche->Dati(), Testo.Left(ValdorsoGilda::LettereProclama), TEXT("torneo"), false, UValdorsoBacheche::Adesso(),
				TEXT("La capitana Livia"));
			Bacheche->Segna();
		}
		Salva();
	}
}

FString UValdorsoDuelliSubsystem::Classifica()
{
	Carica();
	Settimana();
	return ValdorsoDuelli::RigaClassifica(Torneo);
}

bool UValdorsoDuelliSubsystem::Comando(APlayerController* Chi, const FString& Riga, FString& OutRisposta)
{
	FString Parola;
	FString Resto;
	if (!Riga.TrimStartAndEnd().Split(TEXT(" "), &Parola, &Resto))
	{
		Parola = Riga.TrimStartAndEnd();
	}
	Parola = Parola.ToLower();
	Resto = Resto.TrimStartAndEnd();
	const bool bSfida = Parola == TEXT("/sfida");
	const bool bAccetto = Parola == TEXT("/accetto");
	const bool bRifiuto = Parola == TEXT("/rifiuto");
	const bool bTorneo = Parola == TEXT("/torneo");
	if (!bSfida && !bAccetto && !bRifiuto && !bTorneo)
	{
		return false;
	}
	UWorld* Mondo = GetWorld();
	APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
	if (!Mondo || !Corpo || !Server())
	{
		OutRisposta = TEXT("Adesso non si puo'.");
		return true;
	}
	if (bTorneo)
	{
		OutRisposta = Classifica();
		return true;
	}
	const double Adesso = Mondo->GetTimeSeconds();
	FVector Livia = FVector::ZeroVector;
	bool bLivia = DuelliLivia(Mondo, Livia);
	// (17/12) se c'e' il recinto, il campo e' quello (Livia giudica da li' vicino)
	FVector Recinto = FVector::ZeroVector;
	const bool bRecinto = DuelliRecinto(Mondo, Recinto);
	if (bRecinto)
	{
		Livia = Recinto;
		bLivia = true;
	}
	auto AlCampo = [&Livia, bLivia](const APawn* Uno)
	{
		return bLivia && Uno && FVector::Dist(Uno->GetActorLocation(), Livia) <= ValdorsoDuelli::RaggioArena;
	};
	if (bSfida)
	{
		if (Resto.IsEmpty())
		{
			OutRisposta = TEXT("Scrivi /sfida e il nome di chi vuoi sfidare. Si duella davanti a Livia, alla casermetta.");
			return true;
		}
		if (!AlCampo(Corpo))
		{
			OutRisposta = TEXT("I duelli si fanno davanti alla capitana Livia, alla casermetta: avvicinati.");
			return true;
		}
		if (Impegnato(Chi) || DuelliCaduto(Corpo))
		{
			OutRisposta = TEXT("Adesso non puoi sfidare nessuno.");
			return true;
		}
		APlayerController* Altro = nullptr;
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* Uno = It->Get();
			if (Uno && Uno != Chi && DuelliNome(Uno).Equals(Resto, ESearchCase::IgnoreCase))
			{
				Altro = Uno;
				break;
			}
		}
		if (!Altro || !Altro->GetPawn())
		{
			OutRisposta = FString::Printf(TEXT("Qui non c'e' nessuno che si chiama %s."), *Resto);
			return true;
		}
		if (!AlCampo(Altro->GetPawn()) || Impegnato(Altro) || DuelliCaduto(Altro->GetPawn()))
		{
			OutRisposta = FString::Printf(TEXT("%s adesso non puo': dev'essere qui, davanti a Livia, e libero."), *DuelliNome(Altro));
			return true;
		}
		// una sfida sola per volta da ognuno (la nuova prende il posto della vecchia)
		Sfide.RemoveAll([Chi](const FSfida& S) { return S.Da.Get() == Chi; });
		FSfida Nuova;
		Nuova.Da = Chi;
		Nuova.A = Altro;
		Nuova.Scade = Adesso + ValdorsoDuelli::SecondiSfida;
		Sfide.Add(Nuova);
		DuelliAvviso(Altro, FString::Printf(TEXT("%s ti sfida a duello. Nessuno muore, nessuna colpa. Scrivi /accetto in chat (hai un minuto), o /rifiuto."),
			*DuelliNome(Chi)), 8.f);
		OutRisposta = FString::Printf(TEXT("Hai sfidato %s. Ha un minuto per accettare."), *DuelliNome(Altro));
		return true;
	}
	// /accetto e /rifiuto: la sfida piu' recente fatta a me
	int32 Quale = INDEX_NONE;
	for (int32 i = Sfide.Num() - 1; i >= 0; --i)
	{
		if (Sfide[i].A.Get() == Chi && Sfide[i].Da.IsValid() && Sfide[i].Scade >= Adesso)
		{
			Quale = i;
			break;
		}
	}
	if (Quale == INDEX_NONE)
	{
		OutRisposta = TEXT("Nessuno ti ha sfidato (o e' passato troppo tempo).");
		return true;
	}
	APlayerController* Sfidante = Sfide[Quale].Da.Get();
	Sfide.RemoveAt(Quale);
	if (bRifiuto)
	{
		DuelliAvviso(Sfidante, FString::Printf(TEXT("%s non accetta il duello."), *DuelliNome(Chi)));
		OutRisposta = TEXT("Hai rifiutato il duello.");
		return true;
	}
	if (!AlCampo(Corpo) || !AlCampo(Sfidante->GetPawn()) || Impegnato(Chi) || Impegnato(Sfidante) || DuelliCaduto(Corpo) || DuelliCaduto(Sfidante->GetPawn()))
	{
		OutRisposta = TEXT("Il duello non si puo' fare: dovete essere tutti e due qui, davanti a Livia, e liberi.");
		return true;
	}
	FDuello Nuovo;
	Nuovo.Uno = Sfidante;
	Nuovo.Due = Chi;
	Nuovo.Centro = Livia;
	Nuovo.Raggio = bRecinto ? ValdorsoDuelli::RaggioRecinto : ValdorsoDuelli::RaggioArena;
	Nuovo.Via = Adesso + (bRecinto ? ValdorsoDuelli::SecondiEntrare : ValdorsoDuelli::SecondiAttesa);
	Duelli.Add(Nuovo);
	const FString Pronti = bRecinto
		? FString(TEXT("Livia: «Dentro il recinto, tutti e due.» Il duello comincia fra quindici secondi. Chi e' fuori dal recinto, o ne esce, ha perso."))
		: FString(TEXT("Livia: «In guardia.» Il duello comincia fra cinque secondi. Chi esce dal campo ha perso."));
	DuelliAvviso(Sfidante, Pronti, 5.f);
	OutRisposta = Pronti;
	return true;
}

void UValdorsoDuelliSubsystem::Tick(float DeltaTime)
{
	if (Sfide.IsEmpty() && Duelli.IsEmpty())
	{
		return;
	}
	Conto += DeltaTime;
	if (Conto < 0.25f)
	{
		return;
	}
	Conto = 0.f;
	UWorld* Mondo = GetWorld();
	if (!Mondo || !Server())
	{
		return;
	}
	const double Adesso = Mondo->GetTimeSeconds();
	Sfide.RemoveAll([Adesso](const FSfida& S) { return S.Scade < Adesso || !S.Da.IsValid() || !S.A.IsValid(); });
	for (int32 i = Duelli.Num() - 1; i >= 0; --i)
	{
		FDuello& D = Duelli[i];
		APlayerController* Uno = D.Uno.Get();
		APlayerController* Due = D.Due.Get();
		const APawn* CorpoUno = Uno ? Uno->GetPawn() : nullptr;
		const APawn* CorpoDue = Due ? Due->GetPawn() : nullptr;
		// chi non c'e' piu', chi e' caduto per altro o chi e' uscito dal campo ha perso (tutti e due: pari)
		// (17/12) prima del via ci si puo' muovere per tutto il campo (per entrare nel recinto); dopo, solo dentro
		const float Raggio = Adesso >= D.Via ? D.Raggio : ValdorsoDuelli::RaggioArena;
		const bool bFuoriUno = !CorpoUno || DuelliCaduto(CorpoUno) || FVector::Dist2D(CorpoUno->GetActorLocation(), D.Centro) > Raggio;
		const bool bFuoriDue = !CorpoDue || DuelliCaduto(CorpoDue) || FVector::Dist2D(CorpoDue->GetActorLocation(), D.Centro) > Raggio;
		if (bFuoriUno || bFuoriDue)
		{
			if (bFuoriUno && bFuoriDue)
			{
				Chiudi(i, nullptr, nullptr, TEXT("nessuno e' rimasto al campo"));
			}
			else if (!Uno || !Due)
			{
				// se n'e' andato dal gioco: l'altro lo sa, ma senza un nome non si scrive niente
				DuelliAvviso(Uno ? Uno : Due, TEXT("Livia: «Il tuo avversario se n'e' andato. Il campo e' tuo, ma non lo scrivo.»"));
				Duelli.RemoveAt(i);
			}
			else
			{
				Chiudi(i, bFuoriUno ? Due : Uno, bFuoriUno ? Uno : Due, TEXT("l'altro ha lasciato il campo"));
			}
			continue;
		}
		if (!D.bPartito && Adesso >= D.Via)
		{
			D.bPartito = true;
			DuelliAvviso(Uno, TEXT("Livia: «Via!»"), 2.5f);
			DuelliAvviso(Due, TEXT("Livia: «Via!»"), 2.5f);
		}
		else if (D.bPartito && Adesso - D.Via > ValdorsoDuelli::SecondiDuello)
		{
			Chiudi(i, nullptr, nullptr, TEXT("il tempo e' finito"));
		}
	}
}

FString UValdorsoDuelliSubsystem::File() const
{
	const UWorld* Mondo = GetWorld();
	const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(this);
	const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
	return FPaths::ProjectSavedDir() / Cartella / TEXT("Duelli.json");
}

void UValdorsoDuelliSubsystem::Carica()
{
	if (bCaricato)
	{
		return;
	}
	bCaricato = true;
	FString Testo;
	if (FFileHelper::LoadFileToString(Testo, *File()))
	{
		FValdorsoTorneoSalvato Letto;
		if (FJsonObjectConverter::JsonObjectStringToUStruct(Testo, &Letto, 0, 0))
		{
			Torneo = Letto;
		}
	}
}

void UValdorsoDuelliSubsystem::Salva()
{
	if (!bCaricato)
	{
		return;
	}
	FString Testo;
	if (!FJsonObjectConverter::UStructToJsonObjectString(Torneo, Testo))
	{
		return;
	}
	const FString Percorso = File();
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(Percorso), true);
	if (!FFileHelper::SaveStringToFile(Testo, *Percorso, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Duelli: non riesco a scrivere %s"), *Percorso);
	}
}
