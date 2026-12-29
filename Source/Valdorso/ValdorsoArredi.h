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
// Piu' avanti (deciso da Fra il 29/12) l'allestimento libero: i mobili messi dove si vuole. I posti restano come
// "arredamento di partenza" e come punti sicuri (letto, camino) per le altre cose della casa.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/TimerHandle.h"
#include "ValdorsoArredi.generated.h"

class UArrowComponent;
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

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Motivo) override;

	/** Il tavolato (SM_Casa_Pavimento, lo mette lo script). */
	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<UStaticMeshComponent> Pavimento;

private:
	/** Toglie l'erba sotto il pavimento (se la casa si vede: le case di un'altra fase no). */
	void TogliErba();
	FTimerHandle TimerErba;
	bool bErbaTolta = false;
};

UCLASS()
class VALDORSO_API AValdorsoPostoArredo : public AActor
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

	virtual void OnConstruction(const FTransform& Transform) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<USceneComponent> Radice;

	UPROPERTY(VisibleAnywhere, Category = "Arredo")
	TObjectPtr<UStaticMeshComponent> Mobile;

#if WITH_EDITORONLY_DATA
	/** Solo nell'editor: lo spazio del mobile e il suo davanti. */
	UPROPERTY()
	TObjectPtr<UBoxComponent> Ingombro;

	UPROPERTY()
	TObjectPtr<UArrowComponent> Davanti;
#endif
};
