// Valdorso - La compagnia nel mondo (vedi il .h). Scritto da Claude il 02/12/2026.

#include "ValdorsoCompagnia.h"
#include "Valdorso.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoGilda.h"
#include "ValdorsoMonete.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoRegistroEventi.h"
#include "ValdorsoStaff.h"
#include "ValdorsoZaino.h"
#include "ValdorsoZainoDati.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Net/UnrealNetwork.h"

#define LOCTEXT_NAMESPACE "ValdorsoCompagniaMondo"

namespace
{
	/** Quanto sono lontani i corpi di due giocatori (cm); molto se uno non ha il corpo. */
	double CompagniaDistanza(const APlayerController* Uno, const APlayerController* Altro)
	{
		const APawn* A = Uno ? Uno->GetPawn() : nullptr;
		const APawn* B = Altro ? Altro->GetPawn() : nullptr;
		return A && B ? FVector::Dist(A->GetActorLocation(), B->GetActorLocation()) : 1.0e12;
	}

	void CompagniaAvviso(APlayerController* Chi, const FText& Testo, float Secondi)
	{
		if (AValdorsoPlayerController* Giocatore = Cast<AValdorsoPlayerController>(Chi))
		{
			Giocatore->ClientAvviso(Testo, Secondi, 0.f);
		}
	}
}

// ------------------------------------------------------------------------------------------------
// Le compagnie della valle (server)
// ------------------------------------------------------------------------------------------------

UValdorsoCompagnie* UValdorsoCompagnie::Di(const UObject* Contesto)
{
	UWorld* Mondo = Contesto ? Contesto->GetWorld() : nullptr;
	if (!Mondo || Mondo->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	UValdorsoCompagnie* Quelle = Mondo->GetSubsystem<UValdorsoCompagnie>();
	return Quelle && Quelle->bAttive ? Quelle : nullptr;
}

bool UValdorsoCompagnie::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* Mondo = Cast<UWorld>(Outer);
	return Mondo && (Mondo->WorldType == EWorldType::Game || Mondo->WorldType == EWorldType::PIE);
}

void UValdorsoCompagnie::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	// solo dove si decide il mondo (il server, o chi gioca da solo)
	bAttive = InWorld.GetNetMode() != NM_Client;
}

FString UValdorsoCompagnie::File() const
{
	const UWorld* Mondo = GetWorld();
	const UValdorsoArchivista* Archivista = UValdorsoArchivista::Di(this);
	// come le bacheche: le prove nell'editor non toccano le compagnie vere del server
	const TCHAR* Cartella = Mondo && Mondo->IsPlayInEditor() ? TEXT("Prova") : (Archivista && Archivista->ArchivioSolo() ? TEXT("Solo") : TEXT("Server"));
	return FPaths::ProjectSavedDir() / Cartella / TEXT("Compagnie.json");
}

FValdorsoCompagnieSalvate& UValdorsoCompagnie::Dati()
{
	if (!bCaricate)
	{
		Carica();
	}
	return Compagnie;
}

void UValdorsoCompagnie::Carica()
{
	bCaricate = true;
	Compagnie = FValdorsoCompagnieSalvate();
	FString Testo;
	const FString Percorso = File();
	if (FFileHelper::LoadFileToString(Testo, *Percorso) || FFileHelper::LoadFileToString(Testo, *(Percorso + TEXT(".bak"))))
	{
		FValdorsoCompagnieSalvate Letto;
		if (FJsonObjectConverter::JsonObjectStringToUStruct(Testo, &Letto, 0, 0))
		{
			Compagnie = Letto;
		}
		else
		{
			UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Compagnie: %s non si legge: si riparte senza compagnie"), *Percorso);
		}
	}
	UE_LOG(LogValdorso, Log, TEXT("[Valdorso] Compagnie: %d nella valle"), Compagnie.Compagnie.Num());
}

