// Valdorso - Le armi in mano (v0.1.4 passo 4.5, provvisorio, 09/11/2026). Scritto da Claude. Vedi ValdorsoArmi.h.

#include "ValdorsoArmi.h"
#include "Valdorso.h"
#include "ValdorsoAspettoComponent.h"
#include "ValdorsoCombattimento.h"
#include "ValdorsoOggetti.h"
#include "ValdorsoQualita.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "ReferenceSkeleton.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "HAL/IConsoleManager.h"
#include "Net/UnrealNetwork.h"

namespace
{
	// I quattro posti: le due mani, il fianco (la spada nel fodero) e la schiena (lo scudo). Valori di serie: provati da Fra
	// il 09/11 (destra: prova 5 giro 1; sinistra: prova 5); si sistemano in gioco con Valdorso.Arma.Prova / Sposta / Presa.
	// (14/11, v0.2.3) il quinto: l'arco, nella sinistra
	const TCHAR* const ArmiNomiPosti[5] = { TEXT("destra"), TEXT("sinistra"), TEXT("fianco"), TEXT("schiena"), TEXT("arco") };
	const TCHAR* const ArmiOssi[5] = { TEXT("hand_r"), TEXT("hand_l"), TEXT("pelvis"), TEXT("spine_05"), TEXT("hand_l") };

	FRotator ArmiDirezione(int32 Quale, int32 Giro)
	{
		static const FRotator Direzioni[6] = { FRotator(0.f, 0.f, 0.f), FRotator(0.f, 180.f, 0.f), FRotator(0.f, 90.f, 0.f),
			FRotator(0.f, -90.f, 0.f), FRotator(90.f, 0.f, 0.f), FRotator(-90.f, 0.f, 0.f) };
		// prima il giro intorno alla lama, poi la direzione
		return (FQuat(Direzioni[FMath::Clamp(Quale, 1, 6) - 1]) * FQuat(FRotator(0.f, 0.f, 90.f * FMath::Clamp(Giro, 0, 3)))).Rotator();
	}

	// (14/11) l'arco: in piedi nella sinistra (da provare in gioco con Valdorso.Arma.Prova arco <1-6> [giro])
	FVector ArmiPos[5] = { FVector(9.f, 3.f, -1.f), FVector(-8.f, -4.f, 1.f), FVector(0.f, -18.f, 12.f), FVector(-5.f, 20.f, 0.f), FVector(-8.f, -3.f, 0.f) };
	FRotator ArmiRot[5] = { ArmiDirezione(5, 1), ArmiDirezione(5, 0), ArmiDirezione(6, 0), ArmiDirezione(3, 0), ArmiDirezione(5, 1) };

	/** Il posto dal suo nome ("destra", "s", "fianco"...); -1 se non c'e'. */
	int32 ArmiPosto(const TArray<FString>& Argomenti)
	{
		if (Argomenti.Num() == 0)
		{
			return -1;
		}
		for (int32 i = 0; i < ValdorsoArmi::NumeroPosti; ++i)
		{
			if (FString(ArmiNomiPosti[i]).StartsWith(Argomenti[0], ESearchCase::IgnoreCase))
			{
				return i;
			}
		}
		return -1;
	}

	void ArmiScrivi(int32 Posto, const TCHAR* Come)
	{
		const FVector& Pos = ArmiPos[Posto];
		const FRotator& Rot = ArmiRot[Posto];
		UE_LOG(LogValdorso, Display, TEXT("Valdorso.Arma.Presa %s %.1f %.1f %.1f %.1f %.1f %.1f  (%s: da mandare a Claude)"),
			ArmiNomiPosti[Posto], Pos.X, Pos.Y, Pos.Z, Rot.Pitch, Rot.Yaw, Rot.Roll, Come);
	}

	void ArmiRimettiTutte(UWorld* Mondo)
	{
		if (!Mondo)
		{
			return;
		}
		for (TActorIterator<ACharacter> It(Mondo); It; ++It)
		{
			if (UValdorsoArmiComponent* Armi = UValdorsoArmiComponent::Di(*It))
			{
				Armi->Mostra();
			}
		}
	}

	const TCHAR* ArmiSpiega = TEXT(" (posti: destra, sinistra, fianco, schiena, arco)");

	// (14/11, v0.2.3) le animazioni dei colpi per famiglia: 0 = sempre il pugno (se qualcosa si vede storto)
	TAutoConsoleVariable<int32> CVarArmiAnimazioni(
		TEXT("Valdorso.Armi.Animazioni"),
		1,
		TEXT("1 = ogni famiglia d'arma colpisce con la sua animazione (Greystone); 0 = tutte con il gesto del pugno."));

