// Valdorso - La pergamena della posta (v0.2.10 voce 1, 17/12/2026). Scritto da Claude. Vedi SValdorsoPosta.h.

#include "SValdorsoPosta.h"
#include "SValdorsoBottega.h"
#include "SValdorsoZaino.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoTemaUI.h"
#include "ValdorsoZaino.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SMultiLineEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWidgetSwitcher.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ValdorsoPosta"

namespace
{
	/** Quanto aspetta la conferma di "Butta" (secondi). */
	constexpr double PostaSecondiConferma = 4.0;
	/** Le azioni di ServerPosta. */
	constexpr uint8 PostaScrivi = 0;
	constexpr uint8 PostaLeggi = 1;
	constexpr uint8 PostaButta = 2;
	constexpr uint8 PostaSigillo = 3;
	constexpr uint8 PostaFalso = 4;
}

void SValdorsoPosta::Construct(const FArguments& InArgs)
{
	Controllore = InArgs._Controllore;
	Zaino = InArgs._Zaino;
	Vista = InArgs._Vista;
	OnChiudi = InArgs._OnChiudi;
	Caratteri = MakeShared<FValdorsoCaratteri>();
	Carta = FSlateRoundedBoxBrush(ValdorsoTema::Pergamena(), 4.f, ValdorsoTema::OroScuro(), 2.f);
	Velo = FSlateColorBrush(ValdorsoTema::Fondo().CopyWithNewOpacity(0.45f));
	Riquadro = FSlateRoundedBoxBrush(ValdorsoTema::Hex(TEXT("D9C69C")), 3.f);
	Foglio = FSlateRoundedBoxBrush(ValdorsoTema::Hex(TEXT("F1E6C8")), 3.f, ValdorsoTema::Hex(TEXT("B89D6A")), 1.f);
	if (const APlayerController* Chi = Controllore.Get(); Chi && Chi->GetPawn())
	{
		Partenza = Chi->GetPawn()->GetActorLocation();
	}

	auto Scritta = [this](const TAttribute<FText>& Testo, float Dimensione, FName Stile, const FLinearColor& Colore)
	{
		return SNew(STextBlock)
			.Text(Testo)
			.Font(Caratteri->Testo(Dimensione, Stile))
			.ColorAndOpacity(Colore)
			.AutoWrapText(true);
	};

	// la prima pagina: le lettere arrivate e il foglio per scriverne una
	TSharedRef<SWidget> PaginaPosta = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 0.f, 0.f, 4.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("PerTe", "Le lettere per te"))
			.Font(Caratteri->Titolo(16.f, TEXT("Bold")))
			.ColorAndOpacity(ValdorsoTema::Rubrica())
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SBox)
			.MaxDesiredHeight(230.f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SAssignNew(Elenco, SVerticalBox)
				]
			]
		]
		// (28/12) il sigillo del colono
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 12.f, 0.f, 0.f))
		[
			SAssignNew(PannelloSigillo, SVerticalBox)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 16.f, 0.f, 4.f))
		[
			SNew(STextBlock)
			.Text(LOCTEXT("ScriviTitolo", "Scrivi una lettera"))
			.Font(Caratteri->Titolo(16.f, TEXT("Bold")))
			.ColorAndOpacity(ValdorsoTema::Rubrica())
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				Scritta(LOCTEXT("A", "A:"), 16.f, TEXT("SemiBold"), ValdorsoTema::Inchiostro())
			]
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				SAssignNew(CasellaA, SEditableTextBox)
				.HintText(LOCTEXT("AHint", "il nome come sulla sua tessera"))
				.Font(Caratteri->Testo(16.f, TEXT("Regular")))
				.BackgroundColor(FSlateColor(ValdorsoTema::Hex(TEXT("F1E6C8"))))
				.ForegroundColor(FSlateColor(ValdorsoTema::Inchiostro()))
				.OnTextChanged_Lambda([this](const FText& Nuovo)
				{
					if (Nuovo.ToString().Len() > 60 && CasellaA.IsValid())
					{
						CasellaA->SetText(FText::FromString(Nuovo.ToString().Left(60)));
					}
				})
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 6.f, 0.f, 0.f))
		[
			SNew(SBox)
			.HeightOverride(170.f)
			[
				SAssignNew(CasellaTesto, SMultiLineEditableTextBox)
				.HintText(LOCTEXT("TestoHint", "Cara Agnese, ..."))
				.Font(Caratteri->Testo(16.f, TEXT("Regular")))
				.BackgroundColor(FSlateColor(ValdorsoTema::Hex(TEXT("F1E6C8"))))
				.ForegroundColor(FSlateColor(ValdorsoTema::Inchiostro()))
				.AutoWrapText(true)
				.OnTextChanged_Lambda([this](const FText& Nuovo)
				{
					Scritto = Nuovo.ToString();
					if (Scritto.Len() > ValdorsoPosta::LunghezzaMassima && CasellaTesto.IsValid())
					{
						Scritto = Scritto.Left(ValdorsoPosta::LunghezzaMassima);
						CasellaTesto->SetText(FText::FromString(Scritto));
					}
				})
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 6.f, 0.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				Scritta(TAttribute<FText>::CreateLambda([this]()
				{
					return FText::Format(LOCTEXT("Conta", "{0} lettere su {1}"), FText::AsNumber(Scritto.Len()), FText::AsNumber(ValdorsoPosta::LunghezzaMassima));
				}), 14.f, TEXT("Italic"), ValdorsoTema::InchiostroTenue())
			]
			// (28/12 notte) con l'anello falso? (solo se se n'e' fatto fare uno)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(0.f, 0.f, 8.f, 0.f))
			[
				SNew(SBox)
				.Visibility_Lambda([this]() { return Vista.AnelloFalso.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
				[
					Pulsante(TAttribute<FText>::CreateLambda([this]()
					{
						return FText::Format(bUsaFalso ? LOCTEXT("ConFalsoSi", "Con l'anello di {0}: si'") : LOCTEXT("ConFalsoNo", "Con l'anello di {0}: no"),
							FText::FromString(Vista.AnelloFalso));
					}), [this]() { bUsaFalso = !bUsaFalso; })
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				Pulsante(TAttribute<FText>::CreateLambda([this]()
				{
					return FText::Format(LOCTEXT("Spedisci", "Sigilla e spedisci ({0})"), FText::FromString(Vista.Prezzo));
				}), [this]() { Spedisci(); },
				TAttribute<bool>::CreateLambda([this]()
				{
					return FSlateApplication::Get().GetCurrentTime() > SpeditaFino;
				}))
			]
		];

	// la seconda pagina: una lettera da leggere
	TSharedRef<SWidget> PaginaLettera = SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			Scritta(TAttribute<FText>::CreateLambda([this]()
			{
				return FText::Format(LOCTEXT("Intestazione", "Lettera di {0} per {1}, scritta {2}."), FText::FromString(Aperta.Da), FText::FromString(Aperta.A), FText::FromString(Aperta.Quando));
			}), 16.f, TEXT("SemiBold"), ValdorsoTema::Inchiostro())
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(FMargin(0.f, 2.f, 0.f, 6.f))
		[
			Scritta(TAttribute<FText>::CreateLambda([this]()
			{
				return Aperta.bSigilloRottoAdesso
					? FText::Format(LOCTEXT("SigilloRotto3", "(Rompi il sigillo: {0}.{1})"), FText::FromString(Aperta.Sigillo),
						Aperta.bSospetta ? LOCTEXT("Sospetta", " Guardandolo bene, il segno e' inciso male: forse non e' il suo anello.") : FText::GetEmpty())
					: FText::Format(LOCTEXT("SigilloGia3", "(Il sigillo, {0}, e' gia' rotto: l'avevi aperta tu.{1})"), FText::FromString(Aperta.Sigillo),
						Aperta.bSospetta ? LOCTEXT("Sospetta", " Guardandolo bene, il segno e' inciso male: forse non e' il suo anello.") : FText::GetEmpty());
			}), 15.f, TEXT("Italic"), ValdorsoTema::InchiostroTenue())
		]
		+ SVerticalBox::Slot()
		.FillHeight(1.f)
		[
			SNew(SBorder)
			.BorderImage(&Foglio)
			.Padding(FMargin(16.f, 12.f))
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					Scritta(TAttribute<FText>::CreateLambda([this]() { return FText::FromString(Aperta.Testo); }), 18.f, TEXT("Regular"), ValdorsoTema::Inchiostro())
				]
			]
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.HAlign(HAlign_Right)
		.Padding(FMargin(0.f, 8.f, 0.f, 0.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				Pulsante(LOCTEXT("Torna", "Torna alla posta"), [this]() { TornaAllElenco(); })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				Pulsante(LOCTEXT("Rispondi", "Rispondi"), [this]()
				{
					if (CasellaA.IsValid())
					{
						CasellaA->SetText(FText::FromString(Aperta.Da));
					}
					TornaAllElenco();
					if (CasellaTesto.IsValid())
					{
						FSlateApplication::Get().SetKeyboardFocus(CasellaTesto, EFocusCause::SetDirectly);
					}
				})
			]
		];

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(&Velo)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(&Carta)
			.Padding(FMargin(30.f, 22.f))
			[
				SNew(SBox)
				.WidthOverride(720.f)
				.HeightOverride(780.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Titolo", "La posta di Gemma"))
						.Font(Caratteri->Titolo(26.f, TEXT("Bold")))
						.ColorAndOpacity(ValdorsoTema::Inchiostro())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 2.f, 0.f, 12.f))
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Motto", "«La cera la rompe solo chi la lettera la riceve.»"))
						.Font(Caratteri->Testo(16.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::OroScuro())
					]
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					[
						SAssignNew(Pagine, SWidgetSwitcher)
						+ SWidgetSwitcher::Slot()[SNew(SScrollBox) + SScrollBox::Slot()[PaginaPosta]]
						+ SWidgetSwitcher::Slot()[PaginaLettera]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 10.f, 0.f, 0.f))
					[
						Scritta(LOCTEXT("Aiuto", "La lettera parte con il tuo sigillo e il corriere la porta in una decina di minuti; aspetta da Gemma anche chi adesso non e' nella valle. \"Butta\" va premuto due volte. Esc: chiudi."),
							15.f, TEXT("Italic"), ValdorsoTema::InchiostroTenue())
					]
				]
			]
		]
	];
	RifaiElenco();
	RifaiSigillo();
}

