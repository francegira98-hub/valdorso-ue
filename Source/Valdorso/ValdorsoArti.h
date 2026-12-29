// Valdorso - Le Arti e i gradi dell'artigiano (v0.2.9 voci 8 e 9, 09/12/2026). Scritto da Claude.
// Dal Design ("I gradi del mestiere" e "Regole contro i tuttologi") e dalla roadmap (garzone, lavorante, maestro con il
// marchio; maestro di un'arte sola).
//
// Sei Arti, quelle degli stendardi della Loggia: fabbri, armaioli, falegnami, conciatori, cuochi, erboristi. Per ora
// sono APERTE le tre che fanno cose con un grado di qualita' (fabbri alla fucina, armaioli al loro banco, falegnami dal
// falegname): nelle altre si entrera' quando avranno i loro capolavori.
// In ogni Arte si sale di grado, uno alla volta:
//   Novizio  -> si comincia: quello che fai porta solo "Forgiata da <nome>".
//   Garzone  -> 25 punti nell'abilita' dell'Arte: ti iscrivi nel Libro delle Arti.
//   Lavorante-> 50 punti e un capolavoro: una cosa di quell'Arte fatta da te, almeno Buona. Da qui metti il tuo MARCHIO
//               ("Marchio di <nome>, lavorante dei fabbri") su quello che fai.
//   Maestro  -> 75 punti e un capolavoro almeno Raro.
// Contro i tuttologi: Maestro in UNA sola Arte (MaestriMassimi), Lavorante (o piu') in due al massimo (LavorantiMassimi),
// Garzone dove si vuole. Chi lascia un'Arte torna Novizio e il capolavoro va rifatto.
// Il grado decide quanto spesso esce una cosa Buona o Rara (la tabella del Design: QualitaFatta); l'abilita' alta e gli
// affinamenti della "mano" spingono un poco.
// Dove stanno: nello zaino del colono (FValdorsoZaino::GradiArti, un numero per Arte: si salva con il personaggio).
// Qui solo le regole (le prova il test Valdorso.Zaino.Arti). Il Libro delle Arti, alla Loggia, arrivera' con l'edificio.
// (29/12, v0.2.10 voce 7) Due Arti nuove, quelle della posta: gli SCRIVANI (l'abilita' Studio) e i CORRIERI (Atletica).
// Non fanno cose con un grado di qualita': al posto del capolavoro contano le OPERE (FValdorsoZaino::OpereArti): per gli
// scrivani le lettere in bella grafia mandate ad altri e gli accordi registrati e firmati, per i corrieri le lettere
// consegnate a mano. Lavorante: OperePer(Lavorante); Maestro: OperePer(Maestro). Chi lascia l'Arte perde le opere.

#pragma once

#include "CoreMinimal.h"

struct FValdorsoZaino;
enum class EValdorsoTipoBanco : uint8;

enum class EValdorsoArte : uint8
{
	Fabbri,
	Armaioli,
	Falegnami,
	Conciatori,
	Cuochi,
	Erboristi,
	Scrivani,      // (29/12, v0.2.10 voce 7)
	Corrieri,
};

enum class EValdorsoGradoArte : uint8
{
	Novizio,
	Garzone,
	Lavorante,
	Maestro,
};

namespace ValdorsoArti
{
	inline constexpr int32 NumeroArti = 8;
	/** In quante Arti si puo' essere Maestro, e in quante Lavorante o piu' (i Maestri contano). */
	inline constexpr int32 MaestriMassimi = 1;
	inline constexpr int32 LavorantiMassimi = 2;

	/** "fabbri", "armaioli"... (minuscolo: "l'Arte dei fabbri", "lavorante dei fabbri"). */
	VALDORSO_API const TCHAR* Nome(EValdorsoArte Arte);
	/** "Novizio", "Garzone", "Lavorante", "Maestro". */
	VALDORSO_API const TCHAR* NomeGrado(EValdorsoGradoArte Grado);

	/** Vero se in quell'Arte si puo' gia' salire di grado (le tre con i capolavori). */
	VALDORSO_API bool Aperta(EValdorsoArte Arte);

	/** L'abilita' che conta per quell'Arte (ValdorsoAbilitaDati.h). */
	VALDORSO_API FName Abilita(EValdorsoArte Arte);

	/** L'Arte di un banco (la fucina: fabbri...); falso se quel banco non e' di un'Arte aperta. */
	VALDORSO_API bool ArteDelBanco(EValdorsoTipoBanco Banco, EValdorsoArte& OutArte);

	/** L'Arte che fa quell'oggetto (dalla ricetta che lo forgia); falso se nessuna. */
	VALDORSO_API bool ArteDellOggetto(FName IdOggetto, EValdorsoArte& OutArte);

	/** I punti d'abilita' che servono per un grado (0, 25, 50, 75) e il grado minimo del capolavoro (0 = non serve). */
	VALDORSO_API float PuntiPer(EValdorsoGradoArte Grado);
	VALDORSO_API uint8 CapolavoroPer(EValdorsoGradoArte Grado);

	/** (29/12) Le Arti senza capolavoro, che salgono con le opere (scrivani, corrieri), e quante opere servono per un grado
	 *  (Garzone 0, Lavorante OpereLavorante, Maestro OpereMaestro). */
	inline constexpr int32 OpereLavorante = 10;
	inline constexpr int32 OpereMaestro = 40;
	VALDORSO_API bool ConOpere(EValdorsoArte Arte);
	VALDORSO_API int32 OperePer(EValdorsoGradoArte Grado);
	/** Le opere del colono in un'Arte, e una in piu'. */
	VALDORSO_API int32 Opere(const FValdorsoZaino& Zaino, EValdorsoArte Arte);
	VALDORSO_API void AggiungiOpera(FValdorsoZaino& Zaino, EValdorsoArte Arte, int32 Quante = 1);
	/** "lettere scritte in bella grafia per altri" / "lettere consegnate a mano". */
	VALDORSO_API const TCHAR* NomeOpere(EValdorsoArte Arte);

