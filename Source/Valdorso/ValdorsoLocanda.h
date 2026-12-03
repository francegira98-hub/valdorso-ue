// Valdorso - Le camere della Locanda di Bruno (v0.2.7.1 "Le rifiniture", 20/11/2026). Scritto da Claude.
//
// Di sopra, alla locanda, ci sono cinque camere con la porta a chiave. La camerata sotto il tetto resta di tutti e non
// costa niente; chi vuole una camera sua la chiede a Bruno:
// - paga PrezzoNotte Aureus e riceve la chiave di una camera libera (l'oggetto Chiave_Camera_N, ValdorsoOggetti.cpp);
// - la camera e' sua per un giorno della valle (SecondiPerNotte secondi veri: passano anche a gioco chiuso);
// - allo scadere Bruno si riprende la chiave (se in quel momento e' accanto alla porta, aspetta che si allontani: non
//   lo chiude dentro); la puo' anche rendere prima, o pagare un'altra notte quando ce l'ha gia' (si allunga);
// - le porte le chiude a chiave Content/Python/nuovi/crea_mura.py ("Mura: 10. la locanda nuova"): senza quel lancio le
//   camere restano aperte e la chiave e' solo un oggetto.
// Chi ha quale camera sta nello zaino del colono (FValdorsoZaino::CameraLocanda, CameraFinoUtc).
// (02/12, v0.2.8 voce 14) IL REGISTRO DELLE CAMERE: Bruno ora tiene anche un registro sul server
// (Saved/Server/Camere.json; da soli Saved/Solo, nell'editor Saved/Prova): per ogni camera chi l'ha e fino a quando.
// Una camera e' libera solo se il registro non ha una notte ancora valida E nessuno di quelli in gioco ce l'ha: cosi'
// due coloni non hanno mai la stessa, nemmeno se non si incontrano. Il registro si scrive quando una camera si prende,
// si allunga, si rende o scade; chi entra in gioco con una notte valida presa prima del registro ci viene scritto.
//
// (03/12, v0.2.8 voce 13) L'OSTERIA DI POSTA, fuori dalle mura sulla strada: tre camere con la chiave, a meta' prezzo
// (PrezzoNotteOsteria), date dall'ostessa (dialogo "Ostessa": eventi OsteriaCamera, OsteriaRendi). Un colono ha UNA
// camera sola alla volta, da Bruno o all'osteria: nello zaino CameraLocanda vale 1..5 per Bruno e 6..8 per l'osteria
// (le camere 1..3 sulla porta); le chiavi dell'osteria sono Chiave_Osteria_1..3. Il registro e' lo stesso file
// (Camere.json), con otto righe. Le porte le chiude crea_mura.py ("Mura: 15", OSTERIA_CHIAVI).
//
// Dialogo (ValdorsoDialoghiTesti.inl, Bruno): eventi LocandaCamera, LocandaRendi.
// Console (server o da soli): Valdorso.Locanda.Scade [nome]  (la notte finisce subito, per le prove).

#pragma once

#include "CoreMinimal.h"

class AActor;
class APlayerController;

/** (02/12) Una riga del registro delle camere: chi ha la camera (il nome del personaggio) e fino a quando. */
struct VALDORSO_API FValdorsoCameraPresa
{
	FString Chi;
	/** Secondi Unix (UTC); 0 = libera. */
	int64 FinoUtc = 0;
};

namespace ValdorsoLocanda
{
	inline constexpr int32 Camere = 5;
	inline constexpr int32 PrezzoNotte = 2;
	/** (03/12) L'osteria di posta: quante camere, quanto costa la notte, e il numero di tutte le camere insieme. */
	inline constexpr int32 CamereOsteria = 3;
	inline constexpr int32 PrezzoNotteOsteria = 1;
	inline constexpr int32 CamereTutte = Camere + CamereOsteria;
	inline constexpr int64 SecondiPerNotte = 7200;
	/** Finche' e' cosi' vicino alla porta della sua camera, la chiave scaduta non gli viene tolta (cm). */
	inline constexpr float RaggioPorta = 450.f;
	/** ...e sullo stesso piano (cm in altezza): le camere sono una sopra l'altra alla sala. */
	inline constexpr float AltezzaPorta = 200.f;

	/** (03/12) Vero se quella camera (il numero dello zaino, 1..CamereTutte) e' dell'osteria di posta. */
	inline constexpr bool EDellOsteria(int32 Camera) { return Camera > Camere && Camera <= CamereTutte; }

	/** (03/12) Il numero scritto sulla porta: 1..5 da Bruno, 1..3 all'osteria. */
	inline constexpr int32 NumeroSullaPorta(int32 Camera) { return EDellOsteria(Camera) ? Camera - Camere : Camera; }

	/** L'oggetto chiave della camera N (1..CamereTutte: Chiave_Camera_1..5 da Bruno, Chiave_Osteria_1..3 all'osteria);
	 *  NAME_None se N non vale. */
	VALDORSO_API FName ChiaveDellaCamera(int32 Camera);

	/** Vero se Id e' la chiave di una camera della locanda. */
	VALDORSO_API bool EChiaveDiCamera(FName Id);

	/** (02/12) La prima camera libera (0 = tutte prese): non ha una notte valida nel registro (Registro[N-1], puo'
	 *  essere piu' corto) e non e' tra quelle di chi e' in gioco adesso.
	 *  (03/12) Si cerca tra Da e A: da Bruno 1..Camere (cosi' di serie), all'osteria Camere+1..CamereTutte. */
	VALDORSO_API int32 CameraLibera(const TArray<FValdorsoCameraPresa>& Registro, const TSet<int32>& DiChiGioca, int64 Adesso,
		int32 Da = 1, int32 A = Camere);

	/** (02/12) Il registro delle camere come sta nel file, e riletto (sempre lungo Quante; quello che non si legge e' libero).
	 *  (03/12) Il file vero ne ha CamereTutte; un file vecchio da cinque righe si legge lo stesso. */
	VALDORSO_API FString RegistroInJson(const TArray<FValdorsoCameraPresa>& Registro, int32 Quante = Camere);
	VALDORSO_API TArray<FValdorsoCameraPresa> RegistroDaJson(const FString& Testo, int32 Quante = Camere);

	/** Sul server, dal dialogo di Bruno: vero se l'evento era della locanda (allora InOutProssimo e' il nodo dove andare). */
	VALDORSO_API bool EventoDialogo(FName Evento, APlayerController* Chi, AActor* Png, FName& InOutProssimo);
}
