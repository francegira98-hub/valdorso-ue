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
// (28/12, voce «I sigilli di ceralacca») Ogni colono puo' farsi un sigillo suo da Gemma: il colore della cera e un
// simbolo (l'orso, la spiga, la torre...). La prima volta e' gratis, poi un anello nuovo costa PrezzoSigillo. Le
// lettere partono con il sigillo di chi le scrive, e chi le riceve vede com'e' fatto («cera verde, con la spiga e il
// nome di Marta»). Senza un sigillo suo, la lettera porta solo il nome, nella cera rossa di Gemma.
// (28/12 notte) I SIGILLI FALSI: un colono puo' farsi incidere di nascosto un anello che copia il sigillo di un altro
// (PrezzoFalsoLucio). Se spedisce "con l'anello falso", chi riceve vede la lettera come se l'avesse scritta l'altro:
// il nome e il sigillo sono i suoi. Il server sa chi l'ha scritta davvero (registro eventi dello staff). Un anello falso
// non e' mai perfetto: aprendo la lettera, a volte (SospettoPercento) si nota che il segno e' inciso male.
// Dopo (le altre voci della 0.2.10): aprire di nascosto, le lettere al futuro,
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

	/** (28/12) Com'e' fatto il sigillo ("cera verde, con la spiga e il nome di Marta"). */
	UPROPERTY()
	FString Sigillo;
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

	/** (28/12) Il sigillo del colono: se ce l'ha, il colore e il simbolo (ValdorsoPosta::ColoriCera, Simboli). */
	UPROPERTY()
	bool bHaSigillo = false;

	UPROPERTY()
	uint8 MioColore = 0;

	UPROPERTY()
	uint8 MioSimbolo = 0;

	/** Quanto costa farsi un sigillo adesso ("gratis" la prima volta). */
	UPROPERTY()
	FString PrezzoSigillo;

	/** (28/12 notte) Di chi e' l'anello falso del colono (vuoto: non ne ha), e quanto costa farsene fare uno. */
	UPROPERTY()
	FString AnelloFalso;

	UPROPERTY()
	FString PrezzoFalso;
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

	/** (28/12) Com'e' fatto il sigillo. */
	UPROPERTY()
	FString Sigillo;

	/** (28/12 notte) Vero se aprendola si e' notato che il sigillo e' falso. */
	UPROPERTY()
	bool bSospetta = false;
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
	/** (28/12) Il sigillo con cui e' partita: colore della cera e simbolo (SenzaSimbolo = solo il nome). */
	uint8 Colore = 0;
	uint8 Simbolo = 255;
	/** (28/12 notte) Sigillata con un anello falso: chi riceve la vede firmata da Firma (Da resta chi l'ha scritta). */
	FString Firma;
};

/** (28/12) Il sigillo di un colono. */
struct FValdorsoSigillo
{
	uint8 Colore = 0;
	uint8 Simbolo = 0;
};

/** Il registro della posta del server. */
struct FValdorsoPostaRegistro
{
	TArray<FValdorsoLettera> Lettere;
	/** (28/12) I sigilli dei coloni, per nome (il nome in minuscolo). */
	TMap<FString, FValdorsoSigillo> Sigilli;
	/** (28/12 notte) Gli anelli falsi: chi (minuscolo) -> di chi e' il sigillo che copia (come sulla tessera). */
	TMap<FString, FString> Falsi;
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

	/** (28/12) I colori della cera e i simboli dei sigilli (nell'ordine dei numeri che viaggiano). */
	inline constexpr int32 NumeroColori = 6;
	inline constexpr int32 NumeroSimboli = 10;
	inline constexpr uint8 SenzaSimbolo = 255;
	/** Un anello nuovo dall'incisore (la prima volta e' gratis). */
	inline constexpr int32 PrezzoSigillo = 20;
	VALDORSO_API FString NomeColore(uint8 Colore);      // "rossa", "verde"...
	VALDORSO_API FString NomeSimbolo(uint8 Simbolo);    // "l'orso", "la spiga"...

	/** Il sigillo di Nome (nullptr se non se n'e' fatto uno). */
	VALDORSO_API const FValdorsoSigillo* SigilloDi(const FValdorsoPostaRegistro& Registro, const FString& Nome);

	/** Si fa (o rifa') il sigillo. Falso se colore o simbolo non esistono. */
	VALDORSO_API bool FaiSigillo(FValdorsoPostaRegistro& Registro, const FString& Nome, uint8 Colore, uint8 Simbolo);

	/** "cera verde, con la spiga e il nome di Marta" (SenzaSimbolo: "cera rossa, con il nome di Marta"). */
	VALDORSO_API FString DescriviSigillo(uint8 Colore, uint8 Simbolo, const FString& Nome);

	/** (28/12 notte) Un anello falso dall'incisore (Lucio), e quante lettere su cento lo tradiscono. */
	inline constexpr int32 PrezzoFalsoLucio = 10;
	inline constexpr int32 SospettoPercento = 30;
	/** Di chi copia il sigillo l'anello falso di Nome (vuoto: nessuno). */
	VALDORSO_API FString AnelloFalsoDi(const FValdorsoPostaRegistro& Registro, const FString& Nome);
	/** Fa l'anello falso: Chi copia il sigillo di Vittima. Falso se e' se stesso o un nome vuoto. */
	VALDORSO_API bool FaiAnelloFalso(FValdorsoPostaRegistro& Registro, const FString& Chi, const FString& Vittima);
	/** Il nome con cui chi riceve vede la lettera (la Firma, se e' falsa). */
	VALDORSO_API const FString& NomeVisto(const FValdorsoLettera& Lettera);
	/** Se questa lettera falsa si fa notare (sempre la stessa risposta per la stessa lettera). */
	VALDORSO_API bool SiNota(const FValdorsoLettera& Lettera);
	/** Spedisce con l'anello falso di Da (senza controlli: prima PercheNo). Falso se Da non ha un anello falso. */
	VALDORSO_API bool ScriviFalsa(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso,
		FString& OutId);

	/** Il testo come lo si spedisce: a capo normali, niente caratteri strani, al massimo RigheMassime righe e
	 *  LunghezzaMassima lettere, senza spazi in cima e in fondo. */
	VALDORSO_API FString Pulisci(const FString& Testo);

	/** Perche' Da non puo' scrivere ad A adesso (vuoto se puo'). Il testo gia' pulito. bDestinatarioEsiste: c'e' un
	 *  colono con quel nome. Le monete le guarda chi chiama. */
	VALDORSO_API FText PercheNo(const FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo,
		bool bDestinatarioEsiste, int64 Adesso);

	/** Spedisce (senza controlli: prima PercheNo). Il testo viene pulito. OutId: il numero della lettera. La lettera
	 *  parte con il sigillo di Da, se se n'e' fatto uno. */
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
