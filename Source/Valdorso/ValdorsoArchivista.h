// Valdorso - L'archivista: custodisce account e inviti sul server.
// Scritto da Claude il 03/10/2026 (v0.1.2, passo 2.1).
//
// Dove: Saved/Server/Archivio sul server (mai su GitHub).
//   Account/<Id>.json   un file per account, con .bak1 e .bak2 (le due versioni precedenti)
//   Inviti.json         i codici d'invito (solo la loro impronta), con le stesse copie
//   Registro_accessi.log ogni accesso, errore e azione dell'Amministratrice, con data e indirizzo
//
// Regole principali:
//   - il server tiene solo l'impronta delle password (ValdorsoSicurezza), calcolata fuori dal filo principale;
//   - 5 password sbagliate bloccano l'account (15 min, poi 30, 60... fino a 24 ore);
//   - 20 errori in 10 minuti dallo stesso indirizzo lo bloccano per 30 minuti;
//   - un codice d'invito vale una volta e scade (14 giorni se non si dice altro);
//   - il primo account creato sul server diventa Amministratore.
//
// Tutte le chiamate si fanno sul filo principale del server; le risposte arrivano sempre sul filo principale.
// I comandi della console sono in ValdorsoArchivistaComandi.cpp.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tasks/Pipe.h"
#include "Tasks/Task.h"
#include "Containers/Ticker.h"
#include "ValdorsoRegistro.h"
#include "ValdorsoTaccuinoDati.h"
#include "ValdorsoZainoDati.h"
#include "ValdorsoTessera.h"
#include "ValdorsoGildaDati.h"
#include "ValdorsoAbilitaDati.h"
#include "ValdorsoPermessi.h"
#include "ValdorsoArchivista.generated.h"

UENUM(BlueprintType)
enum class EValdorsoRuolo : uint8
{
	Giocatore,
	Staff,
	Amministratore
};

UENUM(BlueprintType)
enum class EValdorsoStatoAccount : uint8
{
	Attivo,
	Sospeso,
	Bandito
};

// ScriptName: per Python il nome deve essere diverso da quello di FValdorsoEsitoAccount (avviso di LogPython).
UENUM(BlueprintType, meta = (ScriptName = "ValdorsoTipoEsitoAccount"))
enum class EValdorsoEsitoAccount : uint8
{
	Ok,
	OkDeveCambiarePassword,
	CredenzialiSbagliate,
	TroppiTentativi,
	AccountSospeso,
	AccountBandito,
	InvitoNonValido,
	NomeNonValido,
	NomeGiaUsato,
	PasswordDebole,
	ServerOccupato,
	ErroreInterno,
	/** Il biglietto del rientro senza password non vale (scaduto, già usato, server riavviato): serve la password. */
	RientroNonValido
};

/** Un account, così come sta nel suo file. Le date sono secondi Unix (UTC). */
USTRUCT()
struct FValdorsoAccount
{
	GENERATED_BODY()

	/** Versione del formato del file: se un giorno cambia, l'archivista sa come aggiornarlo. */
	UPROPERTY()
	int32 VersioneSchema = 1;

	/** Quante volte il file è stato scritto. */
	UPROPERTY()
	int64 Versione = 0;

	UPROPERTY()
	FString Id;

	/** Il nome come l'ha scritto il giocatore. */
	UPROPERTY()
	FString Nome;

	/** Il nome in minuscolo: due account non possono differire solo per le maiuscole. */
	UPROPERTY()
	FString NomeChiave;

	UPROPERTY()
	FString Algoritmo;

	UPROPERTY()
	int32 Iterazioni = 0;

	/** Sale e impronta della password, in Base64. */
	UPROPERTY()
	FString Sale;

	UPROPERTY()
	FString Impronta;

	UPROPERTY()
	EValdorsoRuolo Ruolo = EValdorsoRuolo::Giocatore;

	/** (10/11) I permessi dello Staff (ValdorsoPermessi.h); l'Amministratore li ha tutti, il Giocatore nessuno. */
	UPROPERTY()
	int32 Permessi = ValdorsoPermessi::DiSerieStaff;

	UPROPERTY()
	EValdorsoStatoAccount Stato = EValdorsoStatoAccount::Attivo;

	UPROPERTY()
	FString MotivoStato;

	UPROPERTY()
	int64 SospesoFino = 0;

	UPROPERTY()
	int32 TentativiFalliti = 0;

