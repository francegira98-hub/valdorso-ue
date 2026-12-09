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

	int32 FamaIncarico(int32 Grado)
	{
		return 1 << FMath::Clamp(Grado, 0, 3);
	}

	const TCHAR* NomeFama(int32 Fama)
	{
		if (Fama >= 50)
		{
			return TEXT("Celebre");
		}
		if (Fama >= 20)
		{
			return TEXT("Stimata nella valle");
		}
		return Fama >= 5 ? TEXT("Nota al villaggio") : TEXT("Sconosciuta");
	}

	int32 PremioFama(int32 Fama, int32 Paga)
	{
		const int32 Percento = Fama >= 50 ? 15 : (Fama >= 20 ? 10 : (Fama >= 5 ? 5 : 0));
		if (Percento <= 0 || Paga <= 0)
		{
			return 0;
		}
		return FMath::Max(1, Paga * Percento / 100);
	}

	bool Annota(FValdorsoCompagnieSalvate& Tutte, const FString& Nome, const FString& Testo, int32 Fama, int64 Adesso)
	{
		const int32 Indice = Trova(Tutte, Nome);
		if (!Tutte.Compagnie.IsValidIndex(Indice) || Testo.IsEmpty())
		{
			return false;
		}
		FValdorsoCompagnia& C = Tutte.Compagnie[Indice];
		C.Fama = FMath::Clamp(C.Fama + FMath::Max(0, Fama), 0, 100000);
		FValdorsoRigaCompagnia& Riga = C.Diario.AddDefaulted_GetRef();
		Riga.Quando = Adesso;
		Riga.Testo = Testo.Left(160);
		if (C.Diario.Num() > RigheDiario)
		{
			C.Diario.RemoveAt(0, C.Diario.Num() - RigheDiario);
		}
		return true;
	}

	TArray<FString> RigheDelDiario(const FValdorsoCompagnia& Compagnia, int64 Adesso, int32 Quante)
	{
		TArray<FString> Righe;
		for (int32 i = Compagnia.Diario.Num() - 1; i >= 0 && Righe.Num() < Quante; --i)
		{
			const FValdorsoRigaCompagnia& R = Compagnia.Diario[i];
			const int64 Giorni = FMath::Max<int64>(0, Adesso / 86400 - R.Quando / 86400);
			const FString Quando = Giorni == 0 ? FString(TEXT("oggi")) : (Giorni == 1 ? FString(TEXT("ieri")) : FString::Printf(TEXT("%lld giorni fa"), Giorni));
			Righe.Add(FString::Printf(TEXT("%s: %s"), *Quando, *R.Testo));
		}
		return Righe;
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
