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
					? FText::Format(LOCTEXT("SigilloRotto", "(Rompi il sigillo di ceralacca: c'e' impresso il nome di {0}.)"), FText::FromString(Aperta.Da))
					: LOCTEXT("SigilloGia", "(Il sigillo e' gia' rotto: l'avevi aperta tu.)");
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
				.HeightOverride(700.f)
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
						+ SWidgetSwitcher::Slot()[PaginaPosta]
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
	Chiedi(PostaScrivi, FString(), A, Testo);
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
				.Text(FText::Format(Lettera.bAperta ? LOCTEXT("RigaAperta", "Da {0}, arrivata {1}. (aperta)") : LOCTEXT("RigaChiusa", "Da {0}, arrivata {1}. Il sigillo e' intero."),
					FText::FromString(Lettera.Da), FText::FromString(Lettera.Quando)))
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
		// la lettera e' partita: il foglio torna bianco (il nome resta, per scrivergli ancora)
		Scritto.Reset();
		if (CasellaTesto.IsValid())
		{
			CasellaTesto->SetText(FText::GetEmpty());
		}
	}
	SpeditaFino = 0.0;
	RifaiElenco();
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