	/** Il grado del colono in un'Arte. */
	VALDORSO_API EValdorsoGradoArte Grado(const FValdorsoZaino& Zaino, EValdorsoArte Arte);

	/** In quante Arti ha almeno quel grado. */
	VALDORSO_API int32 Quante(const FValdorsoZaino& Zaino, EValdorsoGradoArte Almeno);

	/**
	 * Il capolavoro migliore che ha nello zaino per quell'Arte: una cosa di quell'Arte fatta da lui (la provenienza porta il
	 * suo nome). Restituisce il suo grado di qualita', o -1 se non ne ha.
	 */
	VALDORSO_API int32 CapolavoroNelloZaino(const FValdorsoZaino& Zaino, EValdorsoArte Arte, const FString& NomeColono);

	/** Perche' non puo' salire al grado dopo (vuoto se puo'). Capolavoro: da CapolavoroNelloZaino. */
	VALDORSO_API FText PercheNoSale(const FValdorsoZaino& Zaino, EValdorsoArte Arte, float PuntiAbilita, int32 Capolavoro);

	/** Sale di un grado. Falso (e niente cambia) se non puo'. */
	VALDORSO_API bool Sali(FValdorsoZaino& Zaino, EValdorsoArte Arte, float PuntiAbilita, int32 Capolavoro);

	/** Lascia l'Arte: torna Novizio. Falso se lo era gia'. */
	VALDORSO_API bool Lascia(FValdorsoZaino& Zaino, EValdorsoArte Arte);

	/** La provenienza di quello che fa: "Forgiata da Fra" fino a Garzone, poi il marchio ("Marchio di Fra, lavorante dei fabbri"). */
	VALDORSO_API FString Marchio(const FString& NomeColono, EValdorsoArte Arte, EValdorsoGradoArte Grado);

	/**
	 * Il grado di qualita' di una cosa fatta: la tabella del Design (Comune / Buona / Rara: Novizio 95-5-0, Garzone 80-18-2,
	 * Lavorante 60-32-8, Maestro 40-42-18), spinta un poco dall'abilita' (PuntiAbilita 0..100 e piu', con la "mano"). Caso
	 * 0..1. Al Maestro, con la fortuna migliore, esce un'Epica. Mai Leggendaria.
	 */
	VALDORSO_API uint8 QualitaFatta(EValdorsoGradoArte Grado, float PuntiAbilita, float Caso);

	// --- (17/12, v0.2.9 voce 10) A bottega da un maestro --------------------------------------------------------------
	// Un Maestro prende a bottega altri coloni nella sua Arte (al Libro delle Arti, tutti e due li' davanti; l'allievo deve
	// accettare). L'allievo cresce prima nell'abilita' di quell'Arte quando lavora a una bottega di quell'Arte: meta' in
	// piu', il doppio se il maestro e' li' vicino. Il maestro si fa una fama: 1 quando un allievo diventa Garzone, 2 quando
	// diventa Lavorante; da Lavorante l'allievo ha imparato ed esce di bottega. Chi sta a bottega da chi: ValdorsoLoggia.h.

	/** Quanti allievi alla volta, per maestro. */
	inline constexpr int32 AllieviMassimi = 3;
	/** Entro quanto il maestro conta come "li' vicino" (cm). */
	inline constexpr float MaestroVicino = 1500.f;
	/** Quanto cresce di piu' l'allievo: sempre, e con il maestro vicino. */
	inline constexpr float CrescitaAllievo = 1.5f;
	inline constexpr float CrescitaAllievoVicino = 2.f;

	/** L'Arte in cui il colono e' Maestro (una sola, MaestriMassimi): falso se in nessuna. */
	VALDORSO_API bool ArteDaMaestro(const FValdorsoZaino& Zaino, EValdorsoArte& OutArte);

	/**
	 * Perche' quel maestro non puo' prendere a bottega quel colono in quell'Arte (vuoto se puo'): il maestro dev'essere
	 * Maestro di un'Arte aperta, avere meno di AllieviMassimi allievi; l'allievo dev'essere un altro, Novizio o Garzone in
	 * quell'Arte, e non stare gia' a bottega da qualcuno.
	 */
	VALDORSO_API FText PercheNoBottega(EValdorsoGradoArte GradoMaestro, EValdorsoGradoArte GradoAllievo, EValdorsoArte Arte, int32 AllieviDelMaestro,
		bool bAllievoGiaABottega, bool bStessoColono);

	/** La fama che il maestro guadagna quando un suo allievo sale a quel grado (Garzone 1, Lavorante 2, altrimenti 0). */
	VALDORSO_API int32 FamaPerGrado(EValdorsoGradoArte Nuovo);

	/** Da quel grado l'allievo ha imparato ed esce di bottega (Lavorante e oltre). */
	VALDORSO_API bool HaImparato(EValdorsoGradoArte Grado);

	/** Quanto rende un uso dell'abilita' dell'Arte: 1 fuori di bottega, CrescitaAllievo a bottega, CrescitaAllievoVicino col maestro vicino. */
	VALDORSO_API float CrescitaABottega(bool bABottega, bool bMaestroVicino);
}
