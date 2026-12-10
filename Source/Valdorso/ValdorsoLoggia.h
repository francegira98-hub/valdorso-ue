// Valdorso - La Loggia degli artigiani: il Libro delle Arti, la bacheca delle ordinazioni, il registro dei marchi
// (v0.2.9 voce 8, 10/12/2026). Scritto da Claude.
// Dal Design ("La Gilda delle Arti": una loggia aperta sulla piazza, con il Libro delle Arti, la bacheca delle
// ordinazioni, la sala dei capolavori e il registro dei marchi; sull'architrave "Quello che porta il tuo marchio, porta
// il tuo nome.") e dalle regole dei gradi (ValdorsoArti.h).
//
// Come funziona:
// - Nella Loggia ci sono tre punti (AValdorsoPuntoLoggia): li mette crea_mura.py («Mura: 21») nei posti della consegna
//   della chat 3D. E vicino a un punto:
//   * il Libro delle Arti: si apre la sua pergamena (SValdorsoLibroArti.h). Una riga per Arte: il grado del colono, cosa
//     gli manca per salire (i punti nell'abilita', il capolavoro fatto da lui, le regole contro i tuttologi) e i pulsanti
//     "Sali" e "Lascia". Le righe le prepara il server (ValdorsoLoggia::Vista): solo lui sa il nome sulla tessera, che
//     serve per riconoscere i capolavori del colono nel suo zaino.
//   * la bacheca delle ordinazioni: un foglio con le regole delle Arti (le ordinazioni tra coloni verranno dopo).
//   * il registro dei marchi: un foglio con i marchi dei coloni che sono nella valle adesso.
// - Salire e lasciare li decide il server (UValdorsoZainoComponent::ServerArte): il colono dev'essere al Libro, le regole
//   sono quelle di ValdorsoArti (le stesse del test Valdorso.Zaino.Arti); il grado sta nello zaino e si salva con lui.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ValdorsoInterazione.h"
#include "ValdorsoArti.h"
#include "ValdorsoLoggia.generated.h"

class APawn;
class USphereComponent;
struct FValdorsoZaino;

/** Quale punto della Loggia. */
UENUM(BlueprintType)
enum class EValdorsoPostoLoggia : uint8
{
	Libro,
	Bacheca,
	Registro,
};

/** Una riga del Libro delle Arti, cosi' come arriva al PC del colono. */
USTRUCT()
struct FValdorsoRigaArte
{
	GENERATED_BODY()

	/** Quale Arte (EValdorsoArte) e il grado del colono (EValdorsoGradoArte). */
	UPROPERTY()
	uint8 Arte = 0;

	UPROPERTY()
	uint8 Grado = 0;

	/** Vero se l'Arte accoglie gia' (ValdorsoArti::Aperta). */
	UPROPERTY()
	bool bAperta = false;

	/** I punti del colono nell'abilita' dell'Arte (arrotondati in giu'). */
	UPROPERTY()
	int32 Punti = 0;

	/** Perche' non puo' salire (vuoto = puo'). */
	UPROPERTY()
	FString Perche;
};

/** Il Libro delle Arti di un colono. */
USTRUCT()
struct FValdorsoLibroVista
{
	GENERATED_BODY()

	/** Il nome sulla tessera (per il marchio scritto in fondo). */
	UPROPERTY()
	FString Nome;

	UPROPERTY()
	TArray<FValdorsoRigaArte> Righe;
};

namespace ValdorsoLoggia
{
	/** Da quanto lontano si usa un punto della Loggia (cm), come i banchi di bottega. */
	inline constexpr float Raggio = 400.f;

	/** Le righe del Libro: una per Arte, con il grado, i punti e il perche' (Punti: i punti dell'abilita' di quell'Arte). */
	VALDORSO_API FValdorsoLibroVista Vista(const FValdorsoZaino& Zaino, const FString& Nome, TFunctionRef<float(EValdorsoArte)> Punti);

	/** Il testo vicino al punto ("Apri il Libro delle Arti"). */
	VALDORSO_API FText Invito(EValdorsoPostoLoggia Posto);

	/** Le righe della bacheca: come si sale nelle Arti. */
	VALDORSO_API TArray<FString> Regole();

	/** Il marchio piu' alto di un colono (il grado piu' alto, dal Lavorante in su), o vuoto se non ne ha. */
	VALDORSO_API FString MarchioDi(const FValdorsoZaino& Zaino, const FString& Nome);

	/** Solo sul server: c'e' quel punto della Loggia vicino al colono? */
	VALDORSO_API bool Vicino(const APawn* Chi, EValdorsoPostoLoggia Posto);
}

/** Un punto della Loggia: E vicino apre il Libro, la bacheca o il registro. */
UCLASS()
class VALDORSO_API AValdorsoPuntoLoggia : public AActor, public IValdorsoInterattivo
{
	GENERATED_BODY()

public:
	AValdorsoPuntoLoggia();

	/** Quale punto e'. */
	UPROPERTY(EditAnywhere, Category = "Valdorso")
	EValdorsoPostoLoggia Posto = EValdorsoPostoLoggia::Libro;

	virtual FText TestoInterazione(const APawn* Chi) const override;
	virtual void Interagisci(APawn* Chi) override;
	virtual FVector PuntoInterazione() const override { return GetActorLocation(); }

private:
	UPROPERTY(VisibleAnywhere, Category = "Valdorso")
	TObjectPtr<USphereComponent> Presa;
};
