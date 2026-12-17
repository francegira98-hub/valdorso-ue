// Valdorso - La pergamena del Libro delle Arti (v0.2.9 voce 8, 10/12/2026). Scritto da Claude. Vedi SValdorsoLibroArti.h.

#include "SValdorsoLibroArti.h"
#include "SValdorsoBottega.h"
#include "SValdorsoZaino.h"
#include "ValdorsoArti.h"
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
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ValdorsoLibroArti"

namespace
{
	/** Quanto aspetta la conferma di "Lascia" (secondi). */
	constexpr double LibroSecondiConferma = 4.0;

	EValdorsoGradoArte LibroGrado(uint8 Numero)
	{
		return static_cast<EValdorsoGradoArte>(FMath::Min<uint8>(Numero, static_cast<uint8>(EValdorsoGradoArte::Maestro)));
	}
}

void SValdorsoLibroArti::Construct(const FArguments& InArgs)
{
	Controllore = InArgs._Controllore;
	Zaino = InArgs._Zaino;
	Vista = InArgs._Vista;
	OnChiudi = InArgs._OnChiudi;
	Caratteri = MakeShared<FValdorsoCaratteri>();
	Carta = FSlateRoundedBoxBrush(ValdorsoTema::Pergamena(), 4.f, ValdorsoTema::OroScuro(), 2.f);
	Velo = FSlateColorBrush(ValdorsoTema::Fondo().CopyWithNewOpacity(0.45f));
	Riquadro = FSlateRoundedBoxBrush(ValdorsoTema::Hex(TEXT("D9C69C")), 3.f);
	RiquadroChiuso = FSlateRoundedBoxBrush(ValdorsoTema::Hex(TEXT("CFC2A6")), 3.f);
	if (const APlayerController* Chi = Controllore.Get(); Chi && Chi->GetPawn())
	{
		Partenza = Chi->GetPawn()->GetActorLocation();
	}

	TSharedRef<SScrollBox> Lista = SNew(SScrollBox);
	for (int32 i = 0; i < ValdorsoArti::NumeroArti; ++i)
	{
		Lista->AddSlot().Padding(FMargin(0.f, 3.f))[Riga(i)];
	}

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
				.WidthOverride(760.f)
				.MaxDesiredHeight(680.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Titolo", "Il Libro delle Arti"))
						.Font(Caratteri->Titolo(26.f, TEXT("Bold")))
						.ColorAndOpacity(ValdorsoTema::Inchiostro())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 2.f, 0.f, 12.f))
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Legge", "«Quello che porta il tuo marchio, porta il tuo nome.»"))
						.Font(Caratteri->Testo(16.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::OroScuro())
					]
					+ SVerticalBox::Slot()
					.FillHeight(1.f)
					[
						Lista
					]
					// (17/12, v0.2.9 voce 10) la bottega: proposte, maestro, allievi
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SAssignNew(Bottega, SVerticalBox)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 10.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(this, &SValdorsoLibroArti::TestoMarchio)
						.Font(Caratteri->Testo(16.f, TEXT("SemiBold")))
						.ColorAndOpacity(ValdorsoTema::Inchiostro())
						.AutoWrapText(true)
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 6.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Aiuto", "Si sale un grado alla volta. \"Lascia\" va premuto due volte: si torna Novizio. Esc o E: chiudi."))
						.Font(Caratteri->Testo(15.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::InchiostroTenue())
						.AutoWrapText(true)
					]
				]
			]
		]
	];
	RifaiBottega();
}

