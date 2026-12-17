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
// - (17/12, v0.2.9 voce 10) Al Libro un Maestro prende a bottega altri coloni (UValdorsoZainoComponent::ServerBottega):
//   chi sta a bottega da chi e la fama dei maestri stanno nel registro del server Saved/<Server|Solo|Prova>/Botteghe.json
//   (FValdorsoBotteghe), le proposte in attesa solo in memoria; le regole in ValdorsoArti.h.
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

	// --- (17/12, v0.2.9 voce 10) la bottega ---

	/** Maestro: in che Arte (EValdorsoArte; 255 = non e' Maestro), i suoi allievi e la sua fama di maestro. */
	UPROPERTY()
	uint8 ArteMaestro = 255;

	UPROPERTY()
	TArray<FString> Allievi;

	UPROPERTY()
	int32 Fama = 0;

	/** Maestro: il colono piu' vicino, li' al Libro, che potrebbe prendere (vuoto = nessuno) e perche' no (vuoto = puo'). */
	UPROPERTY()
	FString Vicino;

	UPROPERTY()
	FString PercheNoVicino;

	/** Allievo: da chi sta a bottega (vuoto = da nessuno) e in che Arte. */
	UPROPERTY()
	FString Maestro;

	UPROPERTY()
	uint8 ArteBottega = 0;

	/** Una proposta da accettare: il maestro che lo vuole a bottega (vuoto = nessuna) e in che Arte. */
	UPROPERTY()
	FString Proposta;

	UPROPERTY()
	uint8 ArteProposta = 0;
};

/** (17/12, v0.2.9 voce 10) Un allievo a bottega da un maestro (per nome sulla tessera). */
struct FValdorsoABottega
{
	FString Maestro;
	FString Allievo;
	uint8 Arte = 0;
};

/** (17/12) Il registro delle botteghe del server: chi sta a bottega da chi, e la fama dei maestri (anche di chi non e'
 *  nel gioco: per questo sta in un file del server e non nello zaino). */
struct FValdorsoBotteghe
{
	TArray<FValdorsoABottega> Righe;
	TMap<FString, int32> Fama;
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

	// --- (17/12, v0.2.9 voce 10) A bottega: le regole sono in ValdorsoArti.h ---

	/** Quanti allievi ha quel maestro (e, se serve, i loro nomi). */
	VALDORSO_API int32 AllieviDi(const FValdorsoBotteghe& Registro, const FString& Maestro, TArray<FString>* OutNomi = nullptr);

	/** Da chi sta a bottega quel colono (nullptr = da nessuno). */
	VALDORSO_API const FValdorsoABottega* MaestroDi(const FValdorsoBotteghe& Registro, const FString& Allievo);

	/** Scrive l'allievo a bottega dal maestro. Falso (e niente cambia) se i nomi mancano o sono uguali, se l'allievo sta gia'
	 *  a bottega o se il maestro ha gia' AllieviMassimi allievi. Il resto delle regole (i gradi) lo guarda PercheNoBottega. */
	VALDORSO_API bool Prendi(FValdorsoBotteghe& Registro, const FString& Maestro, const FString& Allievo, EValdorsoArte Arte);

	/** L'allievo esce di bottega. Falso se non c'era. */
	VALDORSO_API bool Chiudi(FValdorsoBotteghe& Registro, const FString& Allievo);

	/** Escono di bottega tutti gli allievi di quel maestro (quando lascia la sua Arte). Quanti. */
	VALDORSO_API int32 ChiudiTutte(FValdorsoBotteghe& Registro, const FString& Maestro);

	/** La fama di maestro: aggiunge e dice quanta ne ha adesso. */
	VALDORSO_API int32 AggiungiFama(FValdorsoBotteghe& Registro, const FString& Maestro, int32 Quanta);
	VALDORSO_API int32 FamaDi(const FValdorsoBotteghe& Registro, const FString& Maestro);

	/** Il registro come testo JSON, e di nuovo da testo (un testo vuoto o rotto da' un registro vuoto). */
	VALDORSO_API FString BottegheInJson(const FValdorsoBotteghe& Registro);
	VALDORSO_API FValdorsoBotteghe BottegheDaJson(const FString& Testo);

	/** Solo sul server: il registro di questo mondo (Saved/<Server|Solo|Prova>/Botteghe.json, come le camere), e salvarlo. */
	VALDORSO_API FValdorsoBotteghe& Botteghe(const UWorld* Mondo);
	VALDORSO_API void SalvaBotteghe(const UWorld* Mondo);

	/** Per quanto aspetta una proposta (secondi del mondo). */
	inline constexpr double SecondiProposta = 180.0;

	/** Solo sul server, in memoria: le proposte "ti prendo a bottega" in attesa, una per allievo (l'ultima vale). */
	VALDORSO_API void Proponi(const FString& Allievo, const FString& Maestro, EValdorsoArte Arte, double Fino);
	VALDORSO_API bool PropostaPer(const FString& Allievo, double Adesso, FString& OutMaestro, EValdorsoArte& OutArte);
	VALDORSO_API void TogliProposta(const FString& Allievo);

	/** La riga del registro dei marchi di un colono: il marchio, e da Maestro i suoi allievi e la sua fama. */
	VALDORSO_API FString RigaRegistro(const FValdorsoZaino& Zaino, const FString& Nome, const FValdorsoBotteghe& Registro);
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