void UValdorsoCompagnie::Salva()
{
	FString Testo;
	if (!FJsonObjectConverter::UStructToJsonObjectString(Compagnie, Testo, 0, 0))
	{
		return;
	}
	const FString Percorso = File();
	IFileManager& Disco = IFileManager::Get();
	Disco.MakeDirectory(*FPaths::GetPath(Percorso), true);
	// prima la copia di quello di prima, poi il nuovo (scritto accanto e spostato: mai un file a meta')
	if (Disco.FileExists(*Percorso))
	{
		Disco.Copy(*(Percorso + TEXT(".bak")), *Percorso, true, true);
	}
	const FString Nuovo = Percorso + TEXT(".nuovo");
	if (FFileHelper::SaveStringToFile(Testo, *Nuovo, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
	{
		Disco.Move(*Percorso, *Nuovo, true, true);
	}
	else
	{
		UE_LOG(LogValdorso, Warning, TEXT("[Valdorso] Compagnie: non riesco a scrivere %s"), *Percorso);
	}
}

void UValdorsoCompagnie::Cambiate()
{
	Salva();
	if (const UWorld* Mondo = GetWorld())
	{
		for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
		{
			if (UValdorsoCompagniaComponent* Sua = UValdorsoCompagniaComponent::Di(It->Get()))
			{
				Sua->Aggiorna();
			}
		}
	}
}

bool UValdorsoCompagnie::Invito(const FString& Invitato, int32& OutNumero, FString& OutDa) const
{
	const FInvito* Suo = Inviti.Find(Invitato);
	const UWorld* Mondo = GetWorld();
	if (!Suo || !Mondo || Mondo->GetTimeSeconds() > Suo->Scade)
	{
		return false;
	}
	OutNumero = Suo->Numero;
	OutDa = Suo->Da;
	return true;
}

void UValdorsoCompagnie::MettiInvito(const FString& Invitato, int32 Numero, const FString& Da)
{
	const UWorld* Mondo = GetWorld();
	FInvito Nuovo;
	Nuovo.Numero = Numero;
	Nuovo.Da = Da;
	Nuovo.Scade = (Mondo ? Mondo->GetTimeSeconds() : 0.0) + ValdorsoCompagnia::SecondiInvito;
	Inviti.Add(Invitato, Nuovo);
}

void UValdorsoCompagnie::TogliInvito(const FString& Invitato)
{
	Inviti.Remove(Invitato);
}

FString UValdorsoCompagnie::NomeDi(const APlayerController* Chi)
{
	return Chi && Chi->PlayerState && Chi->GetPawn() ? Chi->PlayerState->GetPlayerName() : FString();
}

APlayerController* UValdorsoCompagnie::Collegato(const FString& Nome) const
{
	const UWorld* Mondo = GetWorld();
	if (!Mondo || Nome.IsEmpty())
	{
		return nullptr;
	}
	for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
	{
		if (NomeDi(It->Get()) == Nome)
		{
			return It->Get();
		}
	}
	return nullptr;
}

APlayerController* UValdorsoCompagnie::CapoVicino(const APlayerController* Chi)
{
	UValdorsoCompagnie* Quelle = Di(Chi);
	if (!Quelle)
	{
		return nullptr;
	}
	const FString Nome = NomeDi(Chi);
	const FString Capo = ValdorsoCompagnia::CapoDi(Quelle->Dati(), Nome);
	if (Capo.IsEmpty() || Capo == Nome)
	{
		return nullptr;
	}
	APlayerController* Lui = Quelle->Collegato(Capo);
	return Lui && CompagniaDistanza(Chi, Lui) <= ValdorsoCompagnia::RaggioInsieme ? Lui : nullptr;
}

// ------------------------------------------------------------------------------------------------
// La compagnia di un colono (sul suo PlayerController)
// ------------------------------------------------------------------------------------------------

UValdorsoCompagniaComponent::UValdorsoCompagniaComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

UValdorsoCompagniaComponent* UValdorsoCompagniaComponent::Di(const APlayerController* Controllore)
{
	return Controllore ? Controllore->FindComponentByClass<UValdorsoCompagniaComponent>() : nullptr;
}

void UValdorsoCompagniaComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(UValdorsoCompagniaComponent, Vede, COND_OwnerOnly);
}

void UValdorsoCompagniaComponent::OnRep_Vede()
{
	++NumeroCambiamenti;
}

void UValdorsoCompagniaComponent::Avvisa(const FText& Testo, float Secondi) const
{
	CompagniaAvviso(Cast<APlayerController>(GetOwner()), Testo, Secondi);
}

void UValdorsoCompagniaComponent::Annota(const FString& Cosa) const
{
	const APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	const APawn* Corpo = Controllore ? Controllore->GetPawn() : nullptr;
	if (Corpo)
	{
		ValdorsoRegistroEventi::Annota(TEXT("Compagnia"), Corpo, nullptr, Corpo->GetActorLocation(), Cosa);
	}
}

bool UValdorsoCompagniaComponent::Troppo()
{
	const UWorld* Mondo = GetWorld();
	const double Adesso = Mondo ? Mondo->GetTimeSeconds() : 0.0;
	if (Adesso - UltimaRichiesta < 0.5)
	{
		return true;
	}
	UltimaRichiesta = Adesso;
	return false;
}

bool UValdorsoCompagniaComponent::AlBancone() const
{
	const UValdorsoGildaComponent* Gilda = UValdorsoGildaComponent::Di(Cast<APlayerController>(GetOwner()));
	if (Gilda && Gilda->VicinoAlBancone())
	{
		return true;
	}
	Avvisa(LOCTEXT("NonAlBancone", "I patti si firmano alla Gilda, al bancone di Lucia."));
	return false;
}

void UValdorsoCompagniaComponent::Aggiorna()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Controllore->HasAuthority() || !Quelle)
	{
		return;
	}
	const FString Nome = UValdorsoCompagnie::NomeDi(Controllore);
	const FValdorsoCompagnieSalvate& Tutte = Quelle->Dati();
	FValdorsoCompagniaVista Nuova;
	const int32 Indice = ValdorsoCompagnia::Trova(Tutte, Nome);
	if (Indice != INDEX_NONE)
	{
		Nuova.Mia = Tutte.Compagnie[Indice];
		for (const FString& Compagno : Nuova.Mia.Compagni)
		{
			if (Quelle->Collegato(Compagno))
			{
				Nuova.Presenti.Add(Compagno);
			}
		}
	}
	else
	{
		int32 Numero = 0;
		Quelle->Invito(Nome, Numero, Nuova.InvitoDa);
	}
	// chi c'e' vicino e si puo' invitare: solo per il capo di una compagnia non piena
	if (Indice != INDEX_NONE && Nuova.Mia.Capo == Nome && Nuova.Mia.Compagni.Num() < ValdorsoCompagnia::Massimo)
	{
		if (const UWorld* Mondo = GetWorld())
		{
			for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
			{
				const APlayerController* Altro = It->Get();
				const FString Suo = UValdorsoCompagnie::NomeDi(Altro);
				if (Altro != Controllore && !Suo.IsEmpty() && ValdorsoCompagnia::Trova(Tutte, Suo) == INDEX_NONE
					&& CompagniaDistanza(Controllore, Altro) <= ValdorsoCompagnia::RaggioPatto)
				{
					Nuova.Vicini.Add(Suo);
				}
			}
		}
	}
	// solo se e' cambiato qualcosa (la schermata lo chiede ogni pochi secondi, per sapere chi c'e' vicino)
	const FString Riga = FString::Printf(TEXT("%d|%s|%s|%s|%s|%s"), Nuova.Mia.Numero, *Nuova.Mia.Capo, *FString::Join(Nuova.Mia.Compagni, TEXT(",")),
		*Nuova.InvitoDa, *FString::Join(Nuova.Vicini, TEXT(",")), *FString::Join(Nuova.Presenti, TEXT(",")));
	if (Riga == UltimaVista)
	{
		return;
	}
	UltimaVista = Riga;
	Vede = Nuova;
	// (giocando da soli il server e il PC sono lo stesso: la schermata guarda questo numero)
	++NumeroCambiamenti;
}

