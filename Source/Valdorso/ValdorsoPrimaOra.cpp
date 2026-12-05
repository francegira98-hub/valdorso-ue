// Valdorso - La prima ora guidata del nuovo colono (vedi il .h). Scritto da Claude il 02/12/2026.
// Unity build: le cose del namespace anonimo cominciano con PrimaOra.

#include "ValdorsoPrimaOra.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoTaccuino.h"
#include "ValdorsoZaino.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
	struct FPrimaOraPasso
	{
		const TCHAR* Segno;
		const TCHAR* Consiglio;
		const TCHAR* Fatto;
	};

	const FPrimaOraPasso GPrimaOraPassi[] =
	{
		{ TEXT("Parla"),
			TEXT("Avvicinati a un abitante del villaggio e parlagli: qui le cose si imparano chiedendo."),
			TEXT("Hai parlato con la gente della valle.") },
		{ TEXT("Luogo"),
			TEXT("Guardati intorno e cammina: ogni luogo che trovi finisce nel tuo taccuino."),
			TEXT("Hai scoperto il tuo primo luogo: è nel taccuino.") },
		{ TEXT("Siedi"),
			TEXT("Trova una panca e siediti: da seduti ci si riposa, e si ascolta."),
			TEXT("Ti sei seduto a riprendere fiato.") },
		{ TEXT("Gilda"),
			TEXT("Cerca la bacheca della Gilda e stacca un foglio: è così che un colono trova lavoro."),
			TEXT("Hai preso il tuo primo incarico alla Gilda.") },
		{ TEXT("Dormi"),
			TEXT("Quando sei stanco cerca un letto: alla locanda Bruno affitta le camere."),
			TEXT("Hai dormito la tua prima notte nella valle.") },
	};

	/** Dopo quanti secondi dall'ingresso parla la guida: dopo l'accoglienza dei riti per i nuovi, prima per chi torna. */
	constexpr float PrimaOraSecondiNuovo = 22.f;
	constexpr float PrimaOraSecondiTorna = 10.f;
	constexpr float PrimaOraSecondiAvviso = 10.f;

	APlayerController* PrimaOraControllore(const AActor* Chi)
	{
		if (const APawn* Corpo = Cast<APawn>(Chi))
		{
			return Cast<APlayerController>(Corpo->GetController());
		}
		return const_cast<APlayerController*>(Cast<APlayerController>(Chi));
	}

	void PrimaOraAvviso(APlayerController* Chi, const FString& Testo)
	{
		if (AValdorsoPlayerController* Giocatore = Cast<AValdorsoPlayerController>(Chi))
		{
			if (!Testo.IsEmpty())
			{
				Giocatore->ClientAvviso(FText::FromString(Testo), PrimaOraSecondiAvviso, 0.f);
			}
		}
	}

	/** I passi fatti da quel taccuino. */
	TArray<bool> PrimaOraFatti(const UValdorsoTaccuinoComponent& Taccuino)
	{
		TArray<bool> Fatti;
		const FName Guida(ValdorsoPrimaOra::IdGuida);
		for (const FPrimaOraPasso& Passo : GPrimaOraPassi)
		{
			Fatti.Add(Taccuino.HaSegno(Guida, FName(Passo.Segno)));
		}
		return Fatti;
	}

	/** Vero se quel taccuino ha la guida in corso (cominciata e non finita). */
	bool PrimaOraInCorso(const UValdorsoTaccuinoComponent* Taccuino)
	{
		const FName Guida(ValdorsoPrimaOra::IdGuida);
		return Taccuino && Taccuino->HaPersonaggio() && Taccuino->HaSegno(Guida, FName(ValdorsoPrimaOra::SegnoCominciata))
			&& !Taccuino->HaSegno(Guida, FName(ValdorsoPrimaOra::SegnoFinita));
	}
}

namespace ValdorsoPrimaOra
{
	int32 Quanti()
	{
		return static_cast<int32>(UE_ARRAY_COUNT(GPrimaOraPassi));
	}

	TArrayView<const FRegalo> Regalo()
	{
		static const FRegalo Cose[] = {
			{ TEXT("Mela"), 1 },
			{ TEXT("Sidro"), 1 },
		};
		return MakeArrayView(Cose);
	}

	FString Segno(int32 Passo)
	{
		return Passo >= 0 && Passo < Quanti() ? FString(GPrimaOraPassi[Passo].Segno) : FString();
	}

	FString Consiglio(int32 Passo)
	{
		return Passo >= 0 && Passo < Quanti() ? FString(GPrimaOraPassi[Passo].Consiglio) : FString();
	}

	FString Fatto(int32 Passo)
	{
		return Passo >= 0 && Passo < Quanti() ? FString(GPrimaOraPassi[Passo].Fatto) : FString();
	}

