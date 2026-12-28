// Valdorso - Le lettere e la posta (v0.2.10 «Lettere e sigilli», voce 1; 17/12/2026). Scritto da Claude.
// Dalla roadmap ("Le lettere e la posta", "I sigilli di ceralacca") e dal Design ("Lettere sigillate: chi apre una
// lettera rompe la cera, e si vede"; "Lettere e posta: lettere scritte dai giocatori, consegnate dal corriere").
//
// Come funziona (tutto sul server):
// - La posta della valle e' all'osteria di posta: la tiene Gemma (dialogo "Ostessa", risposta "Fammi vedere la posta":
//   evento EventoPosta). Si apre la pergamena della posta (SValdorsoPosta.h): le lettere arrivate per te e, sotto, il
//   foglio per scriverne una.
// - Scrivere: il nome di chi la riceve (quello sulla sua tessera: un colono che esiste, anche se adesso non e' nella
//   valle), il testo (fino a LunghezzaMassima lettere, RigheMassime righe), e PrezzoGhiande per carta, inchiostro,
//   ceralacca e corriere. La lettera parte sigillata con il nome di chi la scrive e arriva dopo SecondiViaggio.
// - Leggere: la prima volta si rompe il sigillo (la lettera resta "aperta" e lo si vede). Le lettere arrivate restano
//   da Gemma finche' non le butti; al massimo CasellaMassima per colono, contando quelle per strada (con la casella piena
//   non se ne spediscono altre).
// - Il registro della posta e' un file del server: Saved/<Server|Solo|Prova>/Posta.json (come le camere e le botteghe),
//   cosi' le lettere aspettano anche chi non e' nel gioco.
// Dopo (le altre voci della 0.2.10): i sigilli dei giocatori e quelli falsi, aprire di nascosto, le lettere al futuro,
// contratti e prestiti, lo scrivano e il corriere come mestieri.

#pragma once

#include "CoreMinimal.h"
#include "ValdorsoPosta.generated.h"

class APawn;
class UWorld;

/** Una riga della casella, cosi' come arriva al PC. */
USTRUCT()
struct FValdorsoLetteraVista
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;

	/** Chi l'ha scritta (il nome sul sigillo). */
	UPROPERTY()
	FString Da;

	/** Quando e' arrivata ("poco fa", "3 ore fa", "ieri"...). */
	UPROPERTY()
	FString Quando;

	/** Vero se il sigillo e' gia' rotto. */
	UPROPERTY()
	bool bAperta = false;
};

/** La posta di un colono. */
USTRUCT()
struct FValdorsoPostaVista
{
	GENERATED_BODY()

	/** Il nome sulla tessera (chi scrive). */
	UPROPERTY()
	FString Nome;

	/** Le lettere arrivate, dalla piu' nuova. */
	UPROPERTY()
	TArray<FValdorsoLetteraVista> Lettere;

	/** Quante lettere per lui sono ancora per strada, e quante sue. */
	UPROPERTY()
	int32 InViaggioPerTe = 0;

	UPROPERTY()
	int32 InViaggioTue = 0;

	/** Quanto costa spedire ("5 ghiande"). */
	UPROPERTY()
	FString Prezzo;

	/** Vero se questa vista risponde a una lettera appena spedita (il foglio si svuota). */
	UPROPERTY()
	bool bSpedita = false;
};

/** Una lettera da leggere (viaggia dal server al PC di chi la riceve). */
USTRUCT()
struct FValdorsoLetteraAperta
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;

	UPROPERTY()
	FString Da;

	UPROPERTY()
	FString A;

	UPROPERTY()
	FString Testo;

	/** Quando e' stata scritta ("ieri"...). */
	UPROPERTY()
	FString Quando;

	/** Vero se il sigillo l'ha rotto adesso, aprendola (la prima volta). */
	UPROPERTY()
	bool bSigilloRottoAdesso = false;
};

/** Una lettera nel registro del server. */
struct FValdorsoLettera
{
	FString Id;
	FString Da;
	FString A;
	FString Testo;
	int64 ScrittaUtc = 0;
	int64 ArrivaUtc = 0;
	bool bAperta = false;
};

