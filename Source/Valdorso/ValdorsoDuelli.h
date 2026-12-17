// Valdorso - I duelli e il torneo della settimana (v0.2.9 voce 3, 08/12/2026). Scritto da Claude.
// Dall'idea approvata da Fra il 15/11: davanti alla casermetta, niente colpa, Livia giudice, torneo settimanale con
// la classifica.
//
// Come funziona (tutto sul server):
// - Due coloni vicini a Livia (entro RaggioArena) si sfidano in chat: "/sfida Nome"; l'altro ha un minuto per scrivere
//   "/accetto" (o "/rifiuto"). Dopo SecondiAttesa il duello comincia.
// - Durante il duello i colpi fra i due valgono, ma la salute non scende sotto 1 (ValdorsoCombattimento::Colpisci):
//   il colpo che avrebbe steso l'altro chiude il duello e chi l'ha dato vince. Nessuno muore, nessun marchio, nessuna
//   colpa. Perde anche chi esce dal campo, chi cade per altro o chi se ne va dal gioco. Dopo SecondiDuello e' pari.
// - Il torneo: ogni vittoria va nella classifica della settimana (da lunedi', UTC). Contro lo stesso avversario conta
//   una vittoria al giorno (le altre si combattono lo stesso, per l'onore). A settimana finita il primo e' il campione:
//   Livia lo fa scrivere sulla bacheca del Balivo. "/torneo" in chat, o Livia ("Parlami di te" -> i duelli), la dicono.
// - Il file: Saved/Server/Duelli.json (da soli Saved/Solo, nell'editor Saved/Prova).
// - Nel registro eventi: "Duello" (chi ha vinto, contro chi).
// (17/12, v0.2.9 voce 3) Il recinto vero: lo mette crea_mura.py ("Mura: 22") nel piano del passo, davanti alla casermetta
// della Guardia, con un segnaposto (tag EtichettaRecinto) nel mezzo. Se c'e', ci si sfida stando li' intorno (entro
// RaggioArena dal recinto, come prima da Livia), si ha SecondiEntrare per entrare, e chi esce dal recinto
// (RaggioRecinto dal mezzo) ha perso. Senza recinto vale il cerchio intorno a Livia, come prima.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ValdorsoDuelli.generated.h"

class AActor;
class APawn;
class APlayerController;

/** Una riga della classifica della settimana. */
USTRUCT()
struct FValdorsoDuellante
{
	GENERATED_BODY()

	UPROPERTY()
	FString Nome;

	UPROPERTY()
	int32 Vinti = 0;

	UPROPERTY()
	int32 Persi = 0;
};

/** Il torneo, come sta nel file del server. */
USTRUCT()
struct FValdorsoTorneoSalvato
{
	GENERATED_BODY()

	UPROPERTY()
	int32 VersioneSchema = 1;

	/** La settimana della classifica (ValdorsoDuelli::Settimana; 0 = mai cominciato). */
	UPROPERTY()
	int32 Settimana = 0;

	UPROPERTY()
	TArray<FValdorsoDuellante> Classifica;

	/** Le vittorie gia' contate oggi ("Vincitore>Perdente") e di che giorno sono (i giorni dal 1970, UTC). */
	UPROPERTY()
	int32 Giorno = 0;

	UPROPERTY()
	TArray<FString> CoppieOggi;

	/** Il campione della settimana scorsa (vuoto = nessuno) e con quante vittorie. */
	UPROPERTY()
	FString Campione;

	UPROPERTY()
	int32 VittorieCampione = 0;
};