TSharedRef<SWidget> SValdorsoPosta::Pulsante(const TAttribute<FText>& Testo, TFunction<void()> Azione, TAttribute<bool> Abilitato)
{
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.IsEnabled(Abilitato)
		.OnClicked_Lambda([Azione]()
		{
			if (Azione)
			{
				Azione();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Testo)
			.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
		];
}

void SValdorsoPosta::Chiedi(uint8 Azione, const FString& Id, const FString& A, const FString& Testo)
{
	if (UValdorsoZainoComponent* Il = Zaino.Get())
	{
		Il->ServerPosta(Azione, Id, A, Testo);
	}
}

void SValdorsoPosta::Spedisci()
{
	const FString A = CasellaA.IsValid() ? CasellaA->GetText().ToString().TrimStartAndEnd() : FString();
	const FString Testo = ValdorsoPosta::Pulisci(Scritto);
	// anche vuota si manda: il server dice cosa manca (l'avviso in alto). Fino alla risposta non si rimanda.
	SpeditaFino = FSlateApplication::Get().GetCurrentTime() + 3.0;
	Chiedi(PostaScrivi, bUsaFalso && !Vista.AnelloFalso.IsEmpty() ? FString(TEXT("falso")) : FString(), A, Testo);
}

void SValdorsoPosta::TornaAllElenco()
{
	if (Pagine.IsValid())
	{
		Pagine->SetActiveWidgetIndex(0);
	}
}

TSharedRef<SWidget> SValdorsoPosta::RigaLettera(const FValdorsoLetteraVista& Lettera)
{
	const FString Id = Lettera.Id;
	return SNew(SBorder)
		.BorderImage(&Riquadro)
		.Padding(FMargin(12.f, 6.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::Format(Lettera.bAperta ? LOCTEXT("RigaAperta", "Da {0}, arrivata {1}. (aperta)") : LOCTEXT("RigaChiusa2", "Da {0}, arrivata {1}. Sigillo intero: {2}."),
					FText::FromString(Lettera.Da), FText::FromString(Lettera.Quando), FText::FromString(Lettera.Sigillo)))
				.Font(Caratteri->Testo(15.f, Lettera.bAperta ? TEXT("Regular") : TEXT("SemiBold")))
				.ColorAndOpacity(Lettera.bAperta ? ValdorsoTema::InchiostroTenue() : ValdorsoTema::Inchiostro())
				.AutoWrapText(true)
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(10.f, 0.f, 0.f, 0.f))
			[
				Pulsante(Lettera.bAperta ? LOCTEXT("Rileggi", "Rileggi") : LOCTEXT("Apri", "Apri"), [this, Id]() { Chiedi(PostaLeggi, Id); })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.OnClicked_Lambda([this, Id]()
				{
					const double Adesso = FSlateApplication::Get().GetCurrentTime();
					if (ButtaChiesto == Id && Adesso <= ButtaFino)
					{
						ButtaChiesto.Reset();
						Chiedi(PostaButta, Id);
					}
					else
					{
						ButtaChiesto = Id;
						ButtaFino = Adesso + PostaSecondiConferma;
					}
					return FReply::Handled();
				})
				[
					SNew(STextBlock)
					.Text_Lambda([this, Id]()
					{
						const bool bConferma = ButtaChiesto == Id && FSlateApplication::Get().GetCurrentTime() <= ButtaFino;
						return bConferma ? LOCTEXT("ButtaSicuro", "Sicuro?") : LOCTEXT("Butta", "Butta");
					})
					.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
					.ColorAndOpacity_Lambda([this, Id]()
					{
						const bool bConferma = ButtaChiesto == Id && FSlateApplication::Get().GetCurrentTime() <= ButtaFino;
						return FSlateColor(bConferma ? ValdorsoTema::Rubrica() : ValdorsoTema::Inchiostro());
					})
				]
			]
		];
}

