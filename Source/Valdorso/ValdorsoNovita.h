// Valdorso - Gli abitanti commentano le novita' (v0.2.8 voce 6, 01/12/2026). Scritto da Claude.
// Idea approvata da Fra il 15/11: "i PNG che commentano le novita' di ogni versione".
//
// Come funziona: nei dialoghi (ValdorsoDialoghiTesti.inl) una riga "{novita:bruno}" diventa la frase con cui quel
// personaggio commenta, a modo suo e da dentro il mondo, la novita' piu' grossa della versione che gira adesso
// (ValdorsoVersione::Numero()). Se per quella versione non c'e' niente da dire, la riga sparisce. La sostituzione la fa
// il server insieme a {voci} (ValdorsoVoci::RiempiCon). Per ora parlano Bruno (nelle voci fresche), Teodoro e Agnese.
// A ogni versione nuova si aggiunge un blocco in ValdorsoNovita.cpp: tre frasi, una a testa. Mai parole da fuori del
// mondo ("patch", "versione", "aggiornamento", "launcher"): un mugnaio non le conosce.

#pragma once

#include "CoreMinimal.h"

namespace ValdorsoNovita
{
	/** Chi commenta le novita' (i nomi dei segnaposto, in minuscolo). */
	VALDORSO_API const TArray<FString>& Voci();

	/** Le versioni che hanno un commento. */
	VALDORSO_API TArray<FString> Versioni();

	/** La frase di Chi ("bruno") per quella versione ("0.2.8"); vuota se non c'e'. */
	VALDORSO_API FString Di(const FString& Chi, const FString& Versione);

	/** Vero se la riga e' un segnaposto "{novita:chi}"; OutChi e' il nome, in minuscolo. */
	VALDORSO_API bool Segnaposto(const FString& Riga, FString& OutChi);
}