TSharedRef<SWidget> SValdorsoLibroArti::Pulsante(const FText& Testo, uint8 Azione, const FString& Chi, bool bAbilitato)
{
	TWeakObjectPtr<UValdorsoZainoComponent> Debole = Zaino;
	return SNew(SButton)
		.HAlign(HAlign_Center)
		.IsEnabled(bAbilitato)
		.OnClicked_Lambda([Debole, Azione, Chi]()
		{
			if (UValdorsoZainoComponent* Il = Debole.Get())
			{
				Il->ServerBottega(Azione, Chi);
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(Testo)
			.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
		];
}

void SValdorsoLibroArti::RifaiBottega()
{
	if (!Bottega.IsValid())
	{
		return;
	}
	Bottega->ClearChildren();
	auto NomeArte = [](uint8 Arte) { return FText::FromString(ValdorsoArti::Nome(static_cast<EValdorsoArte>(FMath::Min<uint8>(Arte, static_cast<uint8>(ValdorsoArti::NumeroArti - 1))))); };
	auto Scritta = [this](const FText& Testo, bool bTenue)
	{
		return SNew(STextBlock)
			.Text(Testo)
			.Font(Caratteri->Testo(15.f, bTenue ? TEXT("Italic") : TEXT("SemiBold")))
			.ColorAndOpacity(bTenue ? ValdorsoTema::InchiostroTenue() : ValdorsoTema::Inchiostro())
			.AutoWrapText(true);
	};
	auto Riquadrata = [this](const TSharedRef<SWidget>& Dentro)
	{
		return SNew(SBorder).BorderImage(&Riquadro).Padding(FMargin(12.f, 7.f))[Dentro];
	};
	// una proposta da accettare
	if (!Vista.Proposta.IsEmpty())
	{
		Bottega->AddSlot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 0.f))
		[
			Riquadrata(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					Scritta(FText::Format(LOCTEXT("PropostaBottega", "{0}, maestro dei {1}, ti vuole a bottega."), FText::FromString(Vista.Proposta), NomeArte(Vista.ArteProposta)), false)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f, 0.f, 0.f))
				[
					Pulsante(LOCTEXT("Accetta", "Accetta"), 1, FString())
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6.f, 0.f, 0.f, 0.f))
				[
					Pulsante(LOCTEXT("Rifiuta", "Rifiuta"), 2, FString())
				])
		];
	}
	// da allievo
	if (!Vista.Maestro.IsEmpty())
	{
		Bottega->AddSlot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 0.f))
		[
			Riquadrata(SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					Scritta(FText::Format(LOCTEXT("ABottega", "Sei a bottega da {0}, nell'Arte dei {1}: ci cresci piu' in fretta, il doppio lavorando vicino a lui. Da lavorante avrai imparato."),
						FText::FromString(Vista.Maestro), NomeArte(Vista.ArteBottega)), false)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f, 0.f, 0.f))
				[
					Pulsante(LOCTEXT("LasciaBottega", "Lascia la bottega"), 3, FString())
				])
		];
	}
	// da maestro
	if (Vista.ArteMaestro < ValdorsoArti::NumeroArti)
	{
		TSharedRef<SVerticalBox> Sua = SNew(SVerticalBox);
		Sua->AddSlot().AutoHeight()
		[
			Scritta(FText::Format(LOCTEXT("TuaBottega", "La tua bottega di maestro dei {0}: {1} allievi su {2}, fama di maestro {3}."),
				NomeArte(Vista.ArteMaestro), FText::AsNumber(Vista.Allievi.Num()), FText::AsNumber(ValdorsoArti::AllieviMassimi), FText::AsNumber(Vista.Fama)), false)
		];
		for (const FString& Allievo : Vista.Allievi)
		{
			Sua->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					Scritta(FText::Format(LOCTEXT("Allievo", "· {0}"), FText::FromString(Allievo)), false)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					Pulsante(LOCTEXT("Congeda", "Congeda"), 4, Allievo)
				]
			];
		}
		if (Vista.Vicino.IsEmpty())
		{
			Sua->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
			[
				Scritta(LOCTEXT("NessunVicino", "Per prendere un allievo, fallo venire qui al Libro con te."), true)
			];
		}
		else
		{
			const bool bPuo = Vista.PercheNoVicino.IsEmpty();
			Sua->AddSlot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 0.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[
					Scritta(bPuo ? FText::Format(LOCTEXT("VicinoPuo", "Qui c'e' {0}."), FText::FromString(Vista.Vicino))
						: FText::Format(LOCTEXT("VicinoNo", "Qui c'e' {0}: {1}"), FText::FromString(Vista.Vicino), FText::FromString(Vista.PercheNoVicino)), !bPuo)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f, 0.f, 0.f))
				[
					Pulsante(LOCTEXT("PrendiBottega", "Prendi a bottega"), 0, Vista.Vicino, bPuo)
				]
			];
		}
		Bottega->AddSlot().AutoHeight().Padding(FMargin(0.f, 8.f, 0.f, 0.f))[Riquadrata(Sua)];
	}
}

void SValdorsoLibroArti::Aggiorna(const FValdorsoLibroVista& Nuova)
{
	Vista = Nuova;
	LasciaChiesto = INDEX_NONE;
	RifaiBottega();
}

const FValdorsoRigaArte* SValdorsoLibroArti::RigaDi(int32 Indice) const
{
	return Vista.Righe.IsValidIndex(Indice) ? &Vista.Righe[Indice] : nullptr;
}