void SValdorsoPosta::RifaiElenco()
{
	if (!Elenco.IsValid())
	{
		return;
	}
	Elenco->ClearChildren();
	for (const FValdorsoLetteraVista& Lettera : Vista.Lettere)
	{
		Elenco->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f))[RigaLettera(Lettera)];
	}
	FText Sotto;
	if (Vista.Lettere.Num() == 0)
	{
		Sotto = Vista.InViaggioPerTe > 0
			? FText::Format(LOCTEXT("NienteMaArriva", "Per adesso niente. Ma il corriere e' per strada: ne porta {0} per te."), FText::AsNumber(Vista.InViaggioPerTe))
			: LOCTEXT("Niente", "(Gemma guarda nella cassetta e scuote la testa.) Niente, per te.");
	}
	else if (Vista.InViaggioPerTe > 0)
	{
		Sotto = FText::Format(LOCTEXT("AltreArrivano", "Il corriere ne sta portando altre {0}."), FText::AsNumber(Vista.InViaggioPerTe));
	}
	if (Vista.InViaggioTue > 0)
	{
		const FText Tue = FText::Format(LOCTEXT("TuePerStrada", "Tue lettere ancora per strada: {0}."), FText::AsNumber(Vista.InViaggioTue));
		Sotto = Sotto.IsEmpty() ? Tue : FText::Format(LOCTEXT("DueRighe", "{0} {1}"), Sotto, Tue);
	}
	if (!Sotto.IsEmpty())
	{
		Elenco->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f))
		[
			SNew(STextBlock)
			.Text(Sotto)
			.Font(Caratteri->Testo(15.f, TEXT("Italic")))
			.ColorAndOpacity(ValdorsoTema::InchiostroTenue())
			.AutoWrapText(true)
		];
	}
}