	// --- (09/12, v0.2.9 voce 5) l'armatura addosso: gli otto pezzi e il loro osso. Dove e come stanno sull'osso lo
	// CALCOLA il gioco dallo scheletro del corpo che si vede, nella sua posa di riposo (ArmiPresaCalcolata): i primi
	// numeri messi a calcolo da Claude erano sbagliati (prova di Fra del 09/12: il pettorale stava sdraiato in avanti).
	// I pezzi della chat 3D hanno l'origine al centro dello spazio vuoto, Z in alto (verso il gomito o il ginocchio) e il
	// davanti verso +X. Quello che resta da aggiustare a occhio e' una correzione piccola (ArmiPosPezzi / ArmiRotPezzi, in
	// cm e gradi negli assi del pezzo: di serie zero), con Valdorso.Armatura.Presa.
	const TCHAR* const ArmiNomiPezzi[8] = { TEXT("Elmo"), TEXT("Pettorale"), TEXT("SpallaccioSx"), TEXT("SpallaccioDx"), TEXT("BraccialeSx"),
		TEXT("BraccialeDx"), TEXT("SchiniereSx"), TEXT("SchiniereDx") };
	const TCHAR* const ArmiOssiPezzi[8] = { TEXT("head"), TEXT("spine_04"), TEXT("clavicle_l"), TEXT("clavicle_r"), TEXT("lowerarm_l"),
		TEXT("lowerarm_r"), TEXT("calf_l"), TEXT("calf_r") };
	// (per bracciali e schinieri: l'osso dopo, cioe' la mano o il piede; il pezzo sta a meta' strada)
	const TCHAR* const ArmiOssiDopo[8] = { nullptr, nullptr, nullptr, nullptr, TEXT("hand_l"), TEXT("hand_r"), TEXT("foot_l"), TEXT("foot_r") };
	const int32 ArmiPostiPezzi[8] = { 1, 2, 3, 3, 4, 4, 5, 5 };
	FVector ArmiPosPezzi[8] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector,
		FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	FRotator ArmiRotPezzi[8] = { FRotator::ZeroRotator, FRotator::ZeroRotator, FRotator::ZeroRotator, FRotator::ZeroRotator, FRotator::ZeroRotator,
		FRotator::ZeroRotator, FRotator::ZeroRotator, FRotator::ZeroRotator };

	/** Un osso nella posa di riposo del modello, nello spazio del corpo (falso se quel corpo non ha l'osso). */
	bool ArmiOssoRiposo(const USkeletalMeshComponent* Corpo, const TCHAR* Nome, FTransform& Out)
	{
		const USkeletalMesh* Modello = Corpo ? Corpo->GetSkeletalMeshAsset() : nullptr;
		if (!Modello || !Nome)
		{
			return false;
		}
		const FReferenceSkeleton& Scheletro = Modello->GetRefSkeleton();
		const int32 Indice = Scheletro.FindBoneIndex(FName(Nome));
		if (Indice == INDEX_NONE)
		{
			return false;
		}
		Out = Scheletro.GetRefBonePose()[Indice];
		for (int32 Padre = Scheletro.GetParentIndex(Indice); Padre != INDEX_NONE; Padre = Scheletro.GetParentIndex(Padre))
		{
			Out = Out * Scheletro.GetRefBonePose()[Padre];
		}
		return true;
	}

