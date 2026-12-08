// Valdorso - La sera alla locanda (v0.2.9 voce 2, 08/12/2026). Scritto da Claude.
// Dall'idea approvata da Fra il 13/11 e il 15/11: "un motivo per ritrovarsi la sera".
//
// La sera della valle (dalle 19 a mezzanotte, AValdorsoCielo::Ora) da Bruno si fa serata. Tutto passa dal suo dialogo
// (ValdorsoDialoghiTesti.inl, nodo "serata": "Parlami della locanda" -> "E la sera, qui, che si fa?"):
// - I DADI: due dadi a testa, il piu' alto vince la posta (PostaGhiande ghiande; pari = nessuno paga). Li tira il server.
// - IL BRACCIO DI FERRO contro Bruno: si vince piu' spesso con la forza (ValdorsoCrescere::Forza: armi e tempra), mai
//   sempre e mai mai. Fa crescere la Lotta. In palio c'e' solo l'onore.
// - LA STORIA e LA CANZONE: Bruno racconta (tre storie, una per sera, a giro) o canta. Chi in quel momento e' SEDUTO in
//   sala (entro RaggioAscolto da Bruno, UValdorsoSedutaComponent) si riposa: un poco di salute e di fiato (RiposoSeduto),
//   e la valle se ne ricorda (il fatto "Serata", ValdorsoFiducia.h: i PNG poi lo dicono). Chi l'ha chiesta ha il fatto
//   e un riposo piccolo. Il riposo della sala al massimo una volta ogni SecondiTraRiposi.
// Di giorno Bruno dice di tornare la sera (nodo "serata_giorno").
// Qui le regole (provate dal test Valdorso.Pericoli.Serata) e, sul server, le risposte con un evento.

#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerController;

namespace ValdorsoSerata
{
	inline const TCHAR* EventoApri = TEXT("SerataApri");
	inline const TCHAR* EventoDadi = TEXT("SerataDadi");
	inline const TCHAR* EventoBraccio = TEXT("SerataBraccio");
	inline const TCHAR* EventoStoria = TEXT("SerataStoria");
	inline const TCHAR* EventoCanzone = TEXT("SerataCanzone");

	/** Da che ora della valle e' sera (fino a mezzanotte). */
	inline constexpr float OraInizio = 19.f;
	/** La posta dei dadi (ghiande). */
	inline constexpr int32 PostaGhiande = 10;
	/** Quante storie sa Bruno. */
	inline constexpr int32 Storie = 3;
	/** Da quanto lontano da Bruno si ascolta (cm), quanto riposa chi e' seduto e chi ha chiesto, ogni quanto (s). */
	inline constexpr float RaggioAscolto = 1500.f;
	inline constexpr float RiposoSeduto = 20.f;
	inline constexpr float RiposoInPiedi = 5.f;
	inline constexpr double SecondiTraRiposi = 120.0;

	/** Vero se a quell'ora della valle (0..24) c'e' la serata. */
	VALDORSO_API bool Sera(float Ora);

	/** I dadi: 1 se vince il colono, -1 se vince Bruno, 0 pari. */
	VALDORSO_API int32 EsitoDadi(int32 Miei, int32 Suoi);

	/** Il braccio di ferro: quanto spesso vince un colono con quella forza (0..100): da 0.2 a 0.8. */
	VALDORSO_API float ProbabilitaBraccio(float Forza);

	/** Il nodo della storia di quel giorno ("serata_storia_1".."serata_storia_3"). */
	VALDORSO_API FName NodoStoria(int64 Giorno);

	/** Solo sul server, dal dialogo di Bruno: vero se l'evento era della serata (allora InOutProssimo e' il nodo dove andare). */
	VALDORSO_API bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo);
}