	/** Blocchi per troppi tentativi uno dopo l'altro: ognuno dura il doppio del precedente. */
	UPROPERTY()
	int32 BlocchiDiFila = 0;

	UPROPERTY()
	int64 BloccatoFino = 0;

	/** Vero dopo un reset dall'Amministratrice: al prossimo accesso si sceglie una password nuova. */
	UPROPERTY()
	bool bDeveCambiarePassword = false;

	UPROPERTY()
	int64 CreatoIl = 0;

	UPROPERTY()
	int64 UltimoAccesso = 0;

	UPROPERTY()
	int64 PasswordCambiataIl = 0;

	/** L'indizio dell'invito usato (per esempio VALD-7K3P) e chi l'aveva creato. */
	UPROPERTY()
	FString InvitoUsato;

	UPROPERTY()
	FString InvitatoDa;

	/** Codici di recupero: le impronte di quelli non ancora usati, il sale e quando sono stati creati. */
	UPROPERTY()
	TArray<FString> CodiciRecupero;

	UPROPERTY()
	FString SaleRecupero;

	UPROPERTY()
	int64 CodiciCreatiIl = 0;

	/** (30/11, v0.2.8) L'email dell'account: si scrive solo quando e' verificata (ImpostaEmail + VerificaEmail). */
	UPROPERTY()
	FString Email;

	UPROPERTY()
	bool bEmailVerificata = false;

	/** Gli Id dei personaggi (fino a 3, passo 3 della v0.1.2). */
	UPROPERTY()
	TArray<FString> Personaggi;

	/** L'ultimo personaggio giocato: il rientro senza password torna con lui. */
	UPROPERTY()
	FString UltimoPersonaggio;

	/** Note dello staff, con data e autore. I giocatori non le vedono. */
	UPROPERTY()
	TArray<FString> NoteStaff;
};

/**
 * Un personaggio, così come sta nel suo file (Saved/Server/Archivio/Personaggi/<Id>.json).
 * Passo 3 della v0.1.2: nome, luogo e statistiche. Versione 2 (passo 4.1, 05/10): il Registro di Val d'Orso.
 * I file della versione 1 si leggono uguali (il registro resta vuoto, da compilare al primo ingresso).
 */
USTRUCT()
struct FValdorsoPersonaggio
{
	GENERATED_BODY()

	UPROPERTY()
	int32 VersioneSchema = 2;

	UPROPERTY()
	int64 Versione = 0;

	UPROPERTY()
	FString Id;

	UPROPERTY()
	FString AccountId;

	UPROPERTY()
	FString Nome;

	UPROPERTY()
	int64 CreatoIl = 0;

	UPROPERTY()
	int64 UltimoGioco = 0;

	/** Secondi di gioco in tutto. */
	UPROPERTY()
	int64 TempoDiGioco = 0;

	/** Dove si trova: la mappa (per ora sempre quella del server) e il punto. Vuoto = al punto di partenza. */
	UPROPERTY()
	FString Mappa;

	UPROPERTY()
	bool bHaPosizione = false;

	UPROPERTY()
	FVector Posizione = FVector::ZeroVector;

	UPROPERTY()
	float Direzione = 0.f;

	/** Le statistiche al momento del salvataggio (negative = non ancora salvate: valori di partenza). */
	UPROPERTY()
	float Salute = -1.f;

	UPROPERTY()
	float Stamina = -1.f;

	UPROPERTY()
	float Mana = -1.f;

	/** Il Registro di Val d'Orso (versione 2). */
	UPROPERTY()
	FValdorsoRegistro Registro;

	/** (07/11) Il taccuino di viaggio: i luoghi scoperti e le iscrizioni lette (ValdorsoTaccuinoDati.h). Lo tiene il
	 *  server; nei file di prima manca e si legge vuoto (non serve cambiare VersioneSchema). */
	UPROPERTY()
	FValdorsoTaccuino Taccuino;

	/** (08/11) Lo zaino: gli oggetti, gli Aureus e la barra delle azioni (ValdorsoZainoDati.h). Nei file di prima
	 *  manca: si legge vuoto, e al primo ingresso il colono riceve quello che ha portato con sé. */
	UPROPERTY()
	FValdorsoZaino Zaino;

	/** (09/11) La tessera del colono (ValdorsoTessera.h): numero, qualifica, timbri. Nei file di prima manca: si
	 *  rilascia al primo ingresso. */
	UPROPERTY()
	FValdorsoTessera Tessera;