	/**
	 * Come sta un pezzo rispetto al suo osso, calcolato dalla posa di riposo: dritto (Z in alto, il davanti dove guarda
	 * il colono) per elmo, pettorale e spallacci; lungo l'osso, a meta' fra gomito e polso (o ginocchio e caviglia), per
	 * bracciali e schinieri. Falso se a quel corpo mancano le ossa.
	 */
	bool ArmiPresaCalcolata(const USkeletalMeshComponent* Corpo, int32 Quale, FTransform& Out)
	{
		FTransform Osso;
		FTransform SpallaSx;
		FTransform SpallaDx;
		if (Quale < 0 || Quale >= 8 || !ArmiOssoRiposo(Corpo, ArmiOssiPezzi[Quale], Osso) || !ArmiOssoRiposo(Corpo, TEXT("upperarm_l"), SpallaSx)
			|| !ArmiOssoRiposo(Corpo, TEXT("upperarm_r"), SpallaDx))
		{
			return false;
		}
		// dove guarda il colono, dalle spalle (cosi' non serve sapere com'e' girato il modello)
		const FVector Su = FVector::UpVector;
		FVector Destra = SpallaDx.GetLocation() - SpallaSx.GetLocation();
		Destra.Z = 0.0;
		if (!Destra.Normalize())
		{
			return false;
		}
		const FVector Avanti = FVector::CrossProduct(Destra, Su);
		FVector Centro = Osso.GetLocation();
		FQuat Verso = FRotationMatrix::MakeFromZX(Su, Avanti).ToQuat();
		if (Quale == 0)
		{
			// l'osso della testa sta alla base del cranio: il centro della testa e' un palmo piu' su, un dito piu' avanti
			Centro += Su * 10.0 + Avanti * 2.0;
		}
		else if (Quale == 1)
		{
			// il torace: in mezzo alle spalle, meta' dei suoi 46 cm sotto le clavicole
			Centro = (SpallaSx.GetLocation() + SpallaDx.GetLocation()) * 0.5 - Su * 21.0;
		}
		else if (Quale == 2 || Quale == 3)
		{
			// il centro della spalla: dove comincia il braccio
			Centro = (Quale == 2 ? SpallaSx : SpallaDx).GetLocation() + Su * 2.0;
		}
		else
		{
			FTransform Dopo;
			if (!ArmiOssoRiposo(Corpo, ArmiOssiDopo[Quale], Dopo))
			{
				return false;
			}
			const FVector Lungo = (Osso.GetLocation() - Dopo.GetLocation()).GetSafeNormal();
			if (Lungo.IsNearlyZero())
			{
				return false;
			}
			Centro = (Osso.GetLocation() + Dopo.GetLocation()) * 0.5;
			Verso = FRotationMatrix::MakeFromZX(Lungo, Avanti).ToQuat();
		}
		Out = FTransform(Verso, Centro).GetRelativeTransform(Osso);
		Out.SetScale3D(FVector::OneVector);
		return true;
	}

	FAutoConsoleCommandWithWorldAndArgs ComandoArmaturaPresa(
		TEXT("Valdorso.Armatura.Presa"),
		TEXT("Valdorso.Armatura.Presa <pezzo> <x> <y> <z> <pitch> <yaw> <roll>: la correzione a occhio di un pezzo d'armatura (cm e gradi negli assi del pezzo: x avanti, y a destra, z in alto; di serie tutto zero, il posto lo calcola il gioco). Senza numeri: scrive quelli di adesso. Pezzi: Elmo, Pettorale, SpallaccioSx, SpallaccioDx, BraccialeSx, BraccialeDx, SchiniereSx, SchiniereDx (o Tutti, senza numeri)."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			auto Scrivi = [](int32 Pezzo)
			{
				UE_LOG(LogValdorso, Display, TEXT("Valdorso.Armatura.Presa %s %.1f %.1f %.1f %.1f %.1f %.1f  (osso %s: da mandare a Claude)"), ArmiNomiPezzi[Pezzo],
					ArmiPosPezzi[Pezzo].X, ArmiPosPezzi[Pezzo].Y, ArmiPosPezzi[Pezzo].Z, ArmiRotPezzi[Pezzo].Pitch, ArmiRotPezzi[Pezzo].Yaw, ArmiRotPezzi[Pezzo].Roll,
					ArmiOssiPezzi[Pezzo]);
			};
			int32 Quale = INDEX_NONE;
			for (int32 i = 0; i < 8; ++i)
			{
				if (Argomenti.Num() > 0 && Argomenti[0].Equals(ArmiNomiPezzi[i], ESearchCase::IgnoreCase))
				{
					Quale = i;
				}
			}
			if (Quale == INDEX_NONE)
			{
				// senza un pezzo (o con "Tutti"): li scrive tutti
				for (int32 i = 0; i < 8; ++i)
				{
					Scrivi(i);
				}
				return;
			}
			if (Argomenti.Num() >= 7)
			{
				ArmiPosPezzi[Quale] = FVector(FCString::Atof(*Argomenti[1]), FCString::Atof(*Argomenti[2]), FCString::Atof(*Argomenti[3]));
				ArmiRotPezzi[Quale] = FRotator(FCString::Atof(*Argomenti[4]), FCString::Atof(*Argomenti[5]), FCString::Atof(*Argomenti[6]));
				ArmiRimettiTutte(Mondo);
			}
			Scrivi(Quale);
		}));

	FAutoConsoleCommandWithWorldAndArgs ComandoArmaPresa(
		TEXT("Valdorso.Arma.Presa"),
		TEXT("Valdorso.Arma.Presa <posto> <x> <y> <z> <pitch> <yaw> <roll>: come sta l'arma (cm e gradi, rispetto all'osso). Senza numeri: scrive quelli di adesso. Posti: destra, sinistra, fianco, schiena."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const int32 Posto = ArmiPosto(Argomenti);
			if (Posto < 0)
			{
				UE_LOG(LogValdorso, Display, TEXT("Valdorso.Arma.Presa: quale posto?%s"), ArmiSpiega);
				return;
			}
			if (Argomenti.Num() >= 7)
			{
				ArmiPos[Posto] = FVector(FCString::Atof(*Argomenti[1]), FCString::Atof(*Argomenti[2]), FCString::Atof(*Argomenti[3]));
				ArmiRot[Posto] = FRotator(FCString::Atof(*Argomenti[4]), FCString::Atof(*Argomenti[5]), FCString::Atof(*Argomenti[6]));
				ArmiRimettiTutte(Mondo);
			}
			ArmiScrivi(Posto, TEXT("presa"));
		}));

	// (09/11) Per trovare in fretta il verso giusto: sei direzioni della lama (o della faccia dello scudo) e quattro giri.
	FAutoConsoleCommandWithWorldAndArgs ComandoArmaProva(
		TEXT("Valdorso.Arma.Prova"),
		TEXT("Valdorso.Arma.Prova <posto> <1-6> [giro 0-3]: prova una delle sei direzioni dell'arma (e quanto e' girata). Posti: destra, sinistra, fianco, schiena."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const int32 Posto = ArmiPosto(Argomenti);
			if (Posto < 0)
			{
				UE_LOG(LogValdorso, Display, TEXT("Valdorso.Arma.Prova: quale posto?%s"), ArmiSpiega);
				return;
			}
			const int32 Quale = Argomenti.Num() > 1 ? FCString::Atoi(*Argomenti[1]) : 1;
			const int32 Giro = Argomenti.Num() > 2 ? FCString::Atoi(*Argomenti[2]) : 0;
			ArmiRot[Posto] = ArmiDirezione(Quale, Giro);
			ArmiRimettiTutte(Mondo);
			ArmiScrivi(Posto, TEXT("prova"));
		}));

	// (09/11) Spostare un poco l'arma (cm, lungo gli assi dell'osso): Valdorso.Arma.Sposta destra 0 0 -3
	FAutoConsoleCommandWithWorldAndArgs ComandoArmaSposta(
		TEXT("Valdorso.Arma.Sposta"),
		TEXT("Valdorso.Arma.Sposta <posto> <dx> <dy> <dz>: sposta l'arma di qualche cm (lungo gli assi dell'osso). Posti: destra, sinistra, fianco, schiena."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Argomenti, UWorld* Mondo)
		{
			const int32 Posto = ArmiPosto(Argomenti);
			if (Posto < 0 || Argomenti.Num() < 4)
			{
				UE_LOG(LogValdorso, Display, TEXT("Valdorso.Arma.Sposta <posto> <dx> <dy> <dz>%s"), ArmiSpiega);
				return;
			}
			ArmiPos[Posto] += FVector(FCString::Atof(*Argomenti[1]), FCString::Atof(*Argomenti[2]), FCString::Atof(*Argomenti[3]));
			ArmiRimettiTutte(Mondo);
			ArmiScrivi(Posto, TEXT("sposta"));
		}));
}