void UValdorsoCompagniaComponent::ServerGuarda_Implementation()
{
	if (!Troppo())
	{
		Aggiorna();
	}
}

void UValdorsoCompagniaComponent::ServerFirma_Implementation()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo() || !AlBancone())
	{
		return;
	}
	const FString Nome = UValdorsoCompagnie::NomeDi(Controllore);
	const FText Perche = ValdorsoCompagnia::PercheNoFirma(Quelle->Dati(), Nome);
	if (!Perche.IsEmpty())
	{
		Avvisa(Perche);
		return;
	}
	const int32 Numero = ValdorsoCompagnia::Firma(Quelle->Dati(), Nome, FDateTime::UtcNow().ToUnixTimestamp());
	if (Numero <= 0)
	{
		return;
	}
	Quelle->TogliInvito(Nome);
	Annota(FString::Printf(TEXT("patto firmato: compagnia n. %d"), Numero));
	// (09/12, v0.2.9 voce 12) il diario della compagnia comincia dal patto
	ValdorsoCompagnia::Annota(Quelle->Dati(), Nome, FString::Printf(TEXT("%s ha firmato il patto alla Gilda"), *Nome), 0, FDateTime::UtcNow().ToUnixTimestamp());
	Avvisa(LOCTEXT("Firmato", "Lucia timbra il patto: la compagnia e' tua. Adesso invita chi ti sta accanto."), 6.f);
	Quelle->Cambiate();
}

