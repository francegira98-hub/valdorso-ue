// Valdorso - La compagnia: le regole (vedi il .h). Scritto da Claude il 02/12/2026.

#include "ValdorsoCompagniaDati.h"

#define LOCTEXT_NAMESPACE "ValdorsoCompagnia"

namespace ValdorsoCompagnia
{
	int32 Trova(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome)
	{
		if (Nome.IsEmpty())
		{
			return INDEX_NONE;
		}
		for (int32 I = 0; I < Tutte.Compagnie.Num(); ++I)
		{
			if (Tutte.Compagnie[I].Compagni.Contains(Nome))
			{
				return I;
			}
		}
		return INDEX_NONE;
	}

	FString CapoDi(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome)
	{
		const int32 I = Trova(Tutte, Nome);
		return I == INDEX_NONE ? FString() : Tutte.Compagnie[I].Capo;
	}

	bool Insieme(const FValdorsoCompagnieSalvate& Tutte, const FString& Uno, const FString& Altro)
	{
		const int32 I = Trova(Tutte, Uno);
		return I != INDEX_NONE && Uno != Altro && Tutte.Compagnie[I].Compagni.Contains(Altro);
	}

	FText PercheNoFirma(const FValdorsoCompagnieSalvate& Tutte, const FString& Nome)
	{
		if (Nome.IsEmpty())
		{
			return LOCTEXT("SenzaNome", "Serve un personaggio con il suo nome nel Registro.");
		}
		if (Trova(Tutte, Nome) != INDEX_NONE)
		{
			return LOCTEXT("GiaInCompagnia", "Sei gia' in una compagnia: una sola alla volta.");
		}
		return FText::GetEmpty();
	}

	int32 Firma(FValdorsoCompagnieSalvate& Tutte, const FString& Capo, int64 Adesso)
	{
		if (!PercheNoFirma(Tutte, Capo).IsEmpty())
		{
			return 0;
		}
		FValdorsoCompagnia Nuova;
		Nuova.Numero = FMath::Max(1, Tutte.ProssimoNumero);
		Nuova.Capo = Capo;
		Nuova.Compagni.Add(Capo);
		Nuova.FirmataIl = Adesso;
		Tutte.ProssimoNumero = Nuova.Numero + 1;
		Tutte.Compagnie.Add(Nuova);
		return Nuova.Numero;
	}

	FText PercheNoInvita(const FValdorsoCompagnieSalvate& Tutte, const FString& Capo, const FString& Invitato)
	{
		const int32 I = Trova(Tutte, Capo);
		if (I == INDEX_NONE || Tutte.Compagnie[I].Capo != Capo)
		{
			return LOCTEXT("NonCapo", "Solo il capo di una compagnia puo' invitare.");
		}
		if (Invitato.IsEmpty() || Invitato == Capo)
		{
			return LOCTEXT("NessunInvitato", "Scegli chi invitare.");
		}
		if (Tutte.Compagnie[I].Compagni.Num() >= Massimo)
		{
			return LOCTEXT("Piena", "La compagnia e' al completo: sei compagni al massimo.");
		}
		if (Trova(Tutte, Invitato) != INDEX_NONE)
		{
			return LOCTEXT("InvitatoAltrove", "Ha gia' una compagnia.");
		}
		return FText::GetEmpty();
	}

	bool Entra(FValdorsoCompagnieSalvate& Tutte, int32 Numero, const FString& Nome)
	{
		if (Nome.IsEmpty() || Trova(Tutte, Nome) != INDEX_NONE)
		{
			return false;
		}
		for (FValdorsoCompagnia& C : Tutte.Compagnie)
		{
			if (C.Numero == Numero)
			{
				if (C.Compagni.Num() >= Massimo)
				{
					return false;
				}
				C.Compagni.Add(Nome);
				return true;
			}
		}
		return false;
	}

	bool Lascia(FValdorsoCompagnieSalvate& Tutte, const FString& Nome, FString& OutNuovoCapo, bool& bOutSciolta)
	{
		OutNuovoCapo.Reset();
		bOutSciolta = false;
		const int32 I = Trova(Tutte, Nome);
		if (I == INDEX_NONE)
		{
			return false;
		}
		FValdorsoCompagnia& C = Tutte.Compagnie[I];
		C.Compagni.Remove(Nome);
		if (C.Compagni.Num() == 0)
		{
			Tutte.Compagnie.RemoveAt(I);
			bOutSciolta = true;
			return true;
		}
		if (C.Capo == Nome)
		{
			C.Capo = C.Compagni[0];
			OutNuovoCapo = C.Capo;
		}
		return true;
	}

	bool Sciogli(FValdorsoCompagnieSalvate& Tutte, const FString& Capo, TArray<FString>& OutCompagni)
	{
		OutCompagni.Reset();
		const int32 I = Trova(Tutte, Capo);
		if (I == INDEX_NONE || Tutte.Compagnie[I].Capo != Capo)
		{
			return false;
		}
		OutCompagni = Tutte.Compagnie[I].Compagni;
		Tutte.Compagnie.RemoveAt(I);
		return true;
	}

	TArray<int32> Parti(int32 Monete, int32 Quanti)
	{
		TArray<int32> Fuori;
		if (Monete <= 0 || Quanti <= 0)
		{
			return Fuori;
		}
		const int32 Parte = Monete / Quanti;
		Fuori.Init(Parte, Quanti);
		Fuori[0] += Monete - Parte * Quanti;
		return Fuori;
	}
}

#undef LOCTEXT_NAMESPACE