namespace ValdorsoArmi
{
	FString PercorsoModello(FName Id)
	{
		const FString Nome = FString::Printf(TEXT("SM_Arma_%s"), *Id.ToString());
		return FString::Printf(TEXT("/Game/Valle/Pericoli/Armi/%s.%s"), *Nome, *Nome);
	}

	FTransform Presa(int32 Posto)
	{
		const int32 Quale = FMath::Clamp(Posto, 0, NumeroPosti - 1);
		return FTransform(ArmiRot[Quale], ArmiPos[Quale]);
	}

	FName Osso(int32 Posto)
	{
		return FName(ArmiOssi[FMath::Clamp(Posto, 0, NumeroPosti - 1)]);
	}

	int32 PostoDelPezzo(int32 Pezzo)
	{
		return ArmiPostiPezzi[FMath::Clamp(Pezzo, 0, PezziArmatura - 1)];
	}

	FString ModelloArmatura(FName IdOggetto, int32 Pezzo)
	{
		// "Spallacci_Cuoio" -> il pezzo ("Spallacci") e il corredo ("Cuoio")
		FString Parte;
		FString Corredo;
		const FValdorsoTipoOggetto* Tipo = IdOggetto.IsNone() ? nullptr : ValdorsoOggetti::Trova(IdOggetto);
		if (Pezzo < 0 || Pezzo >= PezziArmatura || !Tipo || Tipo->PostoArmatura != PostoDelPezzo(Pezzo)
			|| !IdOggetto.ToString().Split(TEXT("_"), &Parte, &Corredo) || Corredo.IsEmpty())
		{
			return FString();
		}
		static const TCHAR* const Modelli[8] = { TEXT("Elmo"), TEXT("Pettorale"), TEXT("Spallaccio_Sx"), TEXT("Spallaccio_Dx"), TEXT("Bracciale_Sx"),
			TEXT("Bracciale_Dx"), TEXT("Schiniere_Sx"), TEXT("Schiniere_Dx") };
		return FString::Printf(TEXT("SM_Armatura_%s_%s"), *Corredo, Modelli[Pezzo]);
	}

