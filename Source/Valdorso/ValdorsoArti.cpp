// Valdorso - Le Arti e i gradi dell'artigiano (v0.2.9 voci 8 e 9, 09/12/2026). Scritto da Claude. Vedi ValdorsoArti.h.

#include "ValdorsoArti.h"
#include "ValdorsoBotteghe.h"
#include "ValdorsoOggetti.h"
#include "ValdorsoQualita.h"
#include "ValdorsoZainoDati.h"

#define LOCTEXT_NAMESPACE "ValdorsoArti"

namespace
{
	uint8 ArtiNumero(EValdorsoGradoArte Grado)
	{
		return static_cast<uint8>(Grado);
	}

	bool ArtiValida(EValdorsoArte Arte)
	{
		return static_cast<int32>(Arte) >= 0 && static_cast<int32>(Arte) < ValdorsoArti::NumeroArti;
	}
}

namespace ValdorsoArti
{
	const TCHAR* Nome(EValdorsoArte Arte)
	{
		switch (Arte)
		{
		case EValdorsoArte::Fabbri: return TEXT("fabbri");
		case EValdorsoArte::Armaioli: return TEXT("armaioli");
		case EValdorsoArte::Falegnami: return TEXT("falegnami");
		case EValdorsoArte::Conciatori: return TEXT("conciatori");
		case EValdorsoArte::Cuochi: return TEXT("cuochi");
		case EValdorsoArte::Scrivani: return TEXT("scrivani");
		case EValdorsoArte::Corrieri: return TEXT("corrieri");
		default: return TEXT("erboristi");
		}
	}

	const TCHAR* NomeGrado(EValdorsoGradoArte Grado)
	{
		switch (Grado)
		{
		case EValdorsoGradoArte::Garzone: return TEXT("Garzone");
		case EValdorsoGradoArte::Lavorante: return TEXT("Lavorante");
		case EValdorsoGradoArte::Maestro: return TEXT("Maestro");
		default: return TEXT("Novizio");
		}
	}

	bool Aperta(EValdorsoArte Arte)
	{
		return Arte == EValdorsoArte::Fabbri || Arte == EValdorsoArte::Armaioli || Arte == EValdorsoArte::Falegnami
			|| Arte == EValdorsoArte::Scrivani || Arte == EValdorsoArte::Corrieri;
	}

	bool ConOpere(EValdorsoArte Arte)
	{
		return Arte == EValdorsoArte::Scrivani || Arte == EValdorsoArte::Corrieri;
	}

	int32 OperePer(EValdorsoGradoArte Grado)
	{
		return Grado == EValdorsoGradoArte::Maestro ? OpereMaestro : (Grado == EValdorsoGradoArte::Lavorante ? OpereLavorante : 0);
	}

	int32 Opere(const FValdorsoZaino& Zaino, EValdorsoArte Arte)
	{
		const int32 Indice = static_cast<int32>(Arte);
		return Zaino.OpereArti.IsValidIndex(Indice) ? FMath::Max(0, Zaino.OpereArti[Indice]) : 0;
	}

	void AggiungiOpera(FValdorsoZaino& Zaino, EValdorsoArte Arte, int32 Quante)
	{
		const int32 Indice = static_cast<int32>(Arte);
		if (Indice < 0 || Indice >= NumeroArti || Quante <= 0)
		{
			return;
		}
		if (Zaino.OpereArti.Num() < NumeroArti)
		{
			Zaino.OpereArti.SetNumZeroed(NumeroArti);
		}
		Zaino.OpereArti[Indice] = FMath::Min(Zaino.OpereArti[Indice] + Quante, 100000);
	}

	const TCHAR* NomeOpere(EValdorsoArte Arte)
	{
		return Arte == EValdorsoArte::Corrieri ? TEXT("lettere consegnate a mano") : TEXT("lettere in bella grafia e accordi registrati");
	}

	FName Abilita(EValdorsoArte Arte)
	{
		switch (Arte)
		{
		case EValdorsoArte::Cuochi: return FName(TEXT("Cucina"));
		case EValdorsoArte::Erboristi: return FName(TEXT("Raccolta"));
		case EValdorsoArte::Scrivani: return FName(TEXT("Studio"));
		case EValdorsoArte::Corrieri: return FName(TEXT("Atletica"));
		default: return FName(TEXT("Bottega"));
		}
	}

