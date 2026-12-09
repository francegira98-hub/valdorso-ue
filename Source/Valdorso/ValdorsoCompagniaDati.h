// Valdorso - La compagnia: le regole (v0.2.8 voci 8-10, 02/12/2026). Scritto da Claude.
//
// Dalla roadmap: "La compagnia: un patto firmato alla Gilda, da due a sei compagni con un capo; una compagnia sola alla
// volta"; "In compagnia ci si parla a portata di voce, e il bottino lo dividono i compagni"; "Se il capo non divide la
// paga lo si segnala al bancone della Gilda: decide il capo della Gilda".
// Deciso da Fra il 02/12: il foglio del capo vale per tutta la compagnia (le prede dei compagni vicini contano); Lucia
// paga il capo, che divide a mano; tutto si fa da una schermata, al bancone di Lucia.
//
// Qui ci sono solo le regole, senza mondo (le provano i test): chi puo' firmare, invitare, entrare, lasciare; a chi
// passa il comando; come si fanno le parti. I coloni si riconoscono dal nome del personaggio (quello del registro
// eventi). Il mondo (il file, i giocatori collegati, la schermata) sta in ValdorsoCompagnia.h.

#pragma once

#include "CoreMinimal.h"
#include "ValdorsoCompagniaDati.generated.h"

/** (09/12, v0.2.9 voce 12) Una riga del diario della compagnia: quando e che cosa. */
USTRUCT()
struct FValdorsoRigaCompagnia
{
	GENERATED_BODY()

	UPROPERTY()
	int64 Quando = 0;

	UPROPERTY()
	FString Testo;
};

/** Una compagnia: il capo, i compagni (il capo e' il primo), quando hanno firmato. */
USTRUCT()
struct FValdorsoCompagnia
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Numero = 0;

	UPROPERTY()
	FString Capo;

	/** I nomi dei personaggi, capo compreso (il primo). */
	UPROPERTY()
	TArray<FString> Compagni;

	/** Quando e' stato firmato il patto (secondi Unix). */
	UPROPERTY()
	int64 FirmataIl = 0;

	/** (09/12, v0.2.9 voce 11) La fama della compagnia: sale con gli incarichi della Gilda compiuti insieme
	 *  (ValdorsoCompagnia::FamaIncarico); non scende. Il nome che ne viene: ValdorsoCompagnia::NomeFama. */
	UPROPERTY()
	int32 Fama = 0;

	/** (09/12, v0.2.9 voce 12) Il diario della compagnia, alla Gilda: le ultime RigheDiario cose fatte insieme (la
	 *  piu' nuova in fondo). */
	UPROPERTY()
	TArray<FValdorsoRigaCompagnia> Diario;
};

/** Tutte le compagnie della valle, come stanno nel file. */
USTRUCT()
struct FValdorsoCompagnieSalvate
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Versione = 1;

	UPROPERTY()
	int32 ProssimoNumero = 1;

	UPROPERTY()
	TArray<FValdorsoCompagnia> Compagnie;
};

/** Quello che un colono vede della sua compagnia (arriva solo a lui). */
USTRUCT()
struct FValdorsoCompagniaVista
{
	GENERATED_BODY()

	/** La sua compagnia (Numero 0 = non ne ha). */
	UPROPERTY()
	FValdorsoCompagnia Mia;

	/** Un invito in attesa: chi lo ha invitato (vuoto = nessuno). */
	UPROPERTY()
	FString InvitoDa;

	/** I coloni qui vicino che il capo puo' invitare (li manda il server quando si apre il bancone). */
	UPROPERTY()
	TArray<FString> Vicini;

	/** I compagni collegati adesso (per la schermata). */
	UPROPERTY()
	TArray<FString> Presenti;
};

namespace ValdorsoCompagnia
{
	inline constexpr int32 Minimo = 2;
	inline constexpr int32 Massimo = 6;
	/** Quanto devono stare vicini capo e invitato per firmare (cm), e quanto vale un invito (s). */
	inline constexpr float RaggioPatto = 1000.f;
	inline constexpr double SecondiInvito = 120.0;
	/** Entro quanto dal capo le prede dei compagni contano per il suo foglio, e arrivano le parti della paga (cm). */
	inline constexpr float RaggioInsieme = 8000.f;

	/** L'indice della compagnia di quel colono (INDEX_NONE se non ne ha). */
	VALDORSO_API int32 Trova(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome);