	/** (10/11) La Gilda: i punti, gli incarichi presi (ValdorsoGildaDati.h). Nei file di prima manca: si comincia da zero. */
	UPROPERTY()
	FValdorsoGildaColono Gilda;

	/** (10/11, scheletro della v0.1.5) Le abilita' che salgono usandole (ValdorsoAbilitaDati.h). Nei file di prima manca:
	 *  si comincia da zero, con i vantaggi del Registro. */
	UPROPERTY()
	FValdorsoAbilitaColono Abilita;
};

/** Quello che il giocatore vede nella scelta del personaggio (viaggia dal server al client). */
USTRUCT(BlueprintType)
struct FValdorsoPersonaggioBreve
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString Id;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString Nome;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	int64 UltimoGioco = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	int64 TempoDiGioco = 0;

	/** Falso finché il registro non è firmato (allora Entra apre il Registro). */
	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	bool bRegistroFirmato = false;

	/** (05/10) Per il ritratto nella scelta del personaggio: "uomo" o "donna" (vuoto se il registro è ancora bianco). */
	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString Sesso;

	/** La chiave della fede (per il colore della luce nel ritratto). */
	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString Fede;

	/** (06/10, passo 4.5) Lo staff chiede di correggere la sua storia, con questo motivo (vuoto se no). */
	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString RichiestaStaff;

	/** (06/10, passo 4.4) L'aspetto, per il ritratto nella scelta del personaggio (una ventina di byte). */
	UPROPERTY()
	FValdorsoAspetto Aspetto;

	/** (09/11) Chi è, in una riga: "Contadina, 27 anni · Nereia · presso: Mulino" (vuoto se il registro è ancora bianco). */
	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Personaggio")
	FString Descrizione;
};

/** Un nome di personaggio cancellato, riservato fino a una data. */
USTRUCT()
struct FValdorsoNomeRiservato
{
	GENERATED_BODY()

	UPROPERTY()
	FString Scheletro;

	UPROPERTY()
	int64 Fino = 0;
};

/** Il file NomiRiservati.json. */
USTRUCT()
struct FValdorsoNomiRiservati
{
	GENERATED_BODY()

	UPROPERTY()
	int32 VersioneSchema = 1;

	UPROPERTY()
	int64 Versione = 0;

	UPROPERTY()
	TArray<FValdorsoNomeRiservato> Nomi;
};

/** Un codice d'invito. Il codice vero non si salva: solo la sua impronta e l'inizio (l'indizio). */
USTRUCT()
struct FValdorsoInvito
{
	GENERATED_BODY()

	UPROPERTY()
	FString ImprontaCodice;

	UPROPERTY()
	FString Indizio;

	UPROPERTY()
	FString CreatoDa;

	UPROPERTY()
	int64 CreatoIl = 0;

	UPROPERTY()
	int64 ScadeIl = 0;

	UPROPERTY()
	FString UsatoDa;

	UPROPERTY()
	int64 UsatoIl = 0;

	UPROPERTY()
	bool bRevocato = false;

	UPROPERTY()
	FString Nota;
};

/** Il file Inviti.json. */
USTRUCT()
struct FValdorsoArchivioInviti
{
	GENERATED_BODY()

	UPROPERTY()
	int32 VersioneSchema = 1;

	UPROPERTY()
	int64 Versione = 0;

	UPROPERTY()
	TArray<FValdorsoInvito> Inviti;
};

/** La risposta dell'archivista a un giocatore. Il messaggio è già pronto da mostrare. */
USTRUCT(BlueprintType)
struct FValdorsoEsitoAccount
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Account")
	EValdorsoEsitoAccount Esito = EValdorsoEsitoAccount::ErroreInterno;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Account")
	FString Messaggio;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Account")
	FString AccountId;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Account")
	FString Nome;

	UPROPERTY(BlueprintReadOnly, Category = "Valdorso|Account")
	EValdorsoRuolo Ruolo = EValdorsoRuolo::Giocatore;

	/** Solo quando ne nascono di nuovi (primo ingresso, account senza codici, codici finiti): da mostrare una volta. */
	UPROPERTY()
	TArray<FString> CodiciRecupero;

	/** Quanti codici di recupero restano (dopo un recupero), -1 se non serve dirlo. */
	UPROPERTY()
	int32 CodiciRimasti = -1;

	bool Riuscito() const
	{
		return Esito == EValdorsoEsitoAccount::Ok || Esito == EValdorsoEsitoAccount::OkDeveCambiarePassword;
	}
};