	bool ArteDelBanco(EValdorsoTipoBanco Banco, EValdorsoArte& OutArte)
	{
		switch (Banco)
		{
		case EValdorsoTipoBanco::Fucina: OutArte = EValdorsoArte::Fabbri; return true;
		case EValdorsoTipoBanco::Armaiolo: OutArte = EValdorsoArte::Armaioli; return true;
		case EValdorsoTipoBanco::Falegname: OutArte = EValdorsoArte::Falegnami; return true;
		default: return false;
		}
	}

	bool ArteDellOggetto(FName IdOggetto, EValdorsoArte& OutArte)
	{
		if (IdOggetto.IsNone())
		{
			return false;
		}
		for (const FValdorsoRicetta& R : ValdorsoBotteghe::Ricette())
		{
			if (R.bForgia && R.Risultato && IdOggetto == FName(R.Risultato) && ArteDelBanco(R.Banco, OutArte))
			{
				return true;
			}
		}
		return false;
	}

	float PuntiPer(EValdorsoGradoArte Grado)
	{
		return 25.f * ArtiNumero(Grado);
	}

	uint8 CapolavoroPer(EValdorsoGradoArte Grado)
	{
		return Grado == EValdorsoGradoArte::Maestro ? ValdorsoQualita::Rara : (Grado == EValdorsoGradoArte::Lavorante ? ValdorsoQualita::Buona : ValdorsoQualita::Comune);
	}

	EValdorsoGradoArte Grado(const FValdorsoZaino& Zaino, EValdorsoArte Arte)
	{
		const int32 Indice = static_cast<int32>(Arte);
		const uint8 Numero = Zaino.GradiArti.IsValidIndex(Indice) ? Zaino.GradiArti[Indice] : 0;
		return static_cast<EValdorsoGradoArte>(FMath::Min<uint8>(Numero, ArtiNumero(EValdorsoGradoArte::Maestro)));
	}

	int32 Quante(const FValdorsoZaino& Zaino, EValdorsoGradoArte Almeno)
	{
		int32 Conto = 0;
		for (int32 i = 0; i < NumeroArti; ++i)
		{
			Conto += ArtiNumero(Grado(Zaino, static_cast<EValdorsoArte>(i))) >= ArtiNumero(Almeno) ? 1 : 0;
		}
		return Conto;
	}

	int32 CapolavoroNelloZaino(const FValdorsoZaino& Zaino, EValdorsoArte Arte, const FString& NomeColono)
	{
		int32 Migliore = -1;
		if (NomeColono.IsEmpty())
		{
			return Migliore;
		}
		// (il nome intero, non un pezzo: "Marchio di Fra, ..." e "Forgiata da Fra" si', "Forgiata da Franco" no)
		const FString Da = TEXT(" da ") + NomeColono;
		const FString Di = TEXT(" di ") + NomeColono + TEXT(",");
		for (const FValdorsoPostoZaino& Posto : Zaino.Posti)
		{
			EValdorsoArte Sua = EValdorsoArte::Fabbri;
			if (Posto.Id.IsNone() || Posto.Quantita <= 0 || !ArteDellOggetto(Posto.Id, Sua) || Sua != Arte)
			{
				continue;
			}
			if (Posto.Provenienza.EndsWith(Da) || Posto.Provenienza.Contains(Di))
			{
				Migliore = FMath::Max(Migliore, static_cast<int32>(Posto.Qualita));
			}
		}
		return Migliore;
	}