/** Il registro della posta del server. */
struct FValdorsoPostaRegistro
{
	TArray<FValdorsoLettera> Lettere;
};

namespace ValdorsoPosta
{
	/** Quanto puo' essere lunga una lettera (lettere e righe). */
	inline constexpr int32 LunghezzaMassima = 1500;
	inline constexpr int32 RigheMassime = 30;
	/** Quante lettere arrivate restano da Gemma per un colono (poi la casella e' piena). */
	inline constexpr int32 CasellaMassima = 20;
	/** Quante lettere un colono puo' avere per strada nello stesso momento. */
	inline constexpr int32 InViaggioMassime = 5;
	/** Il prezzo: carta, inchiostro, ceralacca e corriere (ghiande: ValdorsoMonete.h). */
	inline constexpr int32 PrezzoGhiande = 5;
	/** Quanto ci mette il corriere (secondi veri). */
	inline constexpr int64 SecondiViaggio = 600;
	/** Da quanto lontano da Gemma vale la posta (cm). */
	inline constexpr float RaggioPosta = 1000.f;
	/** Il dialogo di chi tiene la posta, e l'evento della risposta che la apre. */
	inline const TCHAR* DialogoPosta = TEXT("Ostessa");
	inline const TCHAR* EventoPosta = TEXT("Posta");

	/** Il testo come lo si spedisce: a capo normali, niente caratteri strani, al massimo RigheMassime righe e
	 *  LunghezzaMassima lettere, senza spazi in cima e in fondo. */
	VALDORSO_API FString Pulisci(const FString& Testo);

	/** Perche' Da non puo' scrivere ad A adesso (vuoto se puo'). Il testo gia' pulito. bDestinatarioEsiste: c'e' un
	 *  colono con quel nome. Le monete le guarda chi chiama. */
	VALDORSO_API FText PercheNo(const FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo,
		bool bDestinatarioEsiste, int64 Adesso);

	/** Spedisce (senza controlli: prima PercheNo). Il testo viene pulito. OutId: il numero della lettera. */
	VALDORSO_API bool Scrivi(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso,
		FString& OutId);

	/** Le lettere arrivate per Nome (gli indici nel registro), dalla piu' nuova. */
	VALDORSO_API TArray<int32> Arrivate(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** Quante lettere per Nome sono ancora per strada; quante di Nome sono ancora per strada. */
	VALDORSO_API int32 InViaggioPer(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);
	VALDORSO_API int32 InViaggioDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** La lettera Id, se e' per Nome ed e' arrivata (nullptr se no). */
	VALDORSO_API FValdorsoLettera* Sua(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso);

	/** Apre la lettera (rompe il sigillo la prima volta) e la da' da leggere. Falso se non e' sua. */
	VALDORSO_API bool Leggi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso, FValdorsoLetteraAperta& Out);

	/** Butta una lettera arrivata. Falso se non e' sua. */
	VALDORSO_API bool Butta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso);

	/** La posta di Nome, da mandare al PC (Prezzo compreso). */
	VALDORSO_API FValdorsoPostaVista Vista(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** "poco fa", "2 ore fa", "ieri", "5 giorni fa". */
	VALDORSO_API FString Quando(int64 Allora, int64 Adesso);

	/** Il registro come testo JSON, e di nuovo da testo (un testo vuoto o rotto da' un registro vuoto). */
	VALDORSO_API FString RegistroInJson(const FValdorsoPostaRegistro& Registro);
	VALDORSO_API FValdorsoPostaRegistro RegistroDaJson(const FString& Testo);

	/** Solo sul server: il registro di questo mondo, e salvarlo. */
	VALDORSO_API FValdorsoPostaRegistro& Registro(const UWorld* Mondo);
	VALDORSO_API void Salva(const UWorld* Mondo);

	/** Solo sul server: Chi e' vicino a chi tiene la posta (Gemma)? */
	VALDORSO_API bool AllaPosta(const APawn* Chi);
}