UCLASS()
class VALDORSO_API UValdorsoArchivista : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	using FRisposta = TFunction<void(const FValdorsoEsitoAccount&)>;

	/** L'archivista del server di questo mondo (nullo su un client). */
	static UValdorsoArchivista* Di(const UObject* Contesto);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- Giocatori ---------------------------------------------------------------------------------

	/** Primo ingresso: crea l'account con un codice d'invito. Indirizzo = da dove arriva la richiesta. */
	void CreaAccount(const FString& CodiceInvito, const FString& Nome, const FString& Password, const FString& Indirizzo, FRisposta Risposta);

	/** Accesso con nome e password. */
	void Accedi(const FString& Nome, const FString& Password, const FString& Indirizzo, FRisposta Risposta);

	/**
	 * Il giocatore ha scritto i codici di recupero appena mostrati: da adesso valgono (e si salvano).
	 * Finché non conferma restano in attesa, solo in memoria: se il collegamento cade prima, al prossimo accesso
	 * ne riceve di nuovi (così non succede mai di avere codici salvati che nessuno ha visto).
	 */
	void ConfermaCodiciRecupero(const FString& AccountId);

	/** Password dimenticata: nome, un codice di recupero e la password nuova. Il codice si consuma. */
	void RecuperaConCodice(const FString& Nome, const FString& Codice, const FString& Nuova, const FString& Indirizzo, FRisposta Risposta);

	/** Cambio della password (anche quella temporanea dopo un reset). */
	void CambiaPassword(const FString& Nome, const FString& Attuale, const FString& Nuova, const FString& Indirizzo, FRisposta Risposta);

	// --- Rientro senza password (v0.1.2) -----------------------------------------------------------
	// Chi è entrato riceve un biglietto: 32 byte casuali, che il gioco tiene solo in memoria. Se il collegamento
	// si interrompe, entro 15 minuti il gioco rientra da solo mostrando il biglietto. Il server tiene solo
	// l'impronta del biglietto, e solo in memoria: un riavvio del server li annulla tutti (si rientra con la password).
	// Un biglietto vale una volta; a ogni rientro se ne dà uno nuovo. Un account ha al massimo un biglietto.

	/** Un biglietto nuovo per l'account (annulla quello vecchio). Vale finché si è collegati, poi 15 minuti. Vuoto se non riesce. */
	FString CreaBiglietto(const FString& AccountId);

	/** Rientro con il biglietto: risponde subito (niente calcoli lenti). */
	void RientraConBiglietto(const FString& Biglietto, const FString& Indirizzo, FRisposta Risposta);

	/** Annulla il biglietto dell'account (password reimpostata, sospensione, bando). */
	void AnnullaBiglietto(const FString& AccountId);

	// --- Collegamenti (un solo collegamento per account, usato dal passo 2.3) ----------------------

	/** Segna l'account come collegato. Falso se lo era già. */
	bool SegnaCollegato(const FString& AccountId);
	void SegnaScollegato(const FString& AccountId);
	bool ECollegato(const FString& AccountId) const { return Collegati.Contains(AccountId); }

	// --- Amministrazione (rispondono con un testo per la console) ----------------------------------

	FString CreaInvito(int32 Giorni, const FString& Autore, const FString& Nota, FString& OutCodice);
	FString ElencoInviti() const;
	FString RevocaInvito(const FString& Indizio, const FString& Autore);

	FString ElencoAccount() const;
	FString InfoAccount(const FString& Nome) const;
	FString ImpostaRuolo(const FString& Nome, const FString& Ruolo, const FString& Autore);

	/** (10/11) I permessi veri dell'account con quel nome (ValdorsoPermessi.h): tutti all'Amministratore, nessuno al
	 *  Giocatore (e a chi non c'e'). */
	int32 PermessiDi(const FString& Nome) const;

	/** (10/11) Cambia i permessi di uno Staff (Lista: "gilda,bacheche", "tutti", "nessuno"). */
	FString ImpostaPermessi(const FString& Nome, const FString& Lista, const FString& Autore);

	/** (10/11) Il ruolo dell'account con quel nome (Giocatore se non c'e'). */
	EValdorsoRuolo RuoloDi(const FString& Nome) const;
	FString ReimpostaPassword(const FString& Nome, const FString& Autore);
	FString Sospendi(const FString& Nome, int32 Ore, const FString& Motivo, const FString& Autore);
	FString Banna(const FString& Nome, const FString& Motivo, const FString& Autore);
	FString Riattiva(const FString& Nome, const FString& Autore);
	FString Sblocca(const FString& Nome, const FString& Autore);
	FString AggiungiNota(const FString& Nome, const FString& Nota, const FString& Autore);

	// --- Personaggi (v0.1.2, passo 3) ---------------------------------------------------------------

	/** I personaggi dell'account, in ordine di creazione. */
	TArray<FValdorsoPersonaggioBreve> ElencoPersonaggi(const FString& AccountId) const;

	/** Crea un personaggio. Vuoto se riuscito (OutId = il nuovo Id), altrimenti il motivo da mostrare. */
	FString CreaPersonaggio(const FString& AccountId, const FString& Nome, FString& OutId);

	/** Cancella un personaggio dell'account (Conferma = il suo nome riscritto). Il nome resta riservato 30 giorni. */
	FString CancellaPersonaggio(const FString& AccountId, const FString& PersonaggioId, const FString& Conferma, const FString& Autore);

	/** Il personaggio, solo se è dell'account. */
	FValdorsoPersonaggio* TrovaPersonaggio(const FString& AccountId, const FString& PersonaggioId);

	/** Salva il personaggio (luogo, statistiche, tempo di gioco); se bGiocato, lo segna come ultimo giocato. */
	void SalvaPersonaggio(FValdorsoPersonaggio& Dati, bool bGiocato = true);

	/**
	 * Il Registro di Val d'Orso: salva le risposte (bozza) o, con bFirma, le controlla tutte e firma.
	 * Vuoto se riuscito (OutSalvato = il registro come è ora sul server), altrimenti il motivo.
	 */
	FString SalvaRegistro(const FString& AccountId, const FString& PersonaggioId, const FValdorsoRegistro& Proposto, bool bFirma, FValdorsoRegistro& OutSalvato);

	/**
	 * (06/10, passo 4.5) Lo staff chiede di correggere La tua storia di un personaggio (con il motivo, che il giocatore
	 * legge). Il personaggio non entra finché la storia non è corretta. Vuoto se riuscito, altrimenti il motivo.
	 */
	FString ChiediCorrezioneStoria(const FString& NomePersonaggio, const FString& Motivo);

	/** Un personaggio per nome (per la console dello staff). */
	FValdorsoPersonaggio* PersonaggioPerNome(const FString& Nome);

	/** Per la console: il registro di un personaggio, con il racconto e la sua storia. */
	FString RegistroTesto(const FString& NomePersonaggio);

	/** L'ultimo personaggio giocato dall'account (vuoto se nessuno o non esiste più). */
	FString UltimoPersonaggio(const FString& AccountId) const;

	/** Per la console: l'elenco dei personaggi di un account, per nome dell'account. */
	FString ElencoPersonaggiTesto(const FString& NomeAccount) const;

	// --- Privacy (v0.1.2) ---------------------------------------------------------------------------

	/**
	 * Cancella un account per sempre: il suo file con le copie, il biglietto del rientro; negli inviti, negli
	 * altri account e nel registro il nome diventa "[account cancellato]". Conferma = il nome riscritto.
	 * Un Amministratore non si cancella (prima si cambia il ruolo). Chi chiama scollega prima il giocatore.
	 */
	FString CancellaAccount(const FString& Nome, const FString& Conferma, const FString& Autore);

	// --- (30/11, v0.2.8 voce 2) L'email dell'account e il recupero della password via email -------------
	// Il server non spedisce: scrive ogni lettera in Saved/Server/Posta/InUscita (un .json) e il postino
	// (Tools/Postino.cmd) la spedisce da valdorsogame@gmail.com. I codici di 6 cifre stanno solo in memoria (impronta),
	// valgono 30 minuti e una volta sola, 5 tentativi; al massimo 3 email l'ora per account.

	/** Password dimenticata: se l'account ha un'email verificata, le manda un codice per "Ho perso la password".
	 *  Risponde sempre con lo stesso messaggio, che l'account esista o no (non si scopre chi ha un'email). */
	FString ChiediCodiceEmail(const FString& Nome, const FString& Indirizzo);

	/** In gioco: aggiunge o cambia l'email dell'account e le manda un codice per verificarla. L'email vale (e si salva)
	 *  solo dopo VerificaEmail. Vero se la lettera e' partita; OutMessaggio e' sempre da mostrare. */
	bool ImpostaEmail(const FString& AccountId, const FString& Email, const FString& Indirizzo, FString& OutMessaggio);

	/** In gioco: il codice arrivato all'email nuova. Vero se e' giusto (da adesso l'email e' quella dell'account). */
	bool VerificaEmail(const FString& AccountId, const FString& Codice, const FString& Indirizzo, FString& OutMessaggio);

	/** Per la schermata "La tua email": l'email (mascherata), se e' verificata, e quella in attesa del codice. */
	void StatoEmail(const FString& AccountId, FString& OutEmail, bool& bOutVerificata, FString& OutInAttesa) const;

	/** Forma di un'email: una @, qualcosa prima, un dominio con un punto, niente spazi, al massimo 254 caratteri. */
	static bool EmailValida(const FString& Email);

	/** f***@gmail.com: per mostrarla senza scriverla tutta. */
	static FString Mascherata(const FString& Email);

	/** Oscura gli indirizzi IP più vecchi di 30 giorni nel registro (all'avvio e poi ogni 6 ore, da solo). */
	void PulisciRegistro();

	int32 NumeroAccount() const { return Account.Num(); }

	// --- (09/11, v0.1.4 passo 4.2) Gioca da solo ------------------------------------------------------

	/**
	 * "Esplora da solo": l'archivio passa alla cartella del gioco da solo (Saved/Solo/Archivio, separata da quella del
	 * server, anche se sono sullo stesso PC) e c'e' sempre un account locale, senza password ("Colono"). Restituisce il
	 * suo Id (OutNome il nome). Si puo' chiamare piu' volte: la seconda volta non ricarica niente.
	 */
	FString ApriArchivioSolo(FString& OutNome);

	/** Vero se l'archivio e' quello del gioco da solo. */
	bool ArchivioSolo() const { return bArchivioSolo; }

	/** Il nome dell'account del gioco da solo. */
	static const TCHAR* NomeAccountSolo;

	/** L'account del gioco da solo, appena nato (senza password: si entra solo da questo PC, senza rete). */
	static FValdorsoAccount NuovoAccountSolo(int64 Ora);

	/** L'Id dell'account con questo nome (vuoto se non c'è). */
	FString IdDi(const FString& Nome) const;