	FText PercheNoSale(const FValdorsoZaino& Zaino, EValdorsoArte Arte, float PuntiAbilita, int32 Capolavoro)
	{
		if (!ArtiValida(Arte) || !Aperta(Arte))
		{
			return LOCTEXT("Chiusa", "Quest'Arte non accoglie ancora nessuno: tornera' il suo tempo.");
		}
		const EValdorsoGradoArte Adesso = Grado(Zaino, Arte);
		if (Adesso == EValdorsoGradoArte::Maestro)
		{
			return LOCTEXT("GiaMaestro", "Sei gia' Maestro: piu' su c'e' solo quello che farai.");
		}
		const EValdorsoGradoArte Dopo = static_cast<EValdorsoGradoArte>(ArtiNumero(Adesso) + 1);
		if (PuntiAbilita + KINDA_SMALL_NUMBER < PuntiPer(Dopo))
		{
			return FText::Format(LOCTEXT("PochiPunti", "Per diventare {0} ti servono {1} punti nell'abilita' dell'Arte (ne hai {2})."),
				FText::FromString(NomeGrado(Dopo)), FText::AsNumber(FMath::RoundToInt32(PuntiPer(Dopo))), FText::AsNumber(FMath::FloorToInt32(PuntiAbilita)));
		}
		// contro i tuttologi (chi e' gia' lavorante qui e diventa maestro non occupa un posto in piu' da lavorante)
		if (Dopo == EValdorsoGradoArte::Lavorante && Quante(Zaino, EValdorsoGradoArte::Lavorante) >= LavorantiMassimi)
		{
			return LOCTEXT("TroppiLavoranti", "Sei gia' Lavorante (o Maestro) in due Arti: per salire qui devi lasciarne una.");
		}
		if (Dopo == EValdorsoGradoArte::Maestro && Quante(Zaino, EValdorsoGradoArte::Maestro) >= MaestriMassimi)
		{
			return LOCTEXT("TroppiMaestri", "Si e' Maestro di un'Arte sola: per diventarlo qui devi lasciare l'altra.");
		}
		// (29/12) scrivani e corrieri: al posto del capolavoro, le opere
		if (ConOpere(Arte))
		{
			if (Opere(Zaino, Arte) < OperePer(Dopo))
			{
				return FText::Format(LOCTEXT("PocheOpere", "Per diventare {0} servono {1} {2} (ne hai {3})."),
					FText::FromString(NomeGrado(Dopo)), FText::AsNumber(OperePer(Dopo)), FText::FromString(NomeOpere(Arte)), FText::AsNumber(Opere(Zaino, Arte)));
			}
			return FText::GetEmpty();
		}
		const uint8 Serve = CapolavoroPer(Dopo);
		if (Serve > ValdorsoQualita::Comune && Capolavoro < static_cast<int32>(Serve))
		{
			return FText::Format(LOCTEXT("SenzaCapolavoro", "Per diventare {0} porta un capolavoro: una cosa di quest'Arte fatta da te, almeno {1}."),
				FText::FromString(NomeGrado(Dopo)), FText::FromString(ValdorsoQualita::Nome(Serve)));
		}
		return FText::GetEmpty();
	}

	bool Sali(FValdorsoZaino& Zaino, EValdorsoArte Arte, float PuntiAbilita, int32 Capolavoro)
	{
		if (!PercheNoSale(Zaino, Arte, PuntiAbilita, Capolavoro).IsEmpty())
		{
			return false;
		}
		if (Zaino.GradiArti.Num() < NumeroArti)
		{
			Zaino.GradiArti.SetNumZeroed(NumeroArti);
		}
		Zaino.GradiArti[static_cast<int32>(Arte)] = ArtiNumero(Grado(Zaino, Arte)) + 1;
		return true;
	}

	bool Lascia(FValdorsoZaino& Zaino, EValdorsoArte Arte)
	{
		if (!ArtiValida(Arte) || Grado(Zaino, Arte) == EValdorsoGradoArte::Novizio)
		{
			return false;
		}
		Zaino.GradiArti[static_cast<int32>(Arte)] = 0;
		if (Zaino.OpereArti.IsValidIndex(static_cast<int32>(Arte)))
		{
			Zaino.OpereArti[static_cast<int32>(Arte)] = 0;
		}
		return true;
	}

	FString Marchio(const FString& NomeColono, EValdorsoArte Arte, EValdorsoGradoArte Grado)
	{
		const FString Chi = NomeColono.IsEmpty() ? FString(TEXT("un colono")) : NomeColono;
		if (ArtiNumero(Grado) < ArtiNumero(EValdorsoGradoArte::Lavorante))
		{
			return FString::Printf(TEXT("Forgiata da %s"), *Chi);
		}
		return FString::Printf(TEXT("Marchio di %s, %s dei %s"), *Chi, *FString(NomeGrado(Grado)).ToLower(), Nome(Arte));
	}