void SValdorsoPosta::Aggiorna(const FValdorsoPostaVista& Nuova)
{
	Vista = Nuova;
	if (Nuova.bSpedita)
	{
		bUsaFalso = false;
		// la lettera e' partita: il foglio torna bianco (il nome resta, per scrivergli ancora)
		Scritto.Reset();
		if (CasellaTesto.IsValid())
		{
			CasellaTesto->SetText(FText::GetEmpty());
		}
	}
	SpeditaFino = 0.0;
	RifaiElenco();
	RifaiSigillo();
}

void SValdorsoPosta::RifaiSigillo()
{
	if (!PannelloSigillo.IsValid())
	{
		return;
	}
	PannelloSigillo->ClearChildren();
	auto Riga = [this](const FText& Testo, float Dimensione, FName Stile, const FLinearColor& Colore)
	{
		return SNew(STextBlock).Text(Testo).Font(Caratteri->Testo(Dimensione, Stile)).ColorAndOpacity(Colore).AutoWrapText(true);
	};
	const FText Mio = Vista.bHaSigillo
		? FText::Format(LOCTEXT("MioSigillo", "Il tuo sigillo: {0}."), FText::FromString(ValdorsoPosta::DescriviSigillo(Vista.MioColore, Vista.MioSimbolo, Vista.Nome)))
		: LOCTEXT("NessunSigillo", "Non hai un sigillo tuo: le tue lettere partono nella cera rossa di Gemma, con il tuo nome.");
	PannelloSigillo->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[Riga(Mio, 15.f, TEXT("Regular"), ValdorsoTema::Inchiostro())]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.f, 0.f, 0.f, 0.f))
		[
			Pulsante(bSceltaSigillo ? LOCTEXT("SigilloChiudi", "Lascia stare")
				: (Vista.bHaSigillo ? LOCTEXT("SigilloCambia", "Cambia sigillo") : LOCTEXT("SigilloFai", "Fatti un sigillo")), [this]()
			{
				bSceltaSigillo = !bSceltaSigillo;
				if (bSceltaSigillo && Vista.bHaSigillo)
				{
					SceltoColore = Vista.MioColore;
					SceltoSimbolo = Vista.MioSimbolo;
				}
				RifaiSigillo();
			})
		]
	];
	// (28/12 notte) l'anello falso
	if (!Vista.AnelloFalso.IsEmpty())
	{
		PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
		[
			Riga(FText::Format(LOCTEXT("HaiFalso", "Nascosto in tasca: un anello falso che copia il sigillo di {0}."), FText::FromString(Vista.AnelloFalso)),
				14.f, TEXT("Italic"), ValdorsoTema::InchiostroTenue())
		];
	}
	if (!bSceltaSigillo)
	{
		return;
	}
	// i colori della cera e i simboli: quello scelto ha le parentesi quadre
	auto Fila = [this](int32 Quanti, int32 Da, int32 A, bool bColori)
	{
		TSharedRef<SHorizontalBox> Bottoni = SNew(SHorizontalBox);
		for (int32 i = Da; i < FMath::Min(A, Quanti); ++i)
		{
			const uint8 Numero = static_cast<uint8>(i);
			const FString Nome = bColori ? ValdorsoPosta::NomeColore(Numero) : ValdorsoPosta::NomeSimbolo(Numero);
			const bool bScelto = bColori ? SceltoColore == Numero : SceltoSimbolo == Numero;
			Bottoni->AddSlot().AutoWidth().Padding(FMargin(0.f, 0.f, 4.f, 0.f))
			[
				Pulsante(FText::FromString(bScelto ? TEXT("[") + Nome + TEXT("]") : Nome), [this, Numero, bColori]()
				{
					if (bColori)
					{
						SceltoColore = Numero;
					}
					else
					{
						SceltoSimbolo = Numero;
					}
					RifaiSigillo();
				})
			];
		}
		return Bottoni;
	};
	PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 2.f))[Riga(LOCTEXT("Cera", "La cera:"), 14.f, TEXT("SemiBold"), ValdorsoTema::InchiostroTenue())];
	PannelloSigillo->AddSlot().AutoHeight()[Fila(ValdorsoPosta::NumeroColori, 0, ValdorsoPosta::NumeroColori, true)];
	PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 2.f))[Riga(LOCTEXT("Segno", "Il segno sull'anello:"), 14.f, TEXT("SemiBold"), ValdorsoTema::InchiostroTenue())];
	PannelloSigillo->AddSlot().AutoHeight()[Fila(ValdorsoPosta::NumeroSimboli, 0, 5, false)];
	PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 3.f, 0.f, 0.f))[Fila(ValdorsoPosta::NumeroSimboli, 5, 10, false)];
	PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 6.f, 0.f, 0.f))
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			Riga(FText::FromString(ValdorsoPosta::DescriviSigillo(SceltoColore, SceltoSimbolo, Vista.Nome)), 15.f, TEXT("Italic"), ValdorsoTema::OroScuro())
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.f, 0.f, 0.f, 0.f))
		[
			Pulsante(FText::Format(LOCTEXT("Incidi", "Incidi l'anello ({0})"), FText::FromString(Vista.PrezzoSigillo)), [this]()
			{
				bSceltaSigillo = false;
				Chiedi(PostaSigillo, FString(), FString::FromInt(SceltoColore), FString::FromInt(SceltoSimbolo));
				RifaiSigillo();
			})
		]
	];
	// (28/12 notte) oppure, di nascosto, un anello che copia il sigillo di un altro
	PannelloSigillo->AddSlot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 2.f))
	[
		Riga(LOCTEXT("FalsoTitolo", "Oppure, di nascosto, un anello che copia il sigillo di un altro:"), 14.f, TEXT("SemiBold"), ValdorsoTema::InchiostroTenue())
	];
	PannelloSigillo->AddSlot().AutoHeight()
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SAssignNew(CasellaFalso, SEditableTextBox)
			.HintText(LOCTEXT("FalsoHint", "il suo nome, come sulla tessera"))
			.Font(Caratteri->Testo(15.f, TEXT("Regular")))
			.BackgroundColor(FSlateColor(ValdorsoTema::Hex(TEXT("F1E6C8"))))
			.ForegroundColor(FSlateColor(ValdorsoTema::Inchiostro()))
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8.f, 0.f, 0.f, 0.f))
		[
			Pulsante(FText::Format(LOCTEXT("FalsoFai", "Fallo incidere ({0})"), FText::FromString(Vista.PrezzoFalso)), [this]()
			{
				const FString Chi = CasellaFalso.IsValid() ? CasellaFalso->GetText().ToString().TrimStartAndEnd().Left(60) : FString();
				if (!Chi.IsEmpty())
				{
					bSceltaSigillo = false;
					Chiedi(PostaFalso, FString(), Chi);
					RifaiSigillo();
				}
			})
		]
	];
}

