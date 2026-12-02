// Valdorso - La compagnia nel mondo (v0.2.8 voci 8-10, 02/12/2026). Scritto da Claude. Le regole stanno in
// ValdorsoCompagniaDati.h.
//
// Come funziona:
// - UValdorsoCompagnie (sul server, uno per mondo) tiene le compagnie della valle e le scrive in
//   Saved/Server/Compagnie.json (giocando da soli Saved/Solo, nell'editor Saved/Prova), come le bacheche. Gli inviti
//   in attesa stanno solo in memoria: durano due minuti.
// - UValdorsoCompagniaComponent sta sul PlayerController: quello che il colono vede della sua compagnia (la sua
//   compagnia, l'invito in attesa, chi c'e' vicino) lo tiene il server e arriva solo a lui. Le richieste partono dalla
//   schermata del bancone di Lucia (SValdorsoGilda) e il server le controlla tutte.
// - Il patto si firma alla Gilda: per firmare, invitare e accettare bisogna essere al bancone di Lucia, e l'invitato
//   deve stare entro dieci metri dal capo.
// - In compagnia: la preda di un compagno conta anche per il foglio di caccia del capo, se il capo e' entro ottanta
//   metri (UValdorsoGildaComponent::Preda); Lucia paga il capo; il capo divide con "Dividi" (parti uguali ai compagni
//   entro ottanta metri, quello che avanza resta a lui).
// - Se il capo non divide: un compagno lo segnala al bancone (ServerSegnala). La segnalazione va nel registro eventi
//   ("Compagnia", la vede lo staff con F9) e avvisa il capo gilda e lo staff collegati: decide una persona.
// - Ci si parla a portata di voce: la chat e' quella di prossimita' di sempre (niente canale che arriva lontano).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Subsystems/WorldSubsystem.h"
#include "ValdorsoCompagniaDati.h"
#include "ValdorsoCompagnia.generated.h"

class APlayerController;

/** Le compagnie della valle, sul server. */
UCLASS()
class VALDORSO_API UValdorsoCompagnie : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Quelle del mondo di Contesto (nullptr sul PC di chi gioca con un server, o fuori dal gioco). */
	static UValdorsoCompagnie* Di(const UObject* Contesto);

	/** I dati (letti dal file la prima volta). */
	FValdorsoCompagnieSalvate& Dati();

	/** Qualcosa e' cambiato: si scrive il file e si aggiorna quello che vedono i coloni collegati. */
	void Cambiate();

	/** Un invito in attesa per quel colono: il numero della compagnia e chi lo ha invitato (falso se non c'e' o e' scaduto). */
	bool Invito(const FString& Invitato, int32& OutNumero, FString& OutDa) const;
	void MettiInvito(const FString& Invitato, int32 Numero, const FString& Da);
	void TogliInvito(const FString& Invitato);

	/** Il nome del personaggio di quel giocatore (vuoto se non ne ha). */
	static FString NomeDi(const APlayerController* Chi);

	/** Il giocatore collegato con quel personaggio (nullptr se non c'e'). */
	APlayerController* Collegato(const FString& Nome) const;

	/** Il capo della compagnia di Chi, se e' un altro, e' collegato ed e' entro RaggioInsieme (se no nullptr). */
	static APlayerController* CapoVicino(const APlayerController* Chi);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;

private:
	struct FInvito
	{
		int32 Numero = 0;
		FString Da;
		double Scade = 0.0;
	};

	void Carica();
	void Salva();
	FString File() const;

	FValdorsoCompagnieSalvate Compagnie;
	TMap<FString, FInvito> Inviti;
	bool bAttive = false;
	bool bCaricate = false;
};

/** La compagnia di un colono (sul suo PlayerController). */
UCLASS(ClassGroup = (Valdorso))
class VALDORSO_API UValdorsoCompagniaComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UValdorsoCompagniaComponent();

	static UValdorsoCompagniaComponent* Di(const APlayerController* Controllore);

	/** Quello che il colono vede (sul server quello vero, sul PC quello arrivato). */
	const FValdorsoCompagniaVista& Vista() const { return Vede; }

	/** Cresce a ogni cambiamento (sul PC): la schermata la guarda. */
	int32 Cambiamenti() const { return NumeroCambiamenti; }

	// --- Sul server ---------------------------------------------------------------------------------

	/** Rifa' quello che il colono vede (dopo ogni cambiamento, quando entra, quando apre il bancone). */
	void Aggiorna();

	// --- Dal PC del giocatore (il server controlla) ------------------------------------------------------

	/** Firma il patto: nasce la compagnia, lui e' il capo. */
	UFUNCTION(Server, Reliable)
	void ServerFirma();

	/** Il capo invita un colono vicino. */
	UFUNCTION(Server, Reliable)
	void ServerInvita(const FString& Nome);

	/** L'invitato firma (o rifiuta). */
	UFUNCTION(Server, Reliable)
	void ServerRispondi(bool bAccetta);

	/** Lascia la compagnia (se e' il capo, comanda il compagno piu' vecchio). */
	UFUNCTION(Server, Reliable)
	void ServerLascia();

	/** Il capo allontana un compagno. */
	UFUNCTION(Server, Reliable)
	void ServerAllontana(const FString& Nome);

	/** Il capo scioglie la compagnia. */
	UFUNCTION(Server, Reliable)
	void ServerSciogli();

	/** Il capo divide Monete in parti uguali tra i compagni entro RaggioInsieme (lui compreso). */
	UFUNCTION(Server, Reliable)
	void ServerDividi(int32 Monete);

	/** Un compagno segnala alla Gilda che il capo non divide la paga. */
	UFUNCTION(Server, Reliable)
	void ServerSegnala();

	/** Chiede al server di rifare la vista (chi c'e' vicino): la schermata lo fa quando si apre. */
	UFUNCTION(Server, Reliable)
	void ServerGuarda();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
	/** Server: il colono e' al bancone di Lucia? (se no lo dice e restituisce falso) */
	bool AlBancone() const;
	void Avvisa(const FText& Testo, float Secondi = 4.f) const;
	void Annota(const FString& Cosa) const;
	/** Server: non piu' di una richiesta ogni mezzo secondo. */
	bool Troppo();

	UFUNCTION()
	void OnRep_Vede();

	UPROPERTY(ReplicatedUsing = OnRep_Vede)
	FValdorsoCompagniaVista Vede;

	int32 NumeroCambiamenti = 0;
	/** Server: la vista di prima, in una riga (la schermata si rifa' solo se cambia qualcosa). */
	FString UltimaVista;
	double UltimaRichiesta = 0.0;
	double UltimaSegnalazione = -100000.0;
};