void UValdorsoCompagniaComponent::ServerInvita_Implementation(const FString& Nome)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo() || !AlBancone())
	{
		return;
	}
	const FString Capo = UValdorsoCompagnie::NomeDi(Controllore);
	const FString Invitato = Nome.Left(64);
	const FText Perche = ValdorsoCompagnia::PercheNoInvita(Quelle->Dati(), Capo, Invitato);
	if (!Perche.IsEmpty())
	{
		Avvisa(Perche);
		return;
	}
	APlayerController* Lui = Quelle->Collegato(Invitato);
	if (!Lui || CompagniaDistanza(Controllore, Lui) > ValdorsoCompagnia::RaggioPatto)
	{
		Avvisa(LOCTEXT("InvitatoLontano", "Deve essere qui con te, al bancone, per firmare."));
		return;
	}
	const int32 Indice = ValdorsoCompagnia::Trova(Quelle->Dati(), Capo);
	Quelle->MettiInvito(Invitato, Quelle->Dati().Compagnie[Indice].Numero, Capo);
	Avvisa(FText::Format(LOCTEXT("Invitato", "Lucia porge la penna a {0}."), FText::FromString(Invitato)));
	CompagniaAvviso(Lui, FText::Format(LOCTEXT("InvitoArrivato", "{0} ti invita nella sua compagnia: parla con Lucia per firmare il patto (hai due minuti)."),
		FText::FromString(Capo)), 8.f);
	if (UValdorsoCompagniaComponent* Sua = Di(Lui))
	{
		Sua->Aggiorna();
	}
}

