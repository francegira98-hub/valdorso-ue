// Valdorso - Casa mia: le case del villaggio dei coloni (v0.2.11 voce 1, 29/12/2026). Scritto da Claude.
//
// Le case del villaggio che non sono di un PNG (Casa_Sud_1, Casa_Ponte_O2, Casa_Anello_7...) si comprano o si
// affittano. La porta (AValdorsoPorta con Casa = il nome della casa, lo mette crea_mura.py "Mura: 26") e' chiusa a
// chiave; se la casa e' libera, E sulla porta legge la targa del Balivo: "Si vende / Si affitta", con i prezzi della
// porta (PrezzoCasa, AffittoCasa: li mette lo script dalla grandezza della casa).
// - COMPRARE: si paga PrezzoCasa e la casa e' tua per sempre; ogni settimana (7 giorni veri) la Corona vuole la tassa,
//   TassaPercento del prezzo. Si paga in anticipo, fino a SettimaneAvanti settimane. Se resta da pagare per piu' di
//   SettimaneArretrate settimane, il Balivo la pignora: torna libera e meta' del prezzo va nella cassa di Gemma.
// - AFFITTARE: si paga AffittoCasa a settimana, in anticipo (da 1 a SettimaneAvanti). Quando l'affitto finisce (con un
//   giorno di grazia) la casa torna libera.
// - Un colono ha una casa sola. La apre lui, e fino a OspitiMassimi ospiti che sceglie lui (con il nome della tessera).
//   Da dentro si esce sempre (PuntoDentro della porta).
// - Lasciarla: comprata, il Balivo rende meta' del prezzo; affittata, niente.
// - Tutto si fa dalla pergamena della casa (SValdorsoCasa): sulla porta di una casa libera, o scrivendo /casa (la tua,
//   da dove vuoi: pagare, gli ospiti, lasciarla). Il registro sta sul server: Saved/<Prova|Solo|Server>/Case.json.
// (30/12, voce 3) I MOBILI di ogni casa (ValdorsoArredi.h): una versione per posto (Arredi, 0 = vuoto), ordinati al
// falegname dalla pergamena della casa. Lasciando la casa (o se scade, o la pignorano) il falegname riprende i mobili a
// meta' prezzo (con il resto del rimborso).
// (30/12, voce 5) IL FUOCO. Chi ha un camino (un mobile del posto Camino) lo accende e lo spegne con E. Un camino acceso
// in una casa dove non c'e' nessuno (ne' il padrone ne' un ospite vicino alla porta) da piu' di MinutiDaSolo minuti, a
// ogni giro del fuoco (un minuto) puo' far scoppiare un incendio (ProbabilitaIncendio: il camino povero piu' del ricco).
// L'incendio cresce di FuocoPerGiro a giro e fa DanniPerGiro di danni; chiunque gli getti sopra un secchio d'acqua
// (dalla porta: i vicini aiutano) lo abbassa di AcquaPerSecchio. Se arriva a 100 la casa e' bruciata: danni 100, camino
// spento, e ogni mobile scende di una versione (il ricco diventa buono, il povero sparisce). La casa resta del padrone
// (mai perdita, deciso da Fra): con danni da DanniBruciata in su non si accende il camino e la luce della sera resta
// spenta, finche' non la si ripara dalla pergamena (CostoRiparazione).
// Dopo (le altre voci della 0.2.11): fuoco e fumo veri (VFX) nei camini e negli incendi.

#pragma once

#include "CoreMinimal.h"
#include "ValdorsoCase.generated.h"

class AValdorsoPorta;
class APawn;
class UWorld;

/** Una casa come la vede un colono (la sua, o quella libera alla cui porta e' arrivato). */
USTRUCT()
struct FValdorsoCasaVista
{
	GENERATED_BODY()

	/** Il nome della casa (Casa_Sud_1) e come si dice ("la casa a sud della piazza, la prima"). */
	UPROPERTY()
	FString Casa;

