// Valdorso - Gli abitanti commentano le novita' (vedi il .h). Scritto da Claude l'01/12/2026.
// Unity build: le cose del namespace anonimo cominciano con Novita.

#include "ValdorsoNovita.h"

namespace
{
	struct FNovitaFrase
	{
		const TCHAR* Versione;
		const TCHAR* Chi;
		const TCHAR* Frase;
	};

	// Dalla versione piu' nuova. Per ogni versione: bruno, teodoro, agnese (un test controlla che ci siano tutti e tre).
	const FNovitaFrase GNovitaFrasi[] =
	{
		// 0.2.9 "L'armaiolo e la Loggia": la Loggia e il Libro delle Arti, Ansaldo l'armaiolo, il recinto dei duelli al passo
		{ TEXT("0.2.9"), TEXT("bruno"),
			TEXT("E sulla piazza hanno aperto la Loggia: gli artigiani si scrivono nel Libro delle Arti, garzoni, lavoranti, maestri. Ho chiesto se c'è un'Arte degli osti. Mi hanno detto di aspettare. Aspetto, ma con un boccale in mano.") },
		{ TEXT("0.2.9"), TEXT("teodoro"),
			TEXT("E al passo hanno piantato un recinto per i duelli, con la capitana Livia a fare da giudice. Nessuno muore, dicono. Io guardo da fuori: è il posto più sicuro di tutti.") },
		{ TEXT("0.2.9"), TEXT("agnese"),
			TEXT("E sotto la tettoia di Marta adesso c'è Ansaldo, l'armaiolo: batte cuoio e ferro dalla mattina alla sera. Fa un rumore del diavolo, ma almeno vuol dire che qualcuno lavora.") },

		// 0.2.8.1 "La posta": l'osteria di posta fuori dalle mura, Gemma, il pane e il sidro a meno
		{ TEXT("0.2.8.1"), TEXT("bruno"),
			TEXT("E fuori dalle mura ha aperto la posta. La tiene Gemma: paglia fresca e un Lucio a notte. Dice che il suo pane costa meno del mio. È vero. È anche più duro.") },
		{ TEXT("0.2.8.1"), TEXT("teodoro"),
			TEXT("E sulla strada c'è un'osteria nuova, con il cortile e la stalla dei muli. Ci sono andato per vedere. Il sidro costa una ghianda di meno, quindi ho dovuto berne due.") },
		{ TEXT("0.2.8.1"), TEXT("agnese"),
			TEXT("E adesso i carrettieri si fermano alla posta, fuori dalle mura, invece di venire in piazza a far chiasso. Quella Gemma parla poco e lavora molto. Mi piace già.") },

		// 0.2.8 "Le fondamenta": il diario della serata
		{ TEXT("0.2.8"), TEXT("bruno"),
			TEXT("E c'è chi tiene il conto di tutto, adesso: chi arriva, chi caccia, chi porta a termine un incarico. Un diario della valle, lo chiamano. Io il mio lo tengo qui, tra le orecchie.") },
		{ TEXT("0.2.8"), TEXT("teodoro"),
			TEXT("E dicono che ogni sera qualcuno scriva quello che è successo nella valle, riga per riga. Ho chiesto se scrivono anche di me. Non mi hanno risposto, quindi sì.") },
		{ TEXT("0.2.8"), TEXT("agnese"),
			TEXT("E adesso i fatti della giornata finiscono scritti, nero su bianco. Era ora: così si vede chi lavora e chi sta alla locanda sul suo sgabello.") },

		// 0.2.7.1 "Le rifiniture": le ghiande e il sidro, la pietra delle mura, gli interni
		{ TEXT("0.2.7.1"), TEXT("bruno"),
			TEXT("E poi c'è il sidro nuovo: cinque ghiande il boccale. Se mi dai un Lucio, il resto te lo conto io fino all'ultima ghianda. Di rame, eh. Ma onesto.") },
		{ TEXT("0.2.7.1"), TEXT("teodoro"),
			TEXT("E le mura, le hai viste? Le hanno rifatte con una pietra più scura, da castello vero. Io dico che l'hanno pagata il doppio. Agnese dice il triplo.") },
		{ TEXT("0.2.7.1"), TEXT("agnese"),
			TEXT("E dentro la caserma hanno rifatto muri e pavimenti: intonaco vero, legno vero. Alle guardie i pavimenti nuovi, a noi la farina vecchia.") },
	};
}

namespace ValdorsoNovita
{
	const TArray<FString>& Voci()
	{
		static const TArray<FString> Elenco = { FString(TEXT("bruno")), FString(TEXT("teodoro")), FString(TEXT("agnese")) };
		return Elenco;
	}

	TArray<FString> Versioni()
	{
		TArray<FString> Fuori;
		for (const FNovitaFrase& F : GNovitaFrasi)
		{
			Fuori.AddUnique(FString(F.Versione));
		}
		return Fuori;
	}

	FString Di(const FString& Chi, const FString& Versione)
	{
		for (const FNovitaFrase& F : GNovitaFrasi)
		{
			if (Versione.Equals(F.Versione, ESearchCase::CaseSensitive) && Chi.Equals(F.Chi, ESearchCase::IgnoreCase))
			{
				return FString(F.Frase);
			}
		}
		return FString();
	}

	bool Segnaposto(const FString& Riga, FString& OutChi)
	{
		static const FString Inizio(TEXT("{novita:"));
		if (!Riga.StartsWith(Inizio, ESearchCase::CaseSensitive) || !Riga.EndsWith(TEXT("}"), ESearchCase::CaseSensitive))
		{
			return false;
		}
		OutChi = Riga.Mid(Inizio.Len(), Riga.Len() - Inizio.Len() - 1).TrimStartAndEnd().ToLower();
		return !OutChi.IsEmpty();
	}
}
