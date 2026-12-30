// Valdorso - Casa mia: i posti dei mobili dentro le case (v0.2.11 voce 2, 29/12/2026). Scritto da Claude.
//
// Dentro ogni casa dei coloni (ValdorsoCase.h) crea_mura.py ("Mura: 27. dentro le case") mette il pavimento di assi e
// i POSTI dei mobili: un AValdorsoPostoArredo per ruolo (Letto, Baule, Camino, Tavolo, Panca, Scaffale, Dispensa), con
// la casa, il ruolo e lo spazio che il mobile puo' occupare (Spazio, in cm: largo, profondo, alto). Il davanti del
// posto (la sua X) guarda verso la stanza.
// Per ora i posti sono vuoti: nell'editor si vedono come una scatola e una freccia, in gioco non si vedono. Con la voce
// 3 (l'arredatore) in ogni posto il padrone sceglie un mobile da un catalogo, e il mobile si vede (Mobile).
// (29/12 sera) Il pavimento e' un AValdorsoPavimentoCasa: in gioco toglie l'erba del prato sotto di se' (i fiori
// spuntavano dalle assi vicino ai muri), con una scatola di esclusione dell'erba del paesaggio.
// (30/12, voce 3 "L'arredatore") I MOBILI: 7 tipi (i ruoli dei posti) x 3 versioni (povero, buono, ricco), fatti dalla
// chat 3D (V:/Texture/valdorso/case/arredi, importati da crea_mura.py "Mura: 28" in /Game/Valle/Case/Arredi). Il padrone
// li ordina al falegname dalla pergamena della casa (/casa): si paga il prezzo intero; togliendo o cambiando un mobile il
// falegname ne riprende quello vecchio a meta' prezzo. Quale versione c'e' in ogni posto sta nel registro delle case
// (ValdorsoCase.h); il posto la mostra (Versione, replicata: tutti vedono gli stessi mobili). I modelli guardano +Y,
// i posti +X: il mobile e' girato di -90 gradi dentro il posto.
// (30/12, voce 4 "Le finestre accese la sera") Il pavimento ha anche la LUCE della casa (una lampada calda, con le
// ombre perche' esca solo dalle finestre, a 2,2 m): sui PC si accende la sera (dalle OraSera all'OraSpegne, di serie 19 e 1) nelle case che hanno un
// padrone (la porta lo sa: CasaPadrone), cosi' da fuori le finestre delle case abitate si vedono accese. Le case libere
// restano buie. Si guarda ogni 3 secondi; il server non la accende (non serve).
// (30/12, voce 5 "Il fuoco") Il posto del CAMINO si usa con E (padrone e ospiti): accende e spegne il fuoco (ValdorsoCase.h).
// Acceso, nel focolare c'e' una luce calda che trema; la casa bruciata ha il camino spento. Durante un incendio la luce
// del pavimento diventa rossa e forte, a ogni ora. Il fuoco e il fumo veri (VFX) arrivano con la voce 6.
// (30/12, voce 6 "Fuoco e fumo veri") Con il pacchetto Realistic Starter VFX Vol.2 (Cascade, caricato per nome): nel
// camino acceso la fiamma (P_Fire_Small) e sopra il tetto il fumo del comignolo (P_Smoke_A); durante un incendio, sul
// pavimento, le fiamme grandi (P_Fire_Big, piu' grandi col fuoco) e una colonna di fumo nero sopra la casa (P_Smoke_C).
// Solo sui PC; si creano la prima volta che servono.
// Piu' avanti (deciso da Fra il 29/12) l'allestimento libero: i mobili messi dove si vuole. I posti restano come
// "arredamento di partenza" e come punti sicuri (letto, camino) per le altre cose della casa.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoArredi.generated.h"

class UArrowComponent;
class UPointLightComponent;
class UParticleSystemComponent;
class AValdorsoCielo;
class AValdorsoPorta;
class UStaticMesh;

namespace ValdorsoArredi
{
	/** I ruoli dei posti (l'ordine conta: e' l'indice nel registro) e le versioni dei mobili (0 = nessuno). */
	inline constexpr int32 NumeroRuoli = 7;
	inline constexpr int32 NumeroVersioni = 3;
	/** "Letto", "Baule", "Camino", "Tavolo", "Panca", "Scaffale", "Dispensa" (nullptr fuori). */
	VALDORSO_API const TCHAR* Ruolo(int32 Indice);
	/** L'indice di un ruolo (-1 se non c'e'). */
	VALDORSO_API int32 IndiceRuolo(const FString& Nome);
	/** "letto", "baule"... (per le frasi) e "povero", "buono", "ricco" (1..3; "nessuno" con 0). */
	VALDORSO_API FString NomeRuolo(int32 Indice);
	VALDORSO_API const TCHAR* NomeVersione(int32 Versione);
	/** "Povero", "Buono", "Ricco" (per i nomi dei modelli). */
	VALDORSO_API const TCHAR* Versione(int32 Versione);
	/** Il prezzo (Lucio) di un mobile; 0 se non esiste. */
	VALDORSO_API int32 Prezzo(int32 Ruolo, int32 Versione);
	/** Il modello: /Game/Valle/Case/Arredi/SM_Arredo_<Ruolo>_<Versione>. */
	VALDORSO_API FString Modello(int32 Ruolo, int32 Versione);
}
class UBoxComponent;
class UStaticMeshComponent;