FText SValdorsoLibroArti::TestoMarchio() const
{
	// il marchio piu' alto del colono, come lo scrive il Libro
	int32 Migliore = INDEX_NONE;
	for (int32 i = 0; i < Vista.Righe.Num(); ++i)
	{
		if (Vista.Righe[i].Grado >= static_cast<uint8>(EValdorsoGradoArte::Lavorante) && (Migliore == INDEX_NONE || Vista.Righe[i].Grado > Vista.Righe[Migliore].Grado))
		{
			Migliore = i;
		}
	}
	if (Migliore == INDEX_NONE)
	{
		return LOCTEXT("SenzaMarchio", "Non hai ancora un marchio: arriva quando diventi Lavorante in un'Arte.");
	}
	const FValdorsoRigaArte& R = Vista.Righe[Migliore];
	return FText::Format(LOCTEXT("ConMarchio", "Il tuo marchio: «{0}»."),
		FText::FromString(ValdorsoArti::Marchio(Vista.Nome, static_cast<EValdorsoArte>(R.Arte), LibroGrado(R.Grado))));
}

TSharedRef<SWidget> SValdorsoLibroArti::Riga(int32 Indice)
{
	TWeakObjectPtr<UValdorsoZainoComponent> Debole = Zaino;
	const uint8 Arte = static_cast<uint8>(Indice);
	const FText NomeArte = FText::Format(LOCTEXT("NomeArte", "L'Arte dei {0}"), FText::FromString(ValdorsoArti::Nome(static_cast<EValdorsoArte>(Indice))));

	return SNew(SBorder)
		.BorderImage_Lambda([this, Indice]() -> const FSlateBrush* { const FValdorsoRigaArte* R = RigaDi(Indice); return R && R->bAperta ? &Riquadro : &RiquadroChiuso; })
		.Padding(FMargin(12.f, 7.f))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(STextBlock)
						.Text(NomeArte)
						.Font(Caratteri->Titolo(15.f, TEXT("Bold")))
						.ColorAndOpacity_Lambda([this, Indice]()
						{
							const FValdorsoRigaArte* R = RigaDi(Indice);
							return FSlateColor(R && R->bAperta ? ValdorsoTema::Inchiostro() : ValdorsoTema::InchiostroTenue());
						})
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(FMargin(10.f, 0.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this, Indice]()
						{
							const FValdorsoRigaArte* R = RigaDi(Indice);
							if (!R)
							{
								return FText::GetEmpty();
							}
							return FText::Format(LOCTEXT("GradoPunti", "{0} · {1} punti"),
								FText::FromString(ValdorsoArti::NomeGrado(LibroGrado(R->Grado))), FText::AsNumber(R->Punti));
						})
						.Font(Caratteri->Titolo(14.f, TEXT("Regular")))
						.ColorAndOpacity(ValdorsoTema::OroScuro())
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text_Lambda([this, Indice]()
					{
						const FValdorsoRigaArte* R = RigaDi(Indice);
						if (!R)
						{
							return FText::GetEmpty();
						}
						if (!R->Perche.IsEmpty())
						{
							return FText::FromString(R->Perche);
						}
						const EValdorsoGradoArte Dopo = LibroGrado(static_cast<uint8>(R->Grado + 1));
						return FText::Format(LOCTEXT("PuoiSalire", "Puoi diventare {0}."), FText::FromString(ValdorsoArti::NomeGrado(Dopo)));
					})
					.Font(Caratteri->Testo(15.f, TEXT("Italic")))
					.AutoWrapText(true)
					.ColorAndOpacity_Lambda([this, Indice]()
					{
						const FValdorsoRigaArte* R = RigaDi(Indice);
						// in rosso quello che manca nelle Arti aperte; le chiuse in grigio; chi puo' salire in nero
						if (!R || !R->bAperta || R->Grado >= static_cast<uint8>(EValdorsoGradoArte::Maestro))
						{
							return FSlateColor(ValdorsoTema::InchiostroTenue());
						}
						return FSlateColor(R->Perche.IsEmpty() ? ValdorsoTema::Inchiostro() : ValdorsoTema::Rubrica());
					})
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(10.f, 0.f, 0.f, 0.f))
			[
				SNew(SBox)
				.MinDesiredWidth(150.f)
				.Visibility_Lambda([this, Indice]()
				{
					const FValdorsoRigaArte* R = RigaDi(Indice);
					return R && R->bAperta && R->Grado < static_cast<uint8>(EValdorsoGradoArte::Maestro) ? EVisibility::Visible : EVisibility::Collapsed;
				})
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.IsEnabled_Lambda([this, Indice]() { const FValdorsoRigaArte* R = RigaDi(Indice); return R && R->Perche.IsEmpty(); })
					.OnClicked_Lambda([this, Debole, Arte]()
					{
						LasciaChiesto = INDEX_NONE;
						if (UValdorsoZainoComponent* Il = Debole.Get())
						{
							Il->ServerArte(Arte, false);
						}
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text_Lambda([this, Indice]()
						{
							const FValdorsoRigaArte* R = RigaDi(Indice);
							return FText::Format(LOCTEXT("Sali", "Sali a {0}"), FText::FromString(ValdorsoArti::NomeGrado(LibroGrado(static_cast<uint8>(R ? R->Grado + 1 : 1)))));
						})
						.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
					]
				]
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(6.f, 0.f, 0.f, 0.f))
			[
				SNew(SBox)
				.MinDesiredWidth(110.f)
				.Visibility_Lambda([this, Indice]()
				{
					const FValdorsoRigaArte* R = RigaDi(Indice);
					return R && R->Grado > static_cast<uint8>(EValdorsoGradoArte::Novizio) ? EVisibility::Visible : EVisibility::Collapsed;
				})
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.OnClicked_Lambda([this, Debole, Arte, Indice]()
					{
						const double Adesso = FSlateApplication::Get().GetCurrentTime();
						if (LasciaChiesto != Indice || Adesso > LasciaFino)
						{
							// la prima volta chiede conferma
							LasciaChiesto = Indice;
							LasciaFino = Adesso + LibroSecondiConferma;
							return FReply::Handled();
						}
						LasciaChiesto = INDEX_NONE;
						if (UValdorsoZainoComponent* Il = Debole.Get())
						{
							Il->ServerArte(Arte, true);
						}
						return FReply::Handled();
					})
					[
						SNew(STextBlock)
						.Text_Lambda([this, Indice]()
						{
							const bool bConferma = LasciaChiesto == Indice && FSlateApplication::Get().GetCurrentTime() <= LasciaFino;
							return bConferma ? LOCTEXT("LasciaSicuro", "Sicuro?") : LOCTEXT("Lascia", "Lascia");
						})
						.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
						.ColorAndOpacity_Lambda([this, Indice]()
						{
							const bool bConferma = LasciaChiesto == Indice && FSlateApplication::Get().GetCurrentTime() <= LasciaFino;
							return FSlateColor(bConferma ? ValdorsoTema::Rubrica() : ValdorsoTema::Inchiostro());
						})
					]
				]
			]
		];
}