void UValdorsoCompagniaComponent::ServerRispondi_Implementation(bool bAccetta)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo())
	{
		return;
	}
	const FString Nome = UValdorsoCompagnie::NomeDi(Controllore);
	int32 Numero = 0;
	FString Da;
	if (!Quelle->Invito(Nome, Numero, Da))
	{
		Avvisa(LOCTEXT("NessunInvito", "Non c'e' nessun invito (o e' passato troppo tempo)."));
		Quelle->TogliInvito(Nome);
		Aggiorna();
		return;
	}
	APlayerController* Capo = Quelle->Collegato(Da);
	if (!bAccetta)
	{
		Quelle->TogliInvito(Nome);
		CompagniaAvviso(Capo, FText::Format(LOCTEXT("Rifiutato", "{0} non firma."), FText::FromString(Nome)), 4.f);
		Aggiorna();
		return;
	}
	if (!AlBancone())
	{
		return;
	}
	if (!ValdorsoCompagnia::Entra(Quelle->Dati(), Numero, Nome))
	{
		Avvisa(LOCTEXT("NonEntra", "Il patto non si puo' piu' firmare: la compagnia e' al completo o non c'e' piu'."));
		Quelle->TogliInvito(Nome);
		Aggiorna();
		return;
	}
	Quelle->TogliInvito(Nome);
	Annota(FString::Printf(TEXT("entra nella compagnia n. %d di %s"), Numero, *Da));
	ValdorsoCompagnia::Annota(Quelle->Dati(), Nome, FString::Printf(TEXT("%s e' entrato nella compagnia"), *Nome), 0, FDateTime::UtcNow().ToUnixTimestamp());
	Avvisa(FText::Format(LOCTEXT("Entrato", "Hai firmato: sei nella compagnia di {0}."), FText::FromString(Da)), 6.f);
	CompagniaAvviso(Capo, FText::Format(LOCTEXT("EntratoCapo", "{0} ha firmato il patto."), FText::FromString(Nome)), 5.f);
	Quelle->Cambiate();
}

void UValdorsoCompagniaComponent::ServerLascia_Implementation()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo())
	{
		return;
	}
	const FString Nome = UValdorsoCompagnie::NomeDi(Controllore);
	const int32 Indice = ValdorsoCompagnia::Trova(Quelle->Dati(), Nome);
	if (Indice == INDEX_NONE)
	{
		return;
	}
	const TArray<FString> Prima = Quelle->Dati().Compagnie[Indice].Compagni;
	FString NuovoCapo;
	bool bSciolta = false;
	if (!ValdorsoCompagnia::Lascia(Quelle->Dati(), Nome, NuovoCapo, bSciolta))
	{
		return;
	}
	Annota(bSciolta ? FString(TEXT("lascia la compagnia, che si scioglie")) : FString(TEXT("lascia la compagnia")));
	// (09/12, v0.2.9 voce 12) nel diario di chi resta (lo si trova da un compagno rimasto)
	for (const FString& Rimasto : Prima)
	{
		if (!bSciolta && Rimasto != Nome)
		{
			ValdorsoCompagnia::Annota(Quelle->Dati(), Rimasto, FString::Printf(TEXT("%s ha lasciato la compagnia"), *Nome), 0, FDateTime::UtcNow().ToUnixTimestamp());
			break;
		}
	}
	Avvisa(LOCTEXT("Lasciata", "Hai lasciato la compagnia."));
	for (const FString& Compagno : Prima)
	{
		if (Compagno != Nome)
		{
			CompagniaAvviso(Quelle->Collegato(Compagno), NuovoCapo.IsEmpty()
				? FText::Format(LOCTEXT("HaLasciato", "{0} ha lasciato la compagnia."), FText::FromString(Nome))
				: FText::Format(LOCTEXT("HaLasciatoCapo", "{0} ha lasciato la compagnia: adesso comanda {1}."), FText::FromString(Nome), FText::FromString(NuovoCapo)), 5.f);
		}
	}
	Quelle->Cambiate();
}