	UPROPERTY()
	FString NomeBello;

	/** Vero se e' sua; vero se e' libera (si puo' prendere). Tutte e due false: nessuna casa (con /casa senza casa). */
	UPROPERTY()
	bool bMia = false;

	UPROPERTY()
	bool bLibera = false;

	/** Sua: comprata (se no affittata). */
	UPROPERTY()
	bool bComprata = false;

	/** I prezzi, scritti ("30 Aureus", "1 Aureus e 10 Lucio a settimana"), e quanto costa una settimana per lui. */
	UPROPERTY()
	FString Prezzo;

	UPROPERTY()
	FString Affitto;

	UPROPERTY()
	FString Tassa;

	UPROPERTY()
	FString Settimana;

	/** Sua: "pagata fino al 5 gennaio" / "da pagare da 2 settimane". */
	UPROPERTY()
	FString Pagata;

	/** Sua: quante settimane deve (0 = in regola), e quante ne puo' ancora pagare in anticipo. */
	UPROPERTY()
	int32 Arretrate = 0;

	UPROPERTY()
	int32 PuoPagare = 0;

	/** Sua: gli ospiti (che aprono la porta), e quanto rende il Balivo se la lascia. */
	UPROPERTY()
	TArray<FString> Ospiti;

	UPROPERTY()
	FString Rimborso;

	/** (30/12) Sua: i mobili, una versione per ruolo (ValdorsoArredi::NumeroRuoli; 0 = vuoto). */
	UPROPERTY()
	TArray<uint8> Arredi;

	/** (30/12, voce 5) Sua: il camino acceso, l'incendio (0..100) e i danni (0..100), e quanto costa ripararla. */
	UPROPERTY()
	bool bCaminoAcceso = false;

	UPROPERTY()
	int32 Fuoco = 0;

	UPROPERTY()
	int32 Danni = 0;

	UPROPERTY()
	FString Riparazione;

	/** Vero dopo un'azione andata a buon fine (la pergamena si rifa'); vero se la casa e' stata appena presa. */
	UPROPERTY()
	bool bPresa = false;
};

/** Una casa presa, nel registro. */
struct FValdorsoCasa
{
	FString Casa;
	FString Padrone;
	bool bComprata = false;
	int32 Prezzo = 0;
	int32 Affitto = 0;
	int64 DaUtc = 0;
	int64 PagataFinoUtc = 0;
	TArray<FString> Ospiti;
	/** (30/12) I mobili: una versione per ruolo (0 = vuoto). */
	TArray<uint8> Arredi;
	/** (30/12, voce 5) Il camino (acceso da quando), l'incendio e i danni (0..100). */
	bool bCaminoAcceso = false;
	int64 CaminoDaUtc = 0;
	int32 Fuoco = 0;
	int32 Danni = 0;
};

/** (30/12, voce 5) Cosa e' successo a una casa in un giro del fuoco. */
struct FValdorsoCasaIncendio
{
	FString Casa;
	FString Padrone;
	/** Vero se l'incendio e' appena scoppiato; vero se la casa e' appena bruciata del tutto. */
	bool bScoppiato = false;
	bool bBruciata = false;
};

/** Una casa che e' tornata libera (affitto finito, pignorata): per avvisare il padrone. */
struct FValdorsoCasaFinita
{
	FString Casa;
	FString Padrone;
	bool bPignorata = false;
	int32 Rimborso = 0;
};

/** Il registro delle case prese. */
struct FValdorsoCaseRegistro
{
	TArray<FValdorsoCasa> Case;
};