	FName OssoArmatura(int32 Pezzo)
	{
		return FName(ArmiOssiPezzi[FMath::Clamp(Pezzo, 0, PezziArmatura - 1)]);
	}

	FTransform PresaArmatura(int32 Pezzo)
	{
		const int32 Quale = FMath::Clamp(Pezzo, 0, PezziArmatura - 1);
		return FTransform(ArmiRotPezzi[Quale], ArmiPosPezzi[Quale]);
	}

	UAnimSequenceBase* AnimazioneColpo(FName IdArma, int32 Numero, float& OutIstante, float& OutVelocita)
	{
		OutIstante = 0.5f;
		OutVelocita = 1.f;
		if (CVarArmiAnimazioni.GetValueOnGameThread() == 0)
		{
			return nullptr;
		}
		// (14/11) prima i colpi degli eroi di Paragon portati da porta_armi_paragon.py, se ci sono: Grux per le asce e
		// le mazze (destro e sinistro a turno), Aurora per i pugnali (tre colpi a giro), la lancia della Free Animation Library
		// per le aste. Se mancano, Greystone come prima.
		const auto CaricaColpo = [](const TCHAR* Eroe, const TCHAR* Quale) -> UAnimSequenceBase*
		{
			const FString Dove = FString::Printf(TEXT("/Game/Fab/Armi/%s/%s.%s"), Eroe, Quale, Quale);
			return LoadObject<UAnimSequenceBase>(nullptr, *Dove, nullptr, LOAD_NoWarn | LOAD_Quiet);
		};
		const int32 Turno = FMath::Abs(Numero);
		UAnimSequenceBase* DiEroe = nullptr;
		switch (ValdorsoQualita::Famiglia(IdArma))
		{
		// (15/11) gli istanti del colpo sono misurati (controlla_animazioni.py: quando la mano va piu' veloce, piu' un
		// soffio): i colpi di Paragon colpiscono presto e poi tornano in guardia piano.
		case EValdorsoFamigliaArma::Pugnali:
		{
			static const TCHAR* ColpiAurora[] = {TEXT("Aurora_Rapido_A"), TEXT("Aurora_Rapido_B"), TEXT("Aurora_Rapido_C")};
			static const float IstantiAurora[] = {0.32f, 0.29f, 0.26f};
			DiEroe = CaricaColpo(TEXT("Aurora"), ColpiAurora[Turno % 3]);
			if (DiEroe) { OutIstante = IstantiAurora[Turno % 3]; OutVelocita = 1.1f; }
			break;
		}
		case EValdorsoFamigliaArma::Asce:
			DiEroe = CaricaColpo(TEXT("Grux"), (Turno % 2) == 0 ? TEXT("Grux_Destro_A") : TEXT("Grux_Sinistro_A"));
			if (DiEroe) { OutIstante = 0.24f; OutVelocita = 1.f; }
			break;
		case EValdorsoFamigliaArma::Mazze:
			DiEroe = CaricaColpo(TEXT("Grux"), (Turno % 2) == 0 ? TEXT("Grux_Destro_B") : TEXT("Grux_Sinistro_B"));
			if (DiEroe) { OutIstante = (Turno % 2) == 0 ? 0.22f : 0.28f; OutVelocita = 0.95f; }
			break;
		case EValdorsoFamigliaArma::Aste:
		{
			// tre affondi della Free Animation Library a giro (misurati: il 2 colpisce a 1,4 s, il 5 a 2,6, il 6 a 1,4)
			static const TCHAR* Affondi[] = {TEXT("Lancia_Colpo_2"), TEXT("Lancia_Colpo_5"), TEXT("Lancia_Colpo_6")};
			static const float IstantiAffondi[] = {0.24f, 0.56f, 0.62f};
			DiEroe = CaricaColpo(TEXT("Lancia"), Affondi[Turno % 3]);
			if (DiEroe) { OutIstante = IstantiAffondi[Turno % 3]; OutVelocita = 1.3f; }
			break;
		}
		default:
			break;
		}
		if (DiEroe)
		{
			return DiEroe;
		}
		// quale animazione, quando arriva il colpo (frazione della durata) e quanto in fretta
		const TCHAR* Nome = nullptr;
		switch (ValdorsoQualita::Famiglia(IdArma))
		{
		// (15/11) istanti misurati: Rapido 28%, Medio 20%, Pesante e Dall_Alto 21% (piu' un soffio)
		case EValdorsoFamigliaArma::Pugnali: Nome = TEXT("Spada_Rapido"); OutIstante = 0.30f; OutVelocita = 1.2f; break;
		case EValdorsoFamigliaArma::Spade:
			Nome = (Numero % 2) == 0 ? TEXT("Spada_Rapido") : TEXT("Spada_Medio");
			OutIstante = (Numero % 2) == 0 ? 0.30f : 0.23f;
			OutVelocita = (Numero % 2) == 0 ? 1.05f : 1.15f;
			break;
		case EValdorsoFamigliaArma::Asce: Nome = TEXT("Spada_Pesante"); OutIstante = 0.24f; OutVelocita = 0.95f; break;
		case EValdorsoFamigliaArma::Mazze: Nome = TEXT("Spada_Dall_Alto"); OutIstante = 0.24f; OutVelocita = 0.9f; break;
		case EValdorsoFamigliaArma::Aste: Nome = TEXT("Spada_Medio"); OutIstante = 0.23f; OutVelocita = 1.1f; break;
		case EValdorsoFamigliaArma::Scudo: Nome = TEXT("Spada_Parata"); OutIstante = 0.35f; OutVelocita = 1.3f; break;
		default: return nullptr;
		}
		const FString Percorso = FString::Printf(TEXT("/Game/Fab/Armi/Spada/%s.%s"), Nome, Nome);
		return LoadObject<UAnimSequenceBase>(nullptr, *Percorso, nullptr, LOAD_NoWarn | LOAD_Quiet);
	}
}