void UValdorsoCompagniaComponent::ServerAllontana_Implementation(const FString& Nome)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo())
	{
		return;
	}
	const FString Capo = UValdorsoCompagnie::NomeDi(Controllore);
	const FString Lui = Nome.Left(64);
	if (Lui == Capo || ValdorsoCompagnia::CapoDi(Quelle->Dati(), Capo) != Capo || !ValdorsoCompagnia::Insieme(Quelle->Dati(), Capo, Lui))
	{
		return;
	}
	FString NuovoCapo;
	bool bSciolta = false;
	if (!ValdorsoCompagnia::Lascia(Quelle->Dati(), Lui, NuovoCapo, bSciolta))
	{
		return;
	}
	Annota(FString::Printf(TEXT("allontana %s dalla compagnia"), *Lui));
	if (!bSciolta)
	{
		ValdorsoCompagnia::Annota(Quelle->Dati(), Capo, FString::Printf(TEXT("%s e' stato allontanato dalla compagnia"), *Lui), 0, FDateTime::UtcNow().ToUnixTimestamp());
	}
	Avvisa(FText::Format(LOCTEXT("Allontanato", "{0} non e' piu' nella compagnia."), FText::FromString(Lui)));
	CompagniaAvviso(Quelle->Collegato(Lui), FText::Format(LOCTEXT("TiHannoAllontanato", "{0} ti ha tolto dalla compagnia."), FText::FromString(Capo)), 6.f);
	Quelle->Cambiate();
}

void UValdorsoCompagniaComponent::ServerSciogli_Implementation()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	if (!Controllore || !Quelle || Troppo())
	{
		return;
	}
	const FString Capo = UValdorsoCompagnie::NomeDi(Controllore);
	TArray<FString> Compagni;
	if (!ValdorsoCompagnia::Sciogli(Quelle->Dati(), Capo, Compagni))
	{
		return;
	}
	Annota(FString::Printf(TEXT("scioglie la compagnia (%d compagni)"), Compagni.Num()));
	for (const FString& Compagno : Compagni)
	{
		CompagniaAvviso(Quelle->Collegato(Compagno), Compagno == Capo
			? LOCTEXT("Sciolta", "Hai sciolto la compagnia.")
			: FText::Format(LOCTEXT("ScioltaDa", "{0} ha sciolto la compagnia."), FText::FromString(Capo)), 5.f);
	}
	Quelle->Cambiate();
}

void UValdorsoCompagniaComponent::ServerDividi_Implementation(int32 Monete)
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
	if (!Controllore || !Quelle || !Zaino || Troppo())
	{
		return;
	}
	const FString Capo = UValdorsoCompagnie::NomeDi(Controllore);
	const int32 Indice = ValdorsoCompagnia::Trova(Quelle->Dati(), Capo);
	if (Indice == INDEX_NONE || Quelle->Dati().Compagnie[Indice].Capo != Capo)
	{
		Avvisa(LOCTEXT("DivideSoloCapo", "La paga la divide il capo."));
		return;
	}
	if (Monete <= 0 || Monete > Zaino->Dati().Monete)
	{
		Avvisa(LOCTEXT("DivideTroppo", "Non hai tutte quelle monete."));
		return;
	}
	// chi riceve: il capo (per primo) e i compagni collegati entro RaggioInsieme
	TArray<APlayerController*> Chi;
	Chi.Add(Controllore);
	for (const FString& Compagno : Quelle->Dati().Compagnie[Indice].Compagni)
	{
		APlayerController* Lui = Compagno == Capo ? nullptr : Quelle->Collegato(Compagno);
		if (Lui && UValdorsoZainoComponent::Di(Lui) && CompagniaDistanza(Controllore, Lui) <= ValdorsoCompagnia::RaggioInsieme)
		{
			Chi.Add(Lui);
		}
	}
	if (Chi.Num() < 2)
	{
		Avvisa(LOCTEXT("DivideSolo", "Non c'e' nessun compagno abbastanza vicino con cui dividere."));
		return;
	}
	const TArray<int32> Parti = ValdorsoCompagnia::Parti(Monete, Chi.Num());
	// al capo restano la sua parte e quello che avanza: dal suo zaino esce solo quello che va agli altri
	const int32 Esce = Monete - Parti[0];
	if (Esce <= 0)
	{
		Avvisa(LOCTEXT("DividePoco", "Sono troppo poche per fare le parti."));
		return;
	}
	bool bTolte = false;
	Zaino->Cambia([Esce, &bTolte](FValdorsoZaino& Z)
	{
		if (Z.Monete < Esce)
		{
			return false;
		}
		Z.Monete -= Esce;
		bTolte = true;
		return true;
	});
	if (!bTolte)
	{
		return;
	}
	for (int32 I = 1; I < Chi.Num(); ++I)
	{
		const int32 Parte = Parti[I];
		UValdorsoZainoComponent::Di(Chi[I])->Cambia([Parte](FValdorsoZaino& Z)
		{
			Z.Monete = FMath::Min(ValdorsoZaino::MassimoMonete, Z.Monete + Parte);
			return true;
		});
		CompagniaAvviso(Chi[I], FText::Format(LOCTEXT("ParteArrivata", "{0} divide la paga: la tua parte e' {1}."),
			FText::FromString(Capo), ValdorsoMonete::Scritto(Parte)), 6.f);
	}
	Annota(FString::Printf(TEXT("divide %d Lucio in %d parti (%d a testa)"), Monete, Chi.Num(), Parti.Last()));
	Avvisa(FText::Format(LOCTEXT("Divisa", "Hai diviso {0} in {1} parti: a ogni compagno {2}."),
		ValdorsoMonete::Scritto(Monete), FText::AsNumber(Chi.Num()), ValdorsoMonete::Scritto(Parti.Last())), 6.f);
}