	int32 PassoDi(const FString& Tipo, const FString& Dettagli)
	{
		if (Tipo == TEXT("Dialogo"))
		{
			return 0;
		}
		if (Tipo == TEXT("ScopreLuogo"))
		{
			return 1;
		}
		if (Tipo == TEXT("Siede"))
		{
			return 2;
		}
		// alla Gilda conta prendere un incarico: staccare il foglio, o farselo assegnare da Lucia
		if (Tipo == TEXT("Gilda") && (Dettagli.StartsWith(TEXT("stacca il foglio")) || Dettagli.StartsWith(TEXT("Lucia assegna"))))
		{
			return 3;
		}
		if (Tipo == TEXT("Dorme"))
		{
			return 4;
		}
		return -1;
	}

	int32 Prossimo(const TArray<bool>& Fatti)
	{
		for (int32 I = 0; I < Quanti(); ++I)
		{
			if (!Fatti.IsValidIndex(I) || !Fatti[I])
			{
				return I;
			}
		}
		return -1;
	}

	FString Messaggio(int32 Appena, int32 Dopo)
	{
		const FString Prima = Fatto(Appena);
		if (Dopo < 0)
		{
			return (Prima.IsEmpty() ? FString() : Prima + TEXT(" "))
				+ TEXT("La tua prima giornata da colono è fatta: da qui la strada la scegli tu. Bruno ti manda una mela e un boccale di sidro: per una volta offre la casa.");
		}
		return (Prima.IsEmpty() ? FString() : Prima + TEXT(" ")) + Consiglio(Dopo);
	}

	void Entra(APlayerController* Chi, bool bNuovo)
	{
		UValdorsoTaccuinoComponent* Taccuino = UValdorsoTaccuinoComponent::Di(Chi);
		UWorld* Mondo = Chi ? Chi->GetWorld() : nullptr;
		if (!Chi || !Chi->HasAuthority() || !Taccuino || !Taccuino->HaPersonaggio() || !Mondo)
		{
			return;
		}
		const FName Guida(IdGuida);
		if (bNuovo && !Taccuino->HaSegno(Guida, FName(SegnoCominciata)))
		{
			Taccuino->MettiSegno(Guida, FName(SegnoCominciata));
		}
		if (!PrimaOraInCorso(Taccuino))
		{
			return;
		}
		// il consiglio di adesso, dopo qualche secondo (i passi fatti nel frattempo si guardano in quel momento)
		TWeakObjectPtr<APlayerController> Debole(Chi);
		FTimerHandle Maniglia;
		Mondo->GetTimerManager().SetTimer(Maniglia, FTimerDelegate::CreateLambda([Debole]()
		{
			APlayerController* Lui = Debole.Get();
			const UValdorsoTaccuinoComponent* Suo = UValdorsoTaccuinoComponent::Di(Lui);
			if (!Lui || !PrimaOraInCorso(Suo))
			{
				return;
			}
			const int32 Dopo = Prossimo(PrimaOraFatti(*Suo));
			if (Dopo >= 0)
			{
				PrimaOraAvviso(Lui, Messaggio(-1, Dopo));
			}
		}), bNuovo ? PrimaOraSecondiNuovo : PrimaOraSecondiTorna, false);
	}

	void DopoAnnota(const FString& Tipo, const AActor* Chi, const FString& Dettagli)
	{
		const int32 Passo = PassoDi(Tipo, Dettagli);
		if (Passo < 0)
		{
			return;
		}
		APlayerController* Controllore = PrimaOraControllore(Chi);
		UValdorsoTaccuinoComponent* Taccuino = UValdorsoTaccuinoComponent::Di(Controllore);
		if (!Controllore || !Controllore->HasAuthority() || !PrimaOraInCorso(Taccuino))
		{
			return;
		}
		const FName Guida(IdGuida);
		const FName SegnoPasso(GPrimaOraPassi[Passo].Segno);
		if (Taccuino->HaSegno(Guida, SegnoPasso))
		{
			return;
		}
		Taccuino->MettiSegno(Guida, SegnoPasso);
		const int32 Dopo = Prossimo(PrimaOraFatti(*Taccuino));
		if (Dopo < 0)
		{
			Taccuino->MettiSegno(Guida, FName(SegnoFinita));
			// (05/12, v0.2.8.1) il regalo di Bruno
			if (UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore))
			{
				for (const FRegalo& Cosa : Regalo())
				{
					Zaino->Dai(FName(Cosa.Id), Cosa.Quanti);
				}
			}
		}
		PrimaOraAvviso(Controllore, Messaggio(Passo, Dopo));
	}
}