namespace ValdorsoCase
{
	inline constexpr int64 SecondiSettimana = 7 * 86400;
	inline constexpr int64 SecondiGrazia = 86400;
	inline constexpr int32 SettimaneAvanti = 4;
	inline constexpr int32 SettimaneArretrate = 4;
	inline constexpr int32 TassaPercento = 2;
	inline constexpr int32 OspitiMassimi = 4;
	/** I prezzi di serie (le porte di prima dello script). */
	inline constexpr int32 PrezzoDiSerie = 600;
	inline constexpr int32 AffittoDiSerie = 30;
	/** Quanto vicino alla porta si compra o si affitta (cm). */
	inline constexpr float RaggioTarga = 400.f;

	/** "la casa a sud della piazza, la prima" (da Casa_Sud_1). */
	VALDORSO_API FString NomeBello(const FString& Casa);
	/** La casa di una porta: "Casa_Ponte_E1 (fase 3) porta" -> "Casa_Ponte_E1". */
	VALDORSO_API FString CasaDaEtichetta(const FString& Etichetta);
	/** La tassa di una settimana per una casa che costa Prezzo. */
	VALDORSO_API int32 Tassa(int32 Prezzo);
	/** Quanto costa una settimana a chi ce l'ha (tassa o affitto). */
	VALDORSO_API int32 PerSettimana(const FValdorsoCasa& C);

	VALDORSO_API FValdorsoCasa* DiCasa(FValdorsoCaseRegistro& Registro, const FString& Casa);
	VALDORSO_API const FValdorsoCasa* DiCasa(const FValdorsoCaseRegistro& Registro, const FString& Casa);
	VALDORSO_API FValdorsoCasa* CasaDi(FValdorsoCaseRegistro& Registro, const FString& Nome);
	VALDORSO_API const FValdorsoCasa* CasaDi(const FValdorsoCaseRegistro& Registro, const FString& Nome);

	/** Perche' Nome non puo' prendere la casa (vuoto se puo'). */
	VALDORSO_API FText PercheNoPrendi(const FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome);
	/** La compra (Prezzo) o la affitta (Settimane settimane di Affitto). Falso se non si puo'. I soldi li conta chi chiama. */
	VALDORSO_API bool Compra(FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome, int32 Prezzo, int32 Affitto, int64 Adesso);
	VALDORSO_API bool Affitta(FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome, int32 Prezzo, int32 Affitto, int32 Settimane, int64 Adesso);

	/** Le settimane che deve (0 = in regola) e quante ne puo' pagare adesso in anticipo (arretrate comprese). */
	VALDORSO_API int32 Arretrate(const FValdorsoCasa& C, int64 Adesso);
	VALDORSO_API int32 PuoPagare(const FValdorsoCasa& C, int64 Adesso);
	/** Paga Settimane settimane (falso se sono troppe). */
	VALDORSO_API bool Paga(FValdorsoCasa& C, int32 Settimane, int64 Adesso);

	/** Gli ospiti: perche' no (vuoto se si puo'), aggiungere e togliere. */
	VALDORSO_API FText PercheNoOspite(const FValdorsoCasa& C, const FString& Ospite);
	VALDORSO_API bool AggiungiOspite(FValdorsoCasa& C, const FString& Ospite);
	VALDORSO_API bool TogliOspite(FValdorsoCasa& C, const FString& Ospite);

	/** (30/12) I mobili: quale versione c'e' in un posto, metterne una (0 = toglie; torna la versione di prima) e quanto
	 *  vale cio' che il falegname riprende (meta' prezzo di tutti). */
	VALDORSO_API int32 Arredo(const FValdorsoCasa& C, int32 Ruolo);
	VALDORSO_API int32 MettiArredo(FValdorsoCasa& C, int32 Ruolo, int32 Versione);
	VALDORSO_API int32 RipresaArredi(const FValdorsoCasa& C);

