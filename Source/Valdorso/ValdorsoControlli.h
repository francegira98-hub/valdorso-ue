// Valdorso - La tessera controllata (v0.2.10 «Lettere e sigilli», voce 6; 29/12/2026). Scritto da Claude.
// Dalla roadmap ("la tessera controllata dalle guardie al passo e di notte") e da ValdorsoTessera.h ("le guardie che la
// chiedono al passo").
//
// - AL PASSO: alle guardie della Corona (Tebaldo e Fulvio, i dialoghi "Guardia...") si puo' mostrare la tessera
//   ("(Mostra la tessera.)", evento MostraTessera). La guardia la guarda e ci batte il timbro del posto di guardia:
//   "Visto al posto di guardia della Corona: Tebaldo, giorno 123" (un timbro al giorno della valle). Chi ha una colpa
//   aperta non lo ha: la guardia lo manda dalla capitana.
// - DI NOTTE (dalle OraSera alle OraMattina): chi passa vicino a una guardia della Corona senza il timbro di quella notte
//   si sente chiamare: «Alt! Chi va la', a quest'ora? La tessera.». Basta parlarle e mostrarla (il timbro della notte).
//   Se se ne va senza mostrarla, finisce nel registro eventi dello staff e delle guardie (per ora niente arresti).
// - I timbri stanno nella tessera vera, nel file del personaggio (FValdorsoPersonaggio::Tessera): al massimo
//   ValdorsoTessera::MassimoTimbri; quando e' piena se ne va il piu' vecchio dopo il primo (quello della capitana).
// Dopo: le guardie della valle (i giocatori della Milizia) che chiedono la tessera agli altri, la tessera falsa.

#pragma once

#include "CoreMinimal.h"

class AActor;
class APawn;
class APlayerController;
class UValdorsoZainoComponent;
struct FValdorsoTessera;

namespace ValdorsoControlli
{
	/** La notte delle guardie (come la grata delle mura: ValdorsoMura.h). */
	inline constexpr float OraSera = 21.f;
	inline constexpr float OraMattina = 6.f;
	/** Da quanto vicino una guardia ti chiama, di notte (cm); e dopo quanto, se te ne vai senza tessera, lo si annota. */
	inline constexpr float RaggioGuardia = 700.f;
	inline constexpr float RaggioVia = 2500.f;
	/** L'evento della risposta dei dialoghi delle guardie. */
	inline const TCHAR* EventoMostra = TEXT("MostraTessera");

	/** Vero se a quell'ora (0..24) e' notte per le guardie. */
	VALDORSO_API bool Notte(float Ora);

	/** Il giorno della valle di quell'istante (come la Milizia: ValdorsoMilizia::SecondiPerGiorno). */
	VALDORSO_API int64 GiornoValle(int64 Utc);

	/** Il testo del timbro. */
	VALDORSO_API FString Timbro(const FString& Guardia, int64 Giorno, bool bNotte);

	/** Vero se la tessera ha gia' il timbro di una guardia per quel giorno (bNotte: quello della notte). */
	VALDORSO_API bool GiaTimbrata(const FValdorsoTessera& Tessera, int64 Giorno, bool bNotte);

	/** Aggiunge un timbro (piena: via il piu' vecchio dopo il primo). */
	VALDORSO_API void AggiungiTimbro(FValdorsoTessera& Tessera, const FString& Timbro);

	/** Il nome della guardia di quel dialogo ("Tebaldo", "Fulvio"); vuoto se non e' una guardia della Corona. */
	VALDORSO_API FString NomeGuardia(FName Dialogo);

	/** Solo sul server: l'evento MostraTessera dai dialoghi delle guardie (manda a "tessera_si", "tessera_gia" o
	 *  "tessera_no"). Falso se l'evento non e' suo. */
	VALDORSO_API bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo);

	/** Solo sul server, ogni qualche secondo per ogni colono: di notte, le guardie che chiamano. */
	VALDORSO_API void Giro(UValdorsoZainoComponent* Zaino, APawn* Corpo);
}
