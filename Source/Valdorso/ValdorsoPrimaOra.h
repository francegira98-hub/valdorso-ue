// Valdorso - La prima ora guidata del nuovo colono (v0.2.8 voce 7, 02/12/2026). Scritto da Claude.
// Idea approvata da Fra il 15/11 ("la prima ora guidata del nuovo colono").
//
// Chi firma il Registro e arriva nella valle non sa da dove cominciare. La guida non lo prende per mano e non lo blocca:
// gli dice una cosa alla volta, con l'avviso in alto (come l'accoglienza dei riti), e si accorge da sola quando l'ha
// fatta, leggendo il registro eventi. Cinque passi, in qualunque ordine:
//   parlare con un abitante, scoprire un luogo, sedersi su una panca, staccare un foglio alla Gilda, dormire in un letto.
// Dopo ogni passo dice "fatto" e il passo dopo; all'ultimo saluta e non parla piu'.
// Vale solo per i coloni nuovi (quelli che ricevono l'accoglienza della prima ora: ValdorsoRiti::Entra); i coloni di
// prima non la vedono. I passi fatti stanno nel file del personaggio, come i segni dei dialoghi (taccuino, dialogo
// "Guida"): se esce e rientra, la guida riprende da dove era e glielo ricorda dopo qualche secondo.
// Niente premi in monete (il custode e l'economia restano fuori): solo le parole.

#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerController;

namespace ValdorsoPrimaOra
{
	inline const TCHAR* IdGuida = TEXT("Guida");
	inline const TCHAR* SegnoCominciata = TEXT("Cominciata");
	inline const TCHAR* SegnoFinita = TEXT("Finita");

	/** Quanti passi ha la guida. */
	VALDORSO_API int32 Quanti();

	/** Il segno del passo nel taccuino ("Parla"), il consiglio ("Avvicinati a un abitante...") e il "fatto". */
	VALDORSO_API FString Segno(int32 Passo);
	VALDORSO_API FString Consiglio(int32 Passo);
	VALDORSO_API FString Fatto(int32 Passo);

	/** Quale passo compie quell'evento del registro (-1 se nessuno). */
	VALDORSO_API int32 PassoDi(const FString& Tipo, const FString& Dettagli);

	/** Il primo passo non ancora fatto (-1 se sono fatti tutti). */
	VALDORSO_API int32 Prossimo(const TArray<bool>& Fatti);

	/** Le parole dell'avviso: Appena = il passo appena fatto (-1 se e' solo un promemoria), Dopo = quello da fare (-1 = finita). */
	VALDORSO_API FString Messaggio(int32 Appena, int32 Dopo);

	/** (05/12, v0.2.8.1) Il regalo di Bruno a chi finisce la guida: una mela e un boccale di sidro, una volta sola (la
	 *  guida finisce una volta sola). Arrivano nello zaino con l'avviso «Ricevi»; se non c'e' posto, pazienza. */
	struct FRegalo
	{
		const TCHAR* Id = nullptr;
		int32 Quanti = 0;
	};
	VALDORSO_API TArrayView<const FRegalo> Regalo();

	/** Solo sul server, quando il colono entra (da ValdorsoRiti::Entra): comincia la guida se e' nuovo, la ricorda se e' a meta'. */
	VALDORSO_API void Entra(APlayerController* Chi, bool bNuovo);

	/** Solo sul server, dal registro eventi: se l'evento compie un passo della guida di quel colono, lo segna e lo dice. */
	VALDORSO_API void DopoAnnota(const FString& Tipo, const AActor* Chi, const FString& Dettagli);
}