UCLASS()
class VALDORSO_API AValdorsoPavimentoCasa : public AActor
{
	GENERATED_BODY()

public:
	AValdorsoPavimentoCasa();

	/** La casa di questo pavimento. */
	UPROPERTY(EditAnywhere, Category = "Arredo")
	FString Casa;

	/** (30/12) Da che ora a che ora la casa abitata ha la luce accesa (0..24; se OraSpegne < OraSera passa la mezzanotte). */
	UPROPERTY(EditAnywhere, Category = "Arredo")
	float OraSera = 19.f;

	UPROPERTY(EditAnywhere, Category = "Arredo")
	float OraSpegne = 1.f;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;

	/** Il tavolato (SM_Casa_Pavimento, lo mette lo script). */
	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<UStaticMeshComponent> Pavimento;

	/** (30/12) La luce della casa, la sera. */
	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<UPointLightComponent> Luce;

private:
	/** Toglie l'erba sotto il pavimento (se la casa si vede: le case di un'altra fase no). */
	void TogliErba();
	FTimerHandle TimerErba;
	bool bErbaTolta = false;
	/** (30/12) Accende o spegne la luce (ogni 3 secondi, solo sui PC). */
	void GuardaLuce();
	FTimerHandle TimerLuce;
	TWeakObjectPtr<AValdorsoCielo> Cielo;
	TWeakObjectPtr<AValdorsoPorta> Porta;
	bool bLuceIncendio = false;
	/** (30/12, voce 6) Le fiamme e il fumo dell'incendio. */
	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> IncendioVfx;
	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> FumoNeroVfx;
};

UCLASS()
class VALDORSO_API AValdorsoPostoArredo : public AActor, public IValdorsoInterattivo
{
	GENERATED_BODY()

public:
	AValdorsoPostoArredo();

	/** La casa (Casa_Sud_1) e il ruolo del posto (Letto, Baule, Camino, Tavolo, Panca, Scaffale, Dispensa). */
	UPROPERTY(EditAnywhere, Category = "Arredo")
	FString Casa;

	UPROPERTY(EditAnywhere, Category = "Arredo")
	FName Ruolo;

	/** Lo spazio che il mobile puo' occupare (cm): X largo, Y profondo (verso la stanza), Z alto. */
	UPROPERTY(EditAnywhere, Category = "Arredo")
	FVector Spazio = FVector(120.f, 80.f, 100.f);

	/** Il mobile che c'e' (vuoto finche' l'arredatore non ne mette uno). */
	UStaticMeshComponent* MobileDelPosto() const { return Mobile; }

	/** (30/12) Server: quale versione mostrare (0 = nessun mobile, 1..3 povero, buono, ricco). */
	void MettiVersione(uint8 Nuova);
	uint8 VersioneMostrata() const { return Versione; }

	/** (30/12, voce 5) Server: il fuoco nel camino, e la casa bruciata (dal registro delle case). */
	void MettiFuoco(bool bNuovoAcceso, bool bNuovaBruciata);
	bool Acceso() const { return bAcceso; }

	// IValdorsoInterattivo: solo il camino (con un mobile) si usa
	virtual FText TestoInterazione(const APawn* Chi) const override;
	virtual void Interagisci(APawn* Chi) override;
	virtual FVector PuntoInterazione() const override;
	virtual void Tick(float DeltaSeconds) override;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<USceneComponent> Radice;

	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<UStaticMeshComponent> Mobile;

	/** (30/12) La versione del mobile (dal registro delle case). */
	UPROPERTY(ReplicatedUsing = OnRep_Versione)
	uint8 Versione = 0;

	UFUNCTION()
	void OnRep_Versione();

	/** (30/12, voce 5) Il fuoco nel camino e la casa bruciata. */
	UPROPERTY(ReplicatedUsing = OnRep_Fuoco)
	bool bAcceso = false;

	UPROPERTY(Replicated)
	bool bBruciata = false;

	UFUNCTION()
	void OnRep_Fuoco();

	/** La luce del focolare (si crea la prima volta che il camino si accende, solo sui PC). */
	UPROPERTY(Transient)
	TObjectPtr<UPointLightComponent> Fiamma;

	/** (30/12, voce 6) La fiamma nel focolare e il fumo dal comignolo (sopra il tetto). */
	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> FuocoVfx;

	UPROPERTY(Transient)
	TObjectPtr<UParticleSystemComponent> FumoVfx;

#if WITH_EDITORONLY_DATA
	/** Solo nell'editor: lo spazio del mobile e il suo davanti. */
	UPROPERTY()
	TObjectPtr<UBoxComponent> Ingombro;

	UPROPERTY()
	TObjectPtr<UArrowComponent> Davanti;
#endif
};