void SValdorsoPosta::MostraLettera(const FValdorsoLetteraAperta& Lettera)
{
	Aperta = Lettera;
	if (Pagine.IsValid())
	{
		Pagine->SetActiveWidgetIndex(1);
	}
}

FReply SValdorsoPosta::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Tasto = InKeyEvent.GetKey();
	if (Tasto == EKeys::Escape || Tasto == EKeys::Gamepad_FaceButton_Right)
	{
		// dalla lettera si torna alla posta; dalla posta si chiude
		if (Pagine.IsValid() && Pagine->GetActiveWidgetIndex() == 1)
		{
			TornaAllElenco();
		}
		else
		{
			OnChiudi.ExecuteIfBound();
		}
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SValdorsoPosta::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	// la tastiera resta qui (un Esc nella casella del testo, o un clic fuori, la toglie): senza, Esc non chiuderebbe
	if (!HasKeyboardFocus() && !HasFocusedDescendants())
	{
		FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
	}
	// allontanandosi (o cadendo, o con il colono sparito) la posta si chiude
	const APlayerController* Chi = Controllore.Get();
	const APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
	if (!Corpo || FVector::Dist(Corpo->GetActorLocation(), Partenza) > ValdorsoPosta::RaggioPosta)
	{
		OnChiudi.ExecuteIfBound();
	}
}