FReply SValdorsoLibroArti::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	// un tasto tenuto premuto (la E con cui si e' aperto) non lo richiude
	if (InKeyEvent.IsRepeat())
	{
		return FReply::Handled();
	}
	const FKey Tasto = InKeyEvent.GetKey();
	if (Tasto == EKeys::Escape || Tasto == EKeys::E || Tasto == EKeys::Gamepad_FaceButton_Right)
	{
		OnChiudi.ExecuteIfBound();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SValdorsoLibroArti::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	// allontanandosi (o cadendo, o con il colono sparito) il Libro si chiude
	const APlayerController* Chi = Controllore.Get();
	const APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
	if (!Corpo || FVector::Dist(Corpo->GetActorLocation(), Partenza) > ValdorsoLoggia::Raggio)
	{
		OnChiudi.ExecuteIfBound();
	}
}

namespace ValdorsoLibroSchermo
{
	bool Aperto(const APlayerController* Controllore)
	{
		const UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		return Zaino && Zaino->SchermataLibro.IsValid();
	}

	bool Apri(APlayerController* Controllore, const FValdorsoLibroVista& Vista)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		UWorld* Mondo = Controllore ? Controllore->GetWorld() : nullptr;
		UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr;
		if (!Zaino || !Viewport || !Controllore->IsLocalController() || !Controllore->GetPawn())
		{
			return false;
		}
		// gia' aperto: le righe nuove (dopo "Sali" o "Lascia")
		if (Zaino->SchermataLibro.IsValid())
		{
			Zaino->SchermataLibro->Aggiorna(Vista);
			return true;
		}
		const AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore);
		if (ValdorsoZainoSchermo::Aperto(Controllore) || ValdorsoBottegaSchermo::Aperta(Controllore) || (Nostro && Nostro->SchermataAperta()))
		{
			return false;
		}
		TWeakObjectPtr<APlayerController> Debole(Controllore);
		SAssignNew(Zaino->SchermataLibro, SValdorsoLibroArti)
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
		Viewport->AddViewportWidgetContent(Zaino->SchermataLibro.ToSharedRef(), 57);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Zaino->SchermataLibro);
		Controllore->SetInputMode(Modo);
		Controllore->bShowMouseCursor = true;
		return true;
	}

	void Chiudi(APlayerController* Controllore)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		if (!Zaino || !Zaino->SchermataLibro.IsValid())
		{
			return;
		}
		const TSharedRef<SValdorsoLibroArti> Schermo = Zaino->SchermataLibro.ToSharedRef();
		Zaino->SchermataLibro.Reset();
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