namespace ValdorsoDuelli
{
	/** Quanto lontano da Livia si puo' duellare (cm). */
	inline constexpr float RaggioArena = 2500.f;
	/** Quanto vale una sfida, quanto si aspetta prima del via, quanto dura al massimo un duello (s). */
	inline constexpr double SecondiSfida = 60.0;
	inline constexpr double SecondiAttesa = 5.0;
	inline constexpr double SecondiDuello = 180.0;
	/** (17/12) Il recinto: il tag del segnaposto nel mezzo, quanto e' largo il campo (cm, dal mezzo: il recinto e' 9 x 6 m)
	 *  e quanto si aspetta prima del via, per entrarci. */
	inline const TCHAR* EtichettaRecinto = TEXT("ValdorsoCampoDuelli");
	inline constexpr float RaggioRecinto = 600.f;
	inline constexpr double SecondiEntrare = 15.0;
	/** La salute che Livia fa ridare a chi ha perso (un sorso d'acqua e una pacca). */
	inline constexpr float SaluteDopo = 30.f;
	/** La risposta del dialogo di Livia che dice la classifica. */
	inline const TCHAR* EventoClassifica = TEXT("DuelliClassifica");

	/** La settimana di un momento (secondi Unix): cambia il lunedi' a mezzanotte (UTC). */
	VALDORSO_API int32 Settimana(int64 Unix);

	/** Se la settimana e' cambiata chiude la classifica (il primo, se ha vinto almeno una volta, e' il campione) e ne
	 *  apre una vuota. Vero se c'e' un campione nuovo da proclamare. */
	VALDORSO_API bool CambiaSettimana(FValdorsoTorneoSalvato& Torneo, int64 Adesso);

	/** Una vittoria. Vero se conta per la classifica (falso: oggi contro di lui aveva gia' vinto). */
	VALDORSO_API bool Registra(FValdorsoTorneoSalvato& Torneo, const FString& Vincitore, const FString& Perdente, int64 Adesso);

	/** La classifica in ordine: piu' vittorie, poi meno sconfitte, poi il nome. */
	VALDORSO_API TArray<FValdorsoDuellante> InOrdine(const FValdorsoTorneoSalvato& Torneo);

	/** "1. Aldo (3 vinti, 1 perso) · 2. ..." (i primi Quanti), e il campione della settimana scorsa. */
	VALDORSO_API FString RigaClassifica(const FValdorsoTorneoSalvato& Torneo, int32 Quanti = 3);

	/** Solo sul server, dal dialogo di Livia: vero se l'evento era dei duelli. */
	VALDORSO_API bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo);
}

/** Le sfide e i duelli in corso, e il torneo (solo sul server). */
UCLASS()
class VALDORSO_API UValdorsoDuelliSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UValdorsoDuelliSubsystem* Di(const UObject* Contesto);

	/** Una riga della chat che comincia con "/": vero se era dei duelli (/sfida, /accetto, /rifiuto, /torneo). */
	bool Comando(APlayerController* Chi, const FString& Riga, FString& OutRisposta);

	/** Vero se quei due (i loro corpi) si stanno battendo in duello, adesso. */
	bool InDuello(const AActor* Uno, const AActor* Due) const;

	/** Da ValdorsoCombattimento::Colpisci: il colpo che chiude il duello. */
	void Finito(AActor* Vincitore, AActor* Perdente);

	/** La classifica da leggere (chiude la settimana, se e' cambiata). */
	FString Classifica();

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

private:
	struct FSfida
	{
		TWeakObjectPtr<APlayerController> Da;
		TWeakObjectPtr<APlayerController> A;
		double Scade = 0.0;
	};

	struct FDuello
	{
		TWeakObjectPtr<APlayerController> Uno;
		TWeakObjectPtr<APlayerController> Due;
		FVector Centro = FVector::ZeroVector;
		/** (17/12) Quanto ci si puo' allontanare dal centro una volta partiti: il recinto, o il cerchio intorno a Livia. */
		float Raggio = ValdorsoDuelli::RaggioArena;
		double Via = 0.0;
		bool bPartito = false;
	};

	bool Server() const;
	bool Impegnato(const APlayerController* Chi) const;
	void Chiudi(int32 Indice, APlayerController* Vincitore, APlayerController* Perdente, const FString& Come);
	void Settimana();
	void Carica();
	void Salva();
	FString File() const;

	TArray<FSfida> Sfide;
	TArray<FDuello> Duelli;
	FValdorsoTorneoSalvato Torneo;
	bool bCaricato = false;
	float Conto = 0.f;
};