namespace ValdorsoPostaSchermo
{
	bool Aperta(const APlayerController* Controllore)
	{
		const UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		return Zaino && Zaino->SchermataPosta.IsValid();
	}

	bool Apri(APlayerController* Controllore, const FValdorsoPostaVista& Vista)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		UWorld* Mondo = Controllore ? Controllore->GetWorld() : nullptr;
		UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr;
		if (!Zaino || !Viewport || !Controllore->IsLocalController() || !Controllore->GetPawn())
		{
			return false;
		}
		// gia' aperta: le righe nuove
		if (Zaino->SchermataPosta.IsValid())
		{
			Zaino->SchermataPosta->Aggiorna(Vista);
			return true;
		}
		const AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore);
		if (ValdorsoZainoSchermo::Aperto(Controllore) || ValdorsoBottegaSchermo::Aperta(Controllore) || (Nostro && Nostro->SchermataAperta()))
		{
			return false;
		}
		TWeakObjectPtr<APlayerController> Debole(Controllore);
		SAssignNew(Zaino->SchermataPosta, SValdorsoPosta)
			.Controllore(Controllore)
			.Zaino(Zaino)
			.Vista(Vista)
			.OnChiudi(FSimpleDelegate::CreateLambda([Debole]()
			{
				if (APlayerController* Chi = Debole.Get())
				{
					Chiudi(Chi);
				}
			}));
		Viewport->AddViewportWidgetContent(Zaino->SchermataPosta.ToSharedRef(), 57);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Zaino->SchermataPosta);
		Controllore->SetInputMode(Modo);
		Controllore->bShowMouseCursor = true;
		return true;
	}

	void MostraLettera(APlayerController* Controllore, const FValdorsoLetteraAperta& Lettera)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		if (Zaino && Zaino->SchermataPosta.IsValid())
		{
			Zaino->SchermataPosta->MostraLettera(Lettera);
		}
	}

	void Chiudi(APlayerController* Controllore)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		if (!Zaino || !Zaino->SchermataPosta.IsValid())
		{
			return;
		}
		const TSharedRef<SValdorsoPosta> Schermo = Zaino->SchermataPosta.ToSharedRef();
		Zaino->SchermataPosta.Reset();
		UWorld* Mondo = Controllore->GetWorld();
		if (UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Schermo);
		}
		Controllore->SetInputMode(FInputModeGameOnly());
		Controllore->bShowMouseCursor = false;
	}
}

#undef LOCTEXT_NAMESPACE