USkeletalMeshComponent* UValdorsoArmiComponent::Mano() const
{
	// (09/11) le mani che si vedono: quelle del corpo MetaHuman (ha altre misure del manichino), se c'e'
	const ACharacter* Corpo = Cast<ACharacter>(GetOwner());
	if (const UValdorsoAspettoComponent* Aspetto = GetOwner() ? GetOwner()->FindComponentByClass<UValdorsoAspettoComponent>() : nullptr)
	{
		USkeletalMeshComponent* Visibile = Aspetto->GetCorpoVisibile();
		if (Visibile && Visibile->DoesSocketExist(ValdorsoArmi::Osso(ValdorsoArmi::PostoDestra)))
		{
			return Visibile;
		}
	}
	return Corpo ? Corpo->GetMesh() : nullptr;
}

void UValdorsoArmiComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	// il corpo MetaHuman arriva (o cambia) dopo: le armi passano nelle sue mani
	USkeletalMeshComponent* Dove = Mano();
	bool bSpostare = (InDestra && InDestra->IsVisible() && InDestra->GetAttachParent() != Dove)
		|| (InSinistra && InSinistra->IsVisible() && InSinistra->GetAttachParent() != Dove);
	// (09/12, v0.2.9 voce 5) anche i pezzi dell'armatura seguono il corpo che si vede
	for (const TObjectPtr<UStaticMeshComponent>& UnPezzo : Addosso)
	{
		bSpostare |= UnPezzo && UnPezzo->IsVisible() && UnPezzo->GetAttachParent() != Dove;
	}
	if (bSpostare)
	{
		Mostra();
	}
}

UValdorsoArmiComponent::UValdorsoArmiComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.5f;
	SetIsReplicatedByDefault(true);
}

UValdorsoArmiComponent* UValdorsoArmiComponent::Di(const AActor* Chi)
{
	return Chi ? Chi->FindComponentByClass<UValdorsoArmiComponent>() : nullptr;
}

void UValdorsoArmiComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UValdorsoArmiComponent, Destra);
	DOREPLIFETIME(UValdorsoArmiComponent, Sinistra);
	DOREPLIFETIME(UValdorsoArmiComponent, bRiposte);
	DOREPLIFETIME(UValdorsoArmiComponent, Indossati);
}

void UValdorsoArmiComponent::BeginPlay()
{
	Super::BeginPlay();
	Mostra();
}

void UValdorsoArmiComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// (09/12, v0.2.9 voce 5) via anche i pezzi dell'armatura
	for (TObjectPtr<UStaticMeshComponent>& UnPezzo : Addosso)
	{
		if (UnPezzo)
		{
			UnPezzo->DestroyComponent();
			UnPezzo = nullptr;
		}
	}
	for (TObjectPtr<UStaticMeshComponent>* Parte : { &InDestra, &InSinistra })
	{
		if (*Parte)
		{
			(*Parte)->DestroyComponent();
			*Parte = nullptr;
		}
	}
	Super::EndPlay(EndPlayReason);
}

