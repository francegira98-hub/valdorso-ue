// Valdorso - Il diario della serata (v0.2.8 voce 4, 01/12/2026). Scritto da Claude.
//
// Idea approvata da Fra il 15/11 ("il diario di gruppo della serata: dal registro eventi al sito e a Discord").
// Il server legge il registro eventi del giorno (Saved/Server/Eventi/Eventi_AAAA-MM-GG.jsonl, ValdorsoRegistroEventi.h)
// e ne fa un racconto corto, poche righe in italiano: chi c'era, chi e' arrivato, gli incarichi della Gilda compiuti,
// la caccia, i luoghi scoperti. Lo da' alla pagina http://<server>:7780/diario (oggi e ieri; ValdorsoStatoMondo.cpp) e
// lo scrive in Saved/Server/Diario/Diario_AAAA-MM-GG.json. Lo leggera' il launcher, e il bot di Discord (voce 5).
//
// Regole (decise l'01/12, Fra: "mi fido di te"):
// - i coloni compaiono con il NOME DEL PERSONAGGIO (quello che in gioco vedono tutti); mai account o email (nel
//   registro eventi non ci sono);
// - con il nome solo le cose belle o neutre; colpe, multe, arresti, morti: solo contate, senza nome ("qualcuno");
// - mai la chat, mai i dialoghi, mai quello che fa lo staff;
// - al massimo 14 righe.

#pragma once

#include "CoreMinimal.h"

/** Il diario di un giorno. */
struct VALDORSO_API FValdorsoDiarioGiorno
{
	/** "2026-12-01" (giorno UTC, come i file del registro eventi). */
	FString Giorno;
	TArray<FString> Righe;
	/** Quanti coloni diversi sono entrati. */
	int32 Coloni = 0;
	/** Quante righe del registro sono state lette. */
	int32 Eventi = 0;
};

namespace ValdorsoDiario
{
	inline constexpr int32 MassimoRighe = 14;

	/** Vero se e' il nome di un colono e non quello di un attore del mondo ("ValdorsoPNG_UAID_...", "BP_..."). */
	VALDORSO_API bool NomeDiColono(const FString& Nome);

	/** "Anna", "Anna e Bruno", "Anna, Bruno e Carla"; oltre Massimo: "Anna, Bruno e altri 3". */
	VALDORSO_API FString Elenco(const TArray<FString>& Nomi, int32 Massimo = 6);

	/** Dal testo del registro eventi di un giorno (una riga JSON per evento) al diario. Le righe rotte si saltano. */
	VALDORSO_API FValdorsoDiarioGiorno Componi(const FString& RegistroDelGiorno, const FString& Giorno);

	/** Il JSON della pagina /diario: {"gioco":"Valdorso","aggiornato":...,"oggi":{...},"ieri":{...}}. */
	VALDORSO_API FString InJson(const FValdorsoDiarioGiorno& Oggi, const FValdorsoDiarioGiorno& Ieri, const FString& Aggiornato);

	/** Il file del registro eventi di quel giorno, e la cartella dei diari (assoluti). */
	VALDORSO_API FString FileEventi(const FDateTime& Giorno);
	VALDORSO_API FString CartellaDiari();

	/** Legge dal disco il registro di quel giorno (al massimo gli ultimi 2 MB) e compone il diario. */
	VALDORSO_API FValdorsoDiarioGiorno DelGiorno(const FDateTime& Giorno);
}