private:
	/** Un calcolo lento da fare fuori dal filo principale; restituisce il seguito da eseguire sul filo principale. */
	using FCalcolo = TFunction<TFunction<void()>()>;

	struct FContoIndirizzo
	{
		int32 Errori = 0;
		int64 Inizio = 0;
		int64 BloccatoFino = 0;
	};

	// Caricamento e scrittura
	void CaricaTutto();
	void SalvaAccount(FValdorsoAccount& Dati);
	void SalvaInviti();
	void Scrivi(const FString& Percorso, const FString& Testo);
	void Annota(const FString& Riga);

	// Calcoli in coda
	bool Accoda(FCalcolo Calcolo);
	void Avvia(FCalcolo Calcolo);
	void CalcoloFinito();

	// Seguiti sul filo principale
	void ConcludiAccesso(const FString& Chiave, const FString& Indirizzo, bool bGiusta,
		const FString& NuovoSale, const FString& NuovaImpronta, int32 NuoveIterazioni, FRisposta Risposta);
	void ConcludiCreazione(const FString& Nome, const FString& ImprontaCodice, const FString& Indirizzo, bool bCalcoloOk,
		const FString& Sale, const FString& Impronta, int32 Iterazioni, FRisposta Risposta);
	void ConcludiCambio(const FString& Chiave, const FString& Indirizzo, bool bGiusta,
		const FString& Sale, const FString& Impronta, int32 Iterazioni, FRisposta Risposta);

	// Tentativi
	bool IndirizzoBloccato(const FString& Indirizzo, int64 Ora, int64& OutSecondiRimasti) const;
	void ErroreDaIndirizzo(const FString& Indirizzo, int64 Ora);
	void ErroreSullAccount(FValdorsoAccount& Dati, const FString& Indirizzo, int64 Ora);

	/** 8 codici nuovi per l'account, in attesa di conferma: restituisce i codici da mostrare, nella forma XXXX-XXXX-XXXX-XXXX. */
	TArray<FString> CreaCodiciRecupero(const FValdorsoAccount& Dati);

	/** Codici mostrati e non ancora confermati: account -> sale e impronte. */
	struct FCodiciInAttesa
	{
		FString Sale;
		TArray<FString> Impronte;
	};
	TMap<FString, FCodiciInAttesa> CodiciInAttesa;

	FValdorsoInvito* TrovaInvitoValido(const FString& ImprontaCodice, int64 Ora);
	FValdorsoAccount* TrovaAccount(const FString& Nome);
	const FValdorsoAccount* TrovaAccount(const FString& Nome) const;

	/** (09/11) L'archivio del gioco da solo (ApriArchivioSolo). */
	bool bArchivioSolo = false;

	FString Cartella;
	FString CartellaAccount;
	FString CartellaPersonaggi;
	FString FileNomiRiservati;

	/** I personaggi, per Id. */
	TMap<FString, FValdorsoPersonaggio> Personaggi;

	/** I nomi dei personaggi, per scheletro (-> Id del personaggio). */
	TMap<FString, FString> NomiPersonaggi;

	FValdorsoNomiRiservati NomiRiservati;

	void SalvaNomiRiservati();
	const FValdorsoAccount* AccountPerId(const FString& AccountId) const;
	FValdorsoAccount* AccountPerId(const FString& AccountId);
	/** Vero se lo scheletro è quello di un membro dello staff (nome dell'account o di un suo personaggio). */
	bool SomigliaAlloStaff(const FString& Scheletro, const FString& AccountId) const;
	FString FileInviti;
	FString FileRegistro;

	/** Gli account, per nome in minuscolo. */
	TMap<FString, FValdorsoAccount> Account;
	FValdorsoArchivioInviti Inviti;

	/** Nomi e inviti prenotati mentre si calcola l'impronta di un account nuovo. */
	TSet<FString> NomiInCreazione;
	TSet<FString> InvitiInUso;

	TMap<FString, FContoIndirizzo> ContiIndirizzi;
	TSet<FString> Collegati;

	/** I biglietti del rientro: impronta SHA-256 del biglietto -> account e scadenza (0 = finché è collegato). */
	struct FBiglietto
	{
		FString AccountId;
		int64 ScadeIl = 0;
	};
	TMap<FString, FBiglietto> Biglietti;

	TArray<FCalcolo> InAttesa;
	int32 InCorso = 0;

	/** Il filo delle scritture: un file alla volta, nell'ordine in cui sono chieste. */
	TUniquePtr<UE::Tasks::FPipe> Scrittore;
	UE::Tasks::FTask UltimaScrittura;

	/** Sale per i calcoli finti sui nomi che non esistono. */
	TArray<uint8> SaleFinto;

	/** (30/11, v0.2.8) Un codice di 6 cifre mandato per email: solo l'impronta, in memoria (un riavvio li annulla). */
	struct FCodiceEmail
	{
		FString Sale;
		FString Impronta;
		int64 ScadeIl = 0;
		int32 Tentativi = 0;
		/** Solo per la verifica: l'email nuova, che diventa quella dell'account quando il codice e' giusto. */
		FString EmailNuova;
	};
	/** Codici per il recupero della password, per nome dell'account (minuscolo). */
	TMap<FString, FCodiceEmail> CodiciEmailRecupero;
	/** Codici per verificare un'email nuova, per Id dell'account. */
	TMap<FString, FCodiceEmail> CodiciEmailVerifica;
	/** Quando sono partite le ultime email di ogni account (per il limite di 3 l'ora). */
	TMap<FString, TArray<int64>> InviiEmail;
	FString CartellaPosta;

	/** Vero se l'account puo' ricevere un'altra email adesso (e la conta). */
	bool PuoMandareEmail(const FString& Chi, int64 Ora);
	/** Un codice nuovo di 6 cifre: restituisce il codice e riempie sale, impronta e scadenza. */
	FString NuovoCodiceEmail(FCodiceEmail& Out, int64 Ora);
	/** Vero se il codice e' quello giusto (confronto a tempo costante). */
	static bool CodiceEmailGiusto(const FCodiceEmail& Atteso, const FString& Codice);
	/** Scrive una lettera per il postino. */
	void ScriviLettera(const FString& A, const FString& Oggetto, const FString& Testo);

	/** Il richiamo ogni 6 ore per PulisciRegistro. */
	FTSTicker::FDelegateHandle ManigliaPulizia;
};