void UValdorsoArmiComponent::Imposta(FName NuovaDestra, FName NuovaSinistra)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || (NuovaDestra == Destra && NuovaSinistra == Sinistra))
	{
		return;
	}
	// prendere in mano un'arma nuova dallo zaino la sfodera
	if ((NuovaDestra != Destra && !NuovaDestra.IsNone()) || (NuovaSinistra != Sinistra && !NuovaSinistra.IsNone()))
	{
		bRiposte = false;
		bRiposteMostrate = false;
	}
	Destra = NuovaDestra;
	Sinistra = NuovaSinistra;
	// sul server (o giocando da soli) OnRep non arriva: si mostra subito
	Mostra();
}

void UValdorsoArmiComponent::ImpostaArmatura(const TArray<FName>& Nuova)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || Nuova == Indossati)
	{
		return;
	}
	Indossati = Nuova;
	// (sul server che ha anche lo schermo: da soli, o chi ospita)
	Mostra();
}

const FValdorsoTipoOggetto* UValdorsoArmiComponent::ArmaPortata() const
{
	const FValdorsoTipoOggetto* Tipo = Destra.IsNone() ? nullptr : ValdorsoOggetti::Trova(Destra);
	return Tipo && Tipo->Posto == EValdorsoPosto::ManoDestra ? Tipo : nullptr;
}

const FValdorsoTipoOggetto* UValdorsoArmiComponent::ScudoPortato() const
{
	const FValdorsoTipoOggetto* Tipo = Sinistra.IsNone() ? nullptr : ValdorsoOggetti::Trova(Sinistra);
	return Tipo && Tipo->Posto == EValdorsoPosto::ManoSinistra ? Tipo : nullptr;
}

const FValdorsoTipoOggetto* UValdorsoArmiComponent::Arma() const
{
	return bRiposte ? nullptr : ArmaPortata();
}

const FValdorsoTipoOggetto* UValdorsoArmiComponent::Scudo() const
{
	return bRiposte ? nullptr : ScudoPortato();
}

void UValdorsoArmiComponent::ServerAlterna_Implementation()
{
	if (!ArmaPortata() && !ScudoPortato())
	{
		return;
	}
	const UWorld* Mondo = GetWorld();
	const double OraMondo = Mondo ? Mondo->GetTimeSeconds() : 0.0;
	if (OraMondo < ProssimoCambio)
	{
		return;
	}
	ProssimoCambio = OraMondo + 0.6;
	bRiposte = !bRiposte;
	// sul server (o da soli) OnRep non arriva
	OnRep_Armi();
}

void UValdorsoArmiComponent::OnRep_Armi()
{
	// il suono del fodero (o delle cinghie dello scudo) quando si ripone o si sfodera, non quando si entra in gioco
	const bool bCambiato = bRiposte != bRiposteMostrate;
	bRiposteMostrate = bRiposte;
	if (bCambiato && HasBegunPlay() && GetOwner() && GetNetMode() != NM_DedicatedServer)
	{
		const TCHAR* Nome = bRiposte ? TEXT("S_Fodero_Riponi") : TEXT("S_Fodero_Sfodera");
		ValdorsoCombattimento::Suona(GetWorld(), ValdorsoCombattimento::SuonoPericoli(Nome), GetOwner()->GetActorLocation(), 1500.f,
			1.f, FMath::FRandRange(0.95f, 1.05f));
	}
	Mostra();
}

void UValdorsoArmiComponent::Mostra()
{
	// un server senza finestra non disegna niente
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// riposte: la spada nel fodero al fianco, lo scudo dietro la schiena; (14/11) l'arco nella sinistra, riposto sulla schiena
	const FValdorsoTipoOggetto* Portata = ArmaPortata();
	const bool bArco = Portata && Portata->bDueMani;
	InDestra = Pezzo(InDestra, Portata ? Destra : NAME_None, bArco ? (bRiposte ? ValdorsoArmi::PostoSchiena : ValdorsoArmi::PostoArco)
		: (bRiposte ? ValdorsoArmi::PostoFianco : ValdorsoArmi::PostoDestra));
	InSinistra = Pezzo(InSinistra, ScudoPortato() ? Sinistra : NAME_None, bRiposte ? ValdorsoArmi::PostoSchiena : ValdorsoArmi::PostoSinistra);
	// (09/12, v0.2.9 voce 5) l'armatura addosso: otto pezzi sulle loro ossa
	Addosso.SetNum(ValdorsoArmi::PezziArmatura);
	for (int32 i = 0; i < ValdorsoArmi::PezziArmatura; ++i)
	{
		Addosso[i] = PezzoArmatura(Addosso[i], i);
	}
}