	/** Il capo della compagnia di quel colono (vuoto se non ne ha). */
	VALDORSO_API FString CapoDi(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome);

	/** Vero se i due sono nella stessa compagnia. */
	VALDORSO_API bool Insieme(const FValdorsoCompagnieSalvate& Tutte, const FString& Uno, const FString& Altro);

	/** Perche' quel colono non puo' firmare un patto nuovo (vuoto = puo'). */
	VALDORSO_API FText PercheNoFirma(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome);

	/** Firma: nasce una compagnia con lui solo, da capo. Restituisce il numero (0 se non puo'). */
	VALDORSO_API int32 Firma(FValdorsoCompagnieSalvate& Tutte, const FString& Capo, int64 Adesso);

	/** Perche' quel capo non puo' invitare quel colono (vuoto = puo'). */
	VALDORSO_API FText PercheNoInvita(const FValdorsoCompagnieSalvate& Tutte, const FString& Capo, const FString& Invitato);

	/** L'invitato firma: entra nella compagnia con quel numero. Falso se non puo' (piena, sciolta, lui gia' altrove). */
	VALDORSO_API bool Entra(FValdorsoCompagnieSalvate& Tutte, int32 Numero, const FString& Nome);

	/** Lascia (o viene allontanato). Se era il capo comanda il compagno piu' vecchio (OutNuovoCapo); se era l'ultimo la
	 *  compagnia si scioglie (bOutSciolta). Falso se non era in nessuna compagnia. */
	VALDORSO_API bool Lascia(FValdorsoCompagnieSalvate& Tutte, const FString& Nome, FString& OutNuovoCapo, bool& bOutSciolta);

	/** Il capo scioglie la compagnia. Falso se non e' un capo. OutCompagni: chi c'era. */
	VALDORSO_API bool Sciogli(FValdorsoCompagnieSalvate& Tutte, const FString& Capo, TArray<FString>& OutCompagni);

	// --- (09/12, v0.2.9 voci 11 e 12) La fama e il diario della compagnia ---------------------------------------
	// Ogni incarico della Gilda compiuto da un compagno da' fama a tutta la compagnia (di piu' i fogli di grado alto) e
	// una riga nel suo diario, che si legge al bancone di Lucia. Il patto firmato e chi entra o se ne va finiscono nel
	// diario anche loro (li scrive ValdorsoCompagnia.cpp). La fama fa pagare meglio gli incarichi (PremioFama).

	/** Quante righe tiene il diario (le piu' vecchie se ne vanno). */
	inline constexpr int32 RigheDiario = 40;

	/** La fama di un incarico compiuto, dal suo grado (0 Comune 1, 1 Bronzo 2, 2 Argento 4, 3 Oro 8). */
	VALDORSO_API int32 FamaIncarico(int32 Grado);

	/** "Sconosciuta" (meno di 5), "Nota al villaggio" (da 5), "Stimata nella valle" (da 20), "Celebre" (da 50). */
	VALDORSO_API const TCHAR* NomeFama(int32 Fama);

	/** (09/12, deciso da Claude su delega di Fra) Cosa apre la fama: la Gilda paga di piu' gli incarichi a chi sta in una
	 *  compagnia conosciuta: Nota al villaggio +5%, Stimata nella valle +10%, Celebre +15% (arrotondato in giu', almeno 1
	 *  Lucio se il premio c'e'). Restituisce i Lucio in piu' su quella paga. */
	VALDORSO_API int32 PremioFama(int32 Fama, int32 Paga);

	/** Scrive nel diario della compagnia di quel colono e le da' fama (0 = solo la riga). Falso se non ha compagnia. */
	VALDORSO_API bool Annota(FValdorsoCompagnieSalvate& Tutte, const FString& Nome, const FString& Testo, int32 Fama, int64 Adesso);

	/** Le righe del diario da leggere, la piu' nuova per prima ("oggi: ...", "ieri: ...", "3 giorni fa: ..."); al massimo Quante. */
	VALDORSO_API TArray<FString> RigheDelDiario(const FValdorsoCompagnia& Compagnia, int64 Adesso, int32 Quante = 6);

	/** Le parti di una paga divisa tra Quanti: uguali, e quello che avanza va alla prima (quella del capo). */
	VALDORSO_API TArray<int32> Parti(int32 Monete, int32 Quanti);
}
