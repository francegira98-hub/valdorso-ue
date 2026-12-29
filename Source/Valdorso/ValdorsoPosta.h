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
// (28/12 notte, voce «Contratti, debiti e prestiti») I FOGLI: da Gemma si scrivono anche prestiti e accordi.
// - Prestito: chi presta propone una somma (Lucio) e una scadenza (giorni); i soldi li tiene subito Gemma. Se l'altro
//   accetta, li ritrova da Gemma e da quel momento ha un debito; restituisce da Gemma, anche a rate. Se rifiuta, o chi
//   presta annulla prima, i soldi tornano a chi li aveva messi. Passata la scadenza il debito e' "scaduto" e si vede.
// - Accordo: un testo con le due firme (i due sigilli), come prova di un patto fra due coloni.
// - La CASSA di Gemma: tutti i soldi che spettano a qualcuno (prestiti accettati, rate, rimborsi) aspettano da lei;
//   si ritirano da soli quando si apre la posta (anche per chi non era nella valle quando sono arrivati).
// (29/12, voce «Lettere al futuro») Una lettera puo' partire per il futuro: Gemma la tiene chiusa nella cassetta e la
// consegna fra un giorno, una settimana, un mese o un anno. Chi la riceve non sa che sta arrivando (il corriere non
// la conta); chi la scrive ne puo' avere al massimo FuturoMassime in attesa.
// (29/12, voce «Scrivano e corriere») Due Arti della Loggia (ValdorsoArti.h):
// - SCRIVANI (abilita' Studio): da Garzone scrivono in bella grafia (chi riceve lo legge), da Lavorante registrano gli
//   accordi come un notaio; aprendo una lettera riconoscono meglio i sigilli falsi e la cera rifatta (Occhio). Opere: le
//   lettere in bella grafia mandate ad altri (al massimo OpereScrivanoGiorno al giorno) e gli accordi registrati firmati.
// - CORRIERI (abilita' Atletica): chi scrive puo' mandare la lettera "a mano" (PagaCorriereLucio in piu'): resta nella
//   sacca di Gemma finche' un corriere la prende (al massimo InManoMassime alla volta) e la porta: si consegna da sola
//   quando il corriere arriva vicino a chi la deve ricevere (RaggioConsegna), che la puo' leggere subito, dove si trova.
//   Il corriere prende la paga alla consegna (opera dei corrieri). Se nessuno la prende in SecondiAttesaSacca, o il
//   corriere non la consegna in SecondiConsegna, Gemma la manda col corriere di sempre e rende la paga.
//   Il corriere puo' APRIRLA DI NASCOSTO e risigillarla: chi la riceve, a volte (CeraPercento, di piu' se scrivano), si
//   accorge della cera rifatta. Lo staff lo vede nel registro eventi.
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

	/** (29/12) "in bella grafia, dalla mano di Marta" (vuoto se no), e chi l'ha portata a mano (vuoto se Gemma). */
	UPROPERTY()
	FString Grafia;

	UPROPERTY()
	FString AMano;
};

/** (29/12) Una lettera della sacca dei corrieri, come la vede un colono alla posta. */
USTRUCT()
struct FValdorsoSaccaVista
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;

	/** A chi va, e com'e' il sigillo. */
	UPROPERTY()
	FString A;

	UPROPERTY()
	FString Sigillo;

	/** Vero se ce l'ha lui (l'ha presa), e se l'ha gia' aperta di nascosto. */
	UPROPERTY()
	bool bMia = false;

	UPROPERTY()
	bool bAperta = false;

	/** Entro quando consegnarla ("fra 2 ore"), solo per le sue. */
	UPROPERTY()
	FString Scade;
};

/** (28/12 notte) Un foglio (prestito o accordo) come lo vede un colono. */
USTRUCT()
struct FValdorsoFoglioVista
{
	GENERATED_BODY()

	UPROPERTY()
	FString Id;

	/** 0 prestito, 1 accordo. */
	UPROPERTY()
	uint8 Tipo = 0;

	/** Chi l'ha proposto (chi presta) e l'altro (chi riceve il prestito). */
	UPROPERTY()
	FString Da;

	UPROPERTY()
	FString A;

	/** Vero se il colono che guarda e' Da. */
	UPROPERTY()
	bool bMio = false;