UStaticMeshComponent* UValdorsoArmiComponent::PezzoArmatura(UStaticMeshComponent* Attuale, int32 Quale)
{
	USkeletalMeshComponent* Corpo = Mano();
	const int32 Posto = ValdorsoArmi::PostoDelPezzo(Quale);
	const FName Id = Indossati.IsValidIndex(Posto - 1) ? Indossati[Posto - 1] : FName();
	const FString Nome = ValdorsoArmi::ModelloArmatura(Id, Quale);
	UStaticMesh* Modello = nullptr;
	if (!Nome.IsEmpty() && Corpo)
	{
		Modello = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Valle/Armature/%s.%s"), *Nome, *Nome), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Modello)
		{
			// (l'importazione dei .glb puo' mettere il modello in una sottocartella, come per le armi)
			Modello = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Valle/Armature/%s/StaticMeshes/%s.%s"), *Nome, *Nome, *Nome), nullptr,
				LOAD_NoWarn | LOAD_Quiet);
		}
		if (!Modello)
		{
			UE_LOG(LogValdorso, Warning, TEXT("Armature: manca il modello %s (Menu Valdorso -> Mura: 17, le armature)."), *Nome);
		}
	}
	if (!Modello)
	{
		if (Attuale)
		{
			Attuale->SetVisibility(false);
			Attuale->SetStaticMesh(nullptr);
		}
		return Attuale;
	}
	if (!Attuale)
	{
		Attuale = NewObject<UStaticMeshComponent>(GetOwner());
		Attuale->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Attuale->SetGenerateOverlapEvents(false);
		Attuale->SetCanEverAffectNavigation(false);
		Attuale->SetCastShadow(true);
		Attuale->SetIsReplicated(false);
		Attuale->RegisterComponent();
	}
	Attuale->SetStaticMesh(Modello);
	// (se il corpo che si vede non ha quell'osso il pezzo si attacca alla radice: si vede storto, e si capisce subito)
	Attuale->AttachToComponent(Corpo, FAttachmentTransformRules::SnapToTargetNotIncludingScale, ValdorsoArmi::OssoArmatura(Quale));
	// (09/12) il posto lo calcola il gioco dallo scheletro; sopra, la correzione a occhio (prima lei, negli assi del pezzo)
	FTransform Calcolata = FTransform::Identity;
	if (!ArmiPresaCalcolata(Corpo, Quale, Calcolata))
	{
		UE_LOG(LogValdorso, Warning, TEXT("Armature: al corpo che si vede mancano le ossa per %s."), *Nome);
	}
	Attuale->SetRelativeTransform(ValdorsoArmi::PresaArmatura(Quale) * Calcolata);
	Attuale->SetVisibility(true);
	return Attuale;
}

UStaticMeshComponent* UValdorsoArmiComponent::Pezzo(UStaticMeshComponent* Attuale, FName Id, int32 Posto)
{
	USkeletalMeshComponent* Manichino = Mano();
	UStaticMesh* Modello = nullptr;
	if (!Id.IsNone() && Manichino)
	{
		const FString Percorso = ValdorsoArmi::PercorsoModello(Id);
		Modello = LoadObject<UStaticMesh>(nullptr, *Percorso, nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!Modello)
		{
			// (09/11) l'importazione dei .glb mette il modello in una sottocartella: Armi/SM_Arma_X/StaticMeshes/SM_Arma_X
			const FString Nome = FString::Printf(TEXT("SM_Arma_%s"), *Id.ToString());
			const FString Dentro = FString::Printf(TEXT("/Game/Valle/Pericoli/Armi/%s/StaticMeshes/%s.%s"), *Nome, *Nome, *Nome);
			Modello = LoadObject<UStaticMesh>(nullptr, *Dentro, nullptr, LOAD_NoWarn | LOAD_Quiet);
		}
		if (!Modello)
		{
			UE_LOG(LogValdorso, Warning, TEXT("Armi: manca il modello %s (Menu Valdorso -> Pericoli: importa i pericoli)."), *Percorso);
		}
	}
	if (!Modello)
	{
		if (Attuale)
		{
			Attuale->SetVisibility(false);
			Attuale->SetStaticMesh(nullptr);
		}
		return Attuale;
	}
	if (!Attuale)
	{
		Attuale = NewObject<UStaticMeshComponent>(GetOwner());
		Attuale->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Attuale->SetGenerateOverlapEvents(false);
		Attuale->SetCanEverAffectNavigation(false);
		Attuale->SetCastShadow(true);
		Attuale->SetIsReplicated(false);
		Attuale->RegisterComponent();
	}
	Attuale->SetStaticMesh(Modello);
	Attuale->AttachToComponent(Manichino, FAttachmentTransformRules::SnapToTargetNotIncludingScale, ValdorsoArmi::Osso(Posto));
	Attuale->SetRelativeTransform(ValdorsoArmi::Presa(Posto));
	Attuale->SetVisibility(true);
	return Attuale;
}