	uint8 QualitaFatta(EValdorsoGradoArte Grado, float PuntiAbilita, float Caso)
	{
		// la tabella del Design: quanto spesso Buona e Rara, grado per grado
		static const float Buone[4] = { 0.05f, 0.18f, 0.32f, 0.42f };
		static const float Rare[4] = { 0.f, 0.02f, 0.08f, 0.18f };
		const int32 G = FMath::Clamp<int32>(ArtiNumero(Grado), 0, 3);
		// l'abilita' spinge un poco: a 100 punti (e oltre, con la "mano") fino a 5 centesimi in piu' di fortuna
		const float Tiro = FMath::Clamp(Caso, 0.f, 1.f) + 0.05f * FMath::Clamp(PuntiAbilita / 100.f, 0.f, 1.2f);
		if (Grado == EValdorsoGradoArte::Maestro && Tiro >= 1.02f)
		{
			return ValdorsoQualita::Epica;
		}
		if (Rare[G] > 0.f && Tiro >= 1.f - Rare[G])
		{
			return ValdorsoQualita::Rara;
		}
		if (Tiro >= 1.f - Rare[G] - Buone[G])
		{
			return ValdorsoQualita::Buona;
		}
		return ValdorsoQualita::Comune;
	}

	// --- (17/12, v0.2.9 voce 10) A bottega da un maestro ---

	bool ArteDaMaestro(const FValdorsoZaino& Zaino, EValdorsoArte& OutArte)
	{
		for (int32 i = 0; i < NumeroArti; ++i)
		{
			if (Grado(Zaino, static_cast<EValdorsoArte>(i)) == EValdorsoGradoArte::Maestro)
			{
				OutArte = static_cast<EValdorsoArte>(i);
				return true;
			}
		}
		return false;
	}

	FText PercheNoBottega(EValdorsoGradoArte GradoMaestro, EValdorsoGradoArte GradoAllievo, EValdorsoArte Arte, int32 AllieviDelMaestro,
		bool bAllievoGiaABottega, bool bStessoColono)
	{
		if (bStessoColono)
		{
			return LOCTEXT("BottegaSeStesso", "Non puoi prendere a bottega te stesso.");
		}
		if (GradoMaestro != EValdorsoGradoArte::Maestro || !Aperta(Arte))
		{
			return LOCTEXT("BottegaNonMaestro", "Prende a bottega solo un Maestro, nella sua Arte.");
		}
		if (AllieviDelMaestro >= AllieviMassimi)
		{
			return FText::Format(LOCTEXT("BottegaPiena", "Hai gia' {0} allievi: e' il massimo."), FText::AsNumber(AllieviMassimi));
		}
		if (bAllievoGiaABottega)
		{
			return LOCTEXT("BottegaGiaAllievo", "Sta gia' a bottega da un altro maestro.");
		}
		if (ArtiNumero(GradoAllievo) >= ArtiNumero(EValdorsoGradoArte::Lavorante))
		{
			return FText::Format(LOCTEXT("BottegaGiaImparato", "E' gia' lavorante dei {0}: ha imparato."), FText::FromString(Nome(Arte)));
		}
		return FText::GetEmpty();
	}

	int32 FamaPerGrado(EValdorsoGradoArte Nuovo)
	{
		switch (Nuovo)
		{
		case EValdorsoGradoArte::Garzone: return 1;
		case EValdorsoGradoArte::Lavorante: return 2;
		default: return 0;
		}
	}

	bool HaImparato(EValdorsoGradoArte Grado)
	{
		return ArtiNumero(Grado) >= ArtiNumero(EValdorsoGradoArte::Lavorante);
	}

	float CrescitaABottega(bool bABottega, bool bMaestroVicino)
	{
		if (!bABottega)
		{
			return 1.f;
		}
		return bMaestroVicino ? CrescitaAllievoVicino : CrescitaAllievo;
	}
}

#undef LOCTEXT_NAMESPACE