void UValdorsoCompagniaComponent::ServerSegnala_Implementation()
{
	APlayerController* Controllore = Cast<APlayerController>(GetOwner());
	UValdorsoCompagnie* Quelle = UValdorsoCompagnie::Di(this);
	const UWorld* Mondo = GetWorld();
	if (!Controllore || !Quelle || !Mondo || Troppo() || !AlBancone())
	{
		return;
	}
	const FString Nome = UValdorsoCompagnie::NomeDi(Controllore);
	const FString Capo = ValdorsoCompagnia::CapoDi(Quelle->Dati(), Nome);
	if (Capo.IsEmpty() || Capo == Nome)
	{
		Avvisa(LOCTEXT("SegnalaChi", "Si segnala il capo della propria compagnia."));
		return;
	}
	// una segnalazione ogni dieci minuti: Lucia ha anche altro da fare
	if (Mondo->GetTimeSeconds() - UltimaSegnalazione < 600.0)
	{
		Avvisa(LOCTEXT("SegnalaPresto", "«L'ho gia' scritto» dice Lucia. «Il capo della Gilda lo leggera'.»"));
		return;
	}
	UltimaSegnalazione = Mondo->GetTimeSeconds();
	Annota(FString::Printf(TEXT("segnalazione alla Gilda: %s non divide la paga"), *Capo));
	Avvisa(LOCTEXT("Segnalato", "Lucia scrive la tua segnalazione nel registro della Gilda: decidera' il capo della Gilda."), 6.f);
	// lo sanno subito il capo gilda e lo staff collegati: decide una persona
	const FText PerChiDecide = FText::Format(LOCTEXT("SegnalazionePerCapo", "Gilda: {0} segnala che {1}, capo della sua compagnia, non divide la paga."),
		FText::FromString(Nome), FText::FromString(Capo));
	for (FConstPlayerControllerIterator It = Mondo->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Altro = It->Get();
		const UValdorsoGildaComponent* Sua = UValdorsoGildaComponent::Di(Altro);
		if (Altro && Altro != Controllore && (UValdorsoStaffComponent::PermessiDi(Altro) != 0 || (Sua && Sua->Contenuto().bCapoGilda)))
		{
			CompagniaAvviso(Altro, PerChiDecide, 8.f);
		}
	}
}

#undef LOCTEXT_NAMESPACE