	/** ValdorsoPosta::EStatoFoglio. */
	UPROPERTY()
	uint8 Stato = 0;

	/** Prestito: quanto (Lucio), quanto e' gia' tornato, e la scadenza ("fra 3 giorni", "scaduto da 2 giorni"). */
	UPROPERTY()
	int32 Lucio = 0;

	UPROPERTY()
	int32 Restituito = 0;

	UPROPERTY()
	FString Scadenza;

	UPROPERTY()
	bool bScaduto = false;

	/** Accordo: il testo. Per tutti e due: i sigilli ("cera verde, con la spiga e il nome di Marta"). */
	UPROPERTY()
	FString Testo;

	UPROPERTY()
	FString SigilloDa;

	UPROPERTY()
	FString SigilloA;

	/** (29/12) Lo scrivano che l'ha registrato (vuoto se no). */
	UPROPERTY()
	FString Notaio;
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

	/** (29/12) Quante lettere del colono aspettano il futuro nella cassetta di Gemma. */
	UPROPERTY()
	int32 FuturoTue = 0;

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

	/** (28/12 notte) I fogli (prestiti e accordi) del colono, dal piu' nuovo. */
	UPROPERTY()
	TArray<FValdorsoFoglioVista> Fogli;

	/** (29/12) La sacca dei corrieri: quelle da portare e quelle che ha in mano lui; e la paga di una consegna. */
	UPROPERTY()
	TArray<FValdorsoSaccaVista> Sacca;

	UPROPERTY()
	FString PagaCorriere;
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

	/** (29/12) La bella grafia e chi l'ha portata a mano (come nella vista), e se si e' notata la cera rifatta. */
	UPROPERTY()
	FString Grafia;

	UPROPERTY()
	FString AMano;

	UPROPERTY()
	bool bCeraRifatta = false;

	/** (29/12) Vero se e' il corriere che la apre di nascosto. */
	UPROPERTY()
	bool bDiNascosto = false;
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
	/** (29/12) Lettera al futuro (non conta fra quelle per strada). */
	bool bFuturo = false;
	/** (28/12 notte) Sigillata con un anello falso: chi riceve la vede firmata da Firma (Da resta chi l'ha scritta). */
	FString Firma;
	/** (29/12) Lo scrivano che l'ha scritta in bella grafia (vuoto se no). */
	FString Scrivano;
	/** (29/12) La sacca dei corrieri: in sacca (a mano), chi la porta e da quando, la paga tenuta da Gemma, se il
	 *  corriere l'ha aperta di nascosto, e chi l'ha consegnata. */
	bool bASacca = false;
	FString Corriere;
	int64 PresaUtc = 0;
	int32 PagaCorriere = 0;
	bool bRisigillata = false;
	FString ConsegnataDa;
};

/** (28/12 notte) Un foglio nel registro. */
struct FValdorsoFoglio
{
	FString Id;
	uint8 Tipo = 0;
	FString Da;
	FString A;
	uint8 Stato = 0;
	int32 Lucio = 0;
	int32 Restituito = 0;
	int64 ScrittoUtc = 0;
	int64 ScadenzaUtc = 0;
	FString Testo;
	/** Chi ha buttato la sua copia (quando l'hanno buttata tutti e due, il foglio sparisce). */
	bool bButtatoDa = false;
	bool bButtatoA = false;
	/** (29/12) Lo scrivano che l'ha registrato (vuoto se no). */
	FString Notaio;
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
	/** (28/12 notte) I prestiti e gli accordi, e la cassa di Gemma (nome in minuscolo -> Lucio da ritirare). */
	TArray<FValdorsoFoglio> Fogli;
	TMap<FString, int32> Cassa;
	/** (29/12) Le opere degli scrivani che aspettano di essere date (accordi registrati firmati quando lui non c'era). */
	TMap<FString, int32> OpereDaDare;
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
	VALDORSO_API bool SiNota(const FValdorsoLettera& Lettera, int32 Occhio = 0);
	/** Spedisce con l'anello falso di Da (senza controlli: prima PercheNo). Falso se Da non ha un anello falso. */
	VALDORSO_API bool ScriviFalsa(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso,
		FString& OutId, int32 Giorni = 0);