	/** (30/12, voce 5) Il fuoco: le regole (vedi in cima). */
	inline constexpr int64 SecondiGiroFuoco = 60;
	inline constexpr int64 MinutiDaSolo = 10;
	inline constexpr int32 FuocoPerGiro = 10;
	inline constexpr int32 DanniPerGiro = 6;
	inline constexpr int32 AcquaPerSecchio = 25;
	inline constexpr int32 DanniBruciata = 50;
	inline constexpr float RaggioDentro = 900.f;
	/** La probabilita' (0..1) che un camino lasciato solo faccia scoppiare un incendio in un giro (per versione 1..3). */
	VALDORSO_API float ProbabilitaIncendio(int32 VersioneCamino);
	/** Perche' non si puo' accendere il camino (vuoto se si puo'). */
	VALDORSO_API FText PercheNoCamino(const FValdorsoCasa& C);
	/** Accende o spegne il camino (falso se non si puo' accendere). */
	VALDORSO_API bool Camino(FValdorsoCasa& C, bool bAccendi, int64 Adesso);
	/** Un giro del fuoco per tutte le case: QualcunoDentro dice se c'e' il padrone o un ospite, Caso da' un numero 0..1.
	 *  Out: gli incendi scoppiati e le case bruciate. Torna vero se qualcosa e' cambiato. */
	VALDORSO_API bool GiroFuoco(FValdorsoCaseRegistro& Registro, int64 Adesso, TFunctionRef<bool(const FValdorsoCasa&)> QualcunoDentro,
		TFunctionRef<float()> Caso, TArray<FValdorsoCasaIncendio>& Out);
	/** Un secchio d'acqua sull'incendio: torna vero se lo ha spento del tutto. */
	VALDORSO_API bool Getta(FValdorsoCasa& C);
	/** Quanto costa riparare i danni (Lucio), e ripararla. */
	VALDORSO_API int32 CostoRiparazione(const FValdorsoCasa& C);
	VALDORSO_API void Ripara(FValdorsoCasa& C);

	/** La lascia: torna quanto rende il Balivo, mobili compresi (-1 se non ce l'aveva). */
	VALDORSO_API int32 Lascia(FValdorsoCaseRegistro& Registro, const FString& Nome);
	/** Vero se Nome apre la porta della casa (padrone o ospite). */
	VALDORSO_API bool PuoEntrare(const FValdorsoCaseRegistro& Registro, const FString& Casa, const FString& Nome);
	/** Le case il cui affitto e' finito, o pignorate: tornano libere (Out per avvisare). Torna quante. */
	VALDORSO_API int32 Scadute(FValdorsoCaseRegistro& Registro, int64 Adesso, TArray<FValdorsoCasaFinita>& Out);

	/** Come la vede Nome: la sua (C), o la casa libera Casa con quei prezzi. */
	VALDORSO_API FValdorsoCasaVista VistaSua(const FValdorsoCasa& C, int64 Adesso);
	VALDORSO_API FValdorsoCasaVista VistaLibera(const FString& Casa, int32 Prezzo, int32 Affitto);
	/** "il 5 gennaio" (giorno vero, ora di Roma non serve: basta il giorno). */
	VALDORSO_API FString Giorno(int64 Utc);

	VALDORSO_API FString RegistroInJson(const FValdorsoCaseRegistro& Registro);
	VALDORSO_API FValdorsoCaseRegistro RegistroDaJson(const FString& Testo);

	/** Il registro del server (si legge la prima volta), e salvarlo. */
	VALDORSO_API FValdorsoCaseRegistro& Registro(const UWorld* Mondo);
	VALDORSO_API void Salva(const UWorld* Mondo);

	/** La porta di quella casa che si vede adesso (le case con una porta per fase ne hanno due); nullptr se non c'e'. */
	VALDORSO_API AValdorsoPorta* PortaDi(UWorld* Mondo, const FString& Casa);
	/** Rimette sulle porte di quella casa (tutte quelle col nome) il padrone e gli ospiti, per chi guarda. */
	VALDORSO_API void AggiornaPorte(UWorld* Mondo, const FString& Casa);
	/** All'inizio: tutte le porte delle case, dal registro. */
	VALDORSO_API void AggiornaTutteLePorte(UWorld* Mondo);
}