	/** (28/12 notte) I fogli: tipi, stati e regole. */
	enum EStatoFoglio : uint8 { FoglioProposto = 0, FoglioAttivo = 1, FoglioRifiutato = 2, FoglioSaldato = 3, FoglioAnnullato = 4 };
	inline constexpr uint8 FoglioPrestito = 0;
	inline constexpr uint8 FoglioAccordo = 1;
	inline constexpr int32 PrestitoMassimoLucio = 2000;     // 100 Aureus
	inline constexpr int32 GiorniMassimi = 30;
	inline constexpr int32 FogliAperti = 6;                  // proposti o attivi, per colono
	inline constexpr int32 AccordoLunghezza = 800;

	/** Perche' Da non puo' proporre il foglio ad A (vuoto se puo'). Le monete le guarda chi chiama. */
	VALDORSO_API FText PercheNoFoglio(const FValdorsoPostaRegistro& Registro, uint8 Tipo, const FString& Da, const FString& A,
		bool bDestinatarioEsiste, int32 Lucio, int32 Giorni, const FString& Testo);
	/** Propone il foglio (senza controlli: prima PercheNoFoglio). Per un prestito i soldi li ha gia' presi chi chiama. */
	VALDORSO_API FString Proponi(FValdorsoPostaRegistro& Registro, uint8 Tipo, const FString& Da, const FString& A, int32 Lucio,
		int32 Giorni, const FString& Testo, int64 Adesso);
	/** Il foglio Id, se Nome e' una delle due parti (nullptr se no). */
	VALDORSO_API FValdorsoFoglio* FoglioDi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome);
	/** A accetta (un prestito: i soldi vanno nella sua cassa). Falso se non tocca a lui. */
	VALDORSO_API bool Accetta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso);
	/** A rifiuta, o Da annulla prima che l'altro accetti: un prestito torna nella cassa di Da. */
	VALDORSO_API bool Rifiuta(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome);
	VALDORSO_API bool Annulla(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome);
	/** Quanto Nome deve ancora restituire sul prestito Id (0 se niente). */
	VALDORSO_API int32 Debito(const FValdorsoFoglio& Foglio);
	/** A restituisce Lucio (gia' presi da chi chiama; al massimo il debito): vanno nella cassa di Da. Torna quanto ha preso. */
	VALDORSO_API int32 Restituisci(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int32 Lucio);
	/** Nome butta la sua copia (non di un foglio aperto). */
	VALDORSO_API bool ButtaCopia(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome);
	/** La cassa: aggiungere, e ritirare tutto (torna quanto). */
	VALDORSO_API void InCassa(FValdorsoPostaRegistro& Registro, const FString& Nome, int32 Lucio);
	VALDORSO_API int32 Ritira(FValdorsoPostaRegistro& Registro, const FString& Nome);
	/** Quanti fogli proposti o attivi ha Nome; e i prestiti scaduti in cui Nome deve dei soldi. */
	VALDORSO_API int32 FogliApertiDi(const FValdorsoPostaRegistro& Registro, const FString& Nome);
	VALDORSO_API bool Scaduto(const FValdorsoFoglio& Foglio, int64 Adesso);

	/** Il testo come lo si spedisce: a capo normali, niente caratteri strani, al massimo RigheMassime righe e
	 *  LunghezzaMassima lettere, senza spazi in cima e in fondo. */
	VALDORSO_API FString Pulisci(const FString& Testo);

	/** Perche' Da non puo' scrivere ad A adesso (vuoto se puo'). Il testo gia' pulito. bDestinatarioEsiste: c'e' un
	 *  colono con quel nome. Le monete le guarda chi chiama. */
	VALDORSO_API FText PercheNo(const FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo,
		bool bDestinatarioEsiste, int64 Adesso, int32 Giorni = 0);

	/** (29/12) Le lettere al futuro: fra quanti giorni si puo' consegnare (0 = col corriere, subito), e quante in attesa. */
	inline constexpr int32 GiorniFuturo[] = { 0, 1, 7, 30, 365 };
	inline constexpr int32 NumeroGiorniFuturo = 5;
	inline constexpr int32 FuturoMassime = 3;
	/** Vero se Giorni e' una delle scelte di GiorniFuturo. */
	VALDORSO_API bool GiorniValidi(int32 Giorni);
	/** Quante lettere al futuro di Nome aspettano ancora. */
	VALDORSO_API int32 FuturoDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** Spedisce (senza controlli: prima PercheNo). Il testo viene pulito. OutId: il numero della lettera. La lettera
	 *  parte con il sigillo di Da, se se n'e' fatto uno. */
	VALDORSO_API bool Scrivi(FValdorsoPostaRegistro& Registro, const FString& Da, const FString& A, const FString& Testo, int64 Adesso,
		FString& OutId, int32 Giorni = 0);

	/** Le lettere arrivate per Nome (gli indici nel registro), dalla piu' nuova. */
	VALDORSO_API TArray<int32> Arrivate(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** Quante lettere per Nome sono ancora per strada; quante di Nome sono ancora per strada. */
	VALDORSO_API int32 InViaggioPer(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);
	VALDORSO_API int32 InViaggioDa(const FValdorsoPostaRegistro& Registro, const FString& Nome, int64 Adesso);

	/** La lettera Id, se e' per Nome ed e' arrivata (nullptr se no). */
	VALDORSO_API FValdorsoLettera* Sua(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso);

	/** Apre la lettera (rompe il sigillo la prima volta) e la da' da leggere. Falso se non e' sua. */
	VALDORSO_API bool Leggi(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso, FValdorsoLetteraAperta& Out,
		int32 Occhio = 0);

	/** (29/12) Scrivani e corrieri: le regole (vedi in cima). */
	inline constexpr int32 PagaCorriereLucio = 2;
	inline constexpr int64 SecondiAttesaSacca = 7200;
	inline constexpr int64 SecondiConsegna = 7200;
	inline constexpr int32 InManoMassime = 3;
	inline constexpr float RaggioConsegna = 400.f;
	inline constexpr int32 OpereScrivanoGiorno = 5;
	inline constexpr int32 CeraPercento = 50;
	/** La lettera Id (nullptr se non c'e'). */
	VALDORSO_API FValdorsoLettera* LetteraPerId(FValdorsoPostaRegistro& Registro, const FString& Id);
	/** "in bella grafia, dalla mano di Marta". */
	VALDORSO_API FString Grafia(const FValdorsoLettera& Lettera);
	/** Mette nella sacca dei corrieri la lettera appena scritta (Paga: tenuta da Gemma). */
	VALDORSO_API bool MettiInSacca(FValdorsoPostaRegistro& Registro, const FString& Id, int32 Paga, int64 Adesso);
	/** Le lettere della sacca che nessuno ha preso, e quelle che ha in mano Nome (indici). */
	VALDORSO_API TArray<int32> DaPortare(const FValdorsoPostaRegistro& Registro);
	VALDORSO_API TArray<int32> InManoDi(const FValdorsoPostaRegistro& Registro, const FString& Nome);
	/** Perche' Nome non puo' prendere la lettera Id (vuoto se puo'). */
	VALDORSO_API FText PercheNoPrendi(const FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome);
	VALDORSO_API bool PrendiDallaSacca(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Nome, int64 Adesso);
	/** Il corriere consegna: la lettera arriva adesso. Torna la paga, o -1 se non era sua da consegnare. */
	VALDORSO_API int32 Consegna(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Corriere, int64 Adesso);
	/** Quelle rimaste troppo nella sacca (o in mano a un corriere) partono col corriere di Gemma; la paga torna a chi ha
	 *  scritto (nella cassa). Torna quante. */
	VALDORSO_API int32 RiportaScadute(FValdorsoPostaRegistro& Registro, int64 Adesso);
	/** Il corriere la apre di nascosto (e la risigilla). Falso se non ce l'ha lui. */
	VALDORSO_API bool ApriDiNascosto(FValdorsoPostaRegistro& Registro, const FString& Id, const FString& Corriere, FValdorsoLetteraAperta& Out);
	/** Se chi la apre si accorge della cera rifatta (sempre uguale per la stessa lettera e lo stesso occhio). */
	VALDORSO_API bool NotaCera(const FValdorsoLettera& Lettera, int32 Occhio = 0);
	/** Le opere da dare a uno scrivano: aggiungere, e ritirarle tutte. */
	VALDORSO_API void OperaDaDare(FValdorsoPostaRegistro& Registro, const FString& Nome);
	VALDORSO_API int32 RitiraOpere(FValdorsoPostaRegistro& Registro, const FString& Nome);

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
