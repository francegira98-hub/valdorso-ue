// Valdorso - La pergamena della casa (v0.2.11 voce 1, 29/12/2026). Scritto da Claude. Vedi SValdorsoCasa.h.

#include "SValdorsoCasa.h"
#include "SValdorsoBottega.h"
#include "SValdorsoPosta.h"
#include "SValdorsoZaino.h"
#include "ValdorsoPlayerController.h"
#include "ValdorsoTemaUI.h"
#include "ValdorsoZaino.h"
#include "ValdorsoArredi.h"
#include "ValdorsoMonete.h"
#include "Brushes/SlateColorBrush.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ValdorsoCasa"

namespace
{
	/** Le azioni di ServerCasa. */
	constexpr uint8 CasaCompra = 0;
	constexpr uint8 CasaAffitta = 1;
	constexpr uint8 CasaPaga = 2;
	constexpr uint8 CasaOspite = 3;
	constexpr uint8 CasaTogli = 4;
	constexpr uint8 CasaLascia = 5;
	constexpr uint8 CasaMobile = 6;
	constexpr uint8 CasaRipara = 7;
	/** Quanto aspetta la conferma di "Lascia la casa" (secondi), e da quanto lontano dalla porta si chiude la targa. */
	constexpr double CasaSecondiConferma = 4.0;
	constexpr float CasaRaggioTarga = 600.f;
}

void SValdorsoCasa::Construct(const FArguments& InArgs)
{
	Controllore = InArgs._Controllore;
	Zaino = InArgs._Zaino;
	Vista = InArgs._Vista;
	OnChiudi = InArgs._OnChiudi;
	Caratteri = MakeShared<FValdorsoCaratteri>();
	Carta = FSlateRoundedBoxBrush(ValdorsoTema::Pergamena(), 4.f, ValdorsoTema::OroScuro(), 2.f);
	Velo = FSlateColorBrush(ValdorsoTema::Fondo().CopyWithNewOpacity(0.45f));
	Riquadro = FSlateRoundedBoxBrush(ValdorsoTema::Hex(TEXT("D9C69C")), 3.f);
	if (const APlayerController* Chi = Controllore.Get(); Chi && Chi->GetPawn())
	{
		Partenza = Chi->GetPawn()->GetActorLocation();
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
				.WidthOverride(780.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							return Vista.bMia ? LOCTEXT("TitoloMia", "Casa tua") : LOCTEXT("TitoloTarga", "Si vende, si affitta");
						})
						.Font(Caratteri->Titolo(26.f, TEXT("Bold")))
						.ColorAndOpacity(ValdorsoTema::Inchiostro())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 2.f, 0.f, 12.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							FString Nome = Vista.NomeBello;
							if (!Nome.IsEmpty())
							{
								Nome[0] = FChar::ToUpper(Nome[0]);
							}
							return FText::FromString(Nome);
						})
						.Font(Caratteri->Testo(17.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::OroScuro())
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SBox)
						.MaxDesiredHeight(640.f)
						[
							SNew(SScrollBox)
							+ SScrollBox::Slot()
							[
								SAssignNew(Contenuto, SVerticalBox)
							]
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(FMargin(0.f, 14.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Aiuto", "Una casa sola per colono. Comprata e' tua per sempre, se paghi la tassa; affittata finche' paghi l'affitto. La tua la ritrovi scrivendo /casa. Esc: chiudi."))
						.Font(Caratteri->Testo(15.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::InchiostroTenue())
						.AutoWrapText(true)
					]
				]
			]
		]
	];
	Rifai();
}

TSharedRef<SWidget> SValdorsoCasa::Pulsante(const TAttribute<FText>& Testo, TFunction<void()> Azione, TAttribute<bool> Abilitato)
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

TSharedRef<SWidget> SValdorsoCasa::Riga(const FText& Testo, float Dimensione, FName Stile)
{
	return SNew(STextBlock)
		.Text(Testo)
		.Font(Caratteri->Testo(Dimensione, Stile))
		.ColorAndOpacity(ValdorsoTema::Inchiostro())
		.AutoWrapText(true);
}

void SValdorsoCasa::Chiedi(uint8 Azione, const FString& Nome, int32 Numero)
{
	if (UValdorsoZainoComponent* Il = Zaino.Get())
	{
		Il->ServerCasa(Azione, Vista.Casa, Nome, Numero);
	}
}

void SValdorsoCasa::Rifai()
{
	if (!Contenuto.IsValid())
	{
		return;
	}
	Contenuto->ClearChildren();
	auto Aggiungi = [this](const TSharedRef<SWidget>& Cosa, float Sopra = 6.f)
	{
		Contenuto->AddSlot().AutoHeight().Padding(FMargin(0.f, Sopra, 0.f, 0.f))[Cosa];
	};

	if (Vista.bLibera)
	{
		// la targa del Balivo
		Aggiungi(Riga(FText::Format(LOCTEXT("PrezzoCompra", "Comprarla: {0}. E' tua per sempre; ogni settimana la Corona vuole la tassa, {1} (la prima e' compresa nel prezzo)."),
			FText::FromString(Vista.Prezzo), FText::FromString(Vista.Tassa))), 0.f);
		Aggiungi(Riga(FText::Format(LOCTEXT("PrezzoAffitto", "Affittarla: {0} a settimana, pagati in anticipo, da una a {1} settimane."),
			FText::FromString(Vista.Affitto), FText::AsNumber(ValdorsoCase::SettimaneAvanti))));
		Aggiungi(Riga(LOCTEXT("TargaFirma", "Per il Balivo, Corrado Valli: chi la prende passi qui e lasci il dovuto nella cassetta della porta."), 15.f, TEXT("Italic")));
		Aggiungi(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.AutoWidth()
			[
				Pulsante(FText::Format(LOCTEXT("Compra", "Compra ({0})"), FText::FromString(Vista.Prezzo)), [this]() { Chiedi(CasaCompra); })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(12.f, 0.f, 0.f, 0.f))
			[
				Pulsante(TAttribute<FText>::CreateLambda([this]()
				{
					return FText::Format(LOCTEXT("Quante", "Settimane: {0}"), FText::AsNumber(Settimane));
				}), [this]() { Settimane = Settimane % ValdorsoCase::SettimaneAvanti + 1; })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				Pulsante(LOCTEXT("Affitta", "Affitta"), [this]() { Chiedi(CasaAffitta, FString(), Settimane); })
			], 14.f);
		return;
	}
	if (!Vista.bMia)
	{
		Aggiungi(Riga(LOCTEXT("Nessuna", "Non hai una casa.")), 0.f);
		return;
	}

	// la casa sua
	Aggiungi(Riga(Vista.bComprata
		? FText::Format(LOCTEXT("Comprata", "L'hai comprata. La tassa della Corona: {0} a settimana."), FText::FromString(Vista.Tassa))
		: FText::Format(LOCTEXT("Affittata", "E' in affitto: {0} a settimana."), FText::FromString(Vista.Affitto))), 0.f);
	Aggiungi(Riga(FText::Format(LOCTEXT("Stato", "Adesso e' {0}."), FText::FromString(Vista.Pagata)), 17.f, Vista.Arretrate > 0 ? TEXT("Bold") : TEXT("Regular")));
	if (Vista.Arretrate > 0)
	{
		Aggiungi(Riga(Vista.bComprata
			? FText::Format(LOCTEXT("Pignora", "Dopo {0} settimane senza tassa il Balivo la pignora (e rende meta' del prezzo)."), FText::AsNumber(ValdorsoCase::SettimaneArretrate))
			: LOCTEXT("Riprende", "Se non la paghi entro un giorno, il Balivo si riprende la chiave."), 15.f, TEXT("Italic")));
	}
	Settimane = FMath::Clamp(Settimane, 1, FMath::Max(1, Vista.PuoPagare));
	Aggiungi(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.AutoWidth()
		[
			Pulsante(TAttribute<FText>::CreateLambda([this]()
			{
				return FText::Format(LOCTEXT("QuantePaga", "Settimane: {0}"), FText::AsNumber(Settimane));
			}), [this]() { Settimane = Settimane % FMath::Max(1, Vista.PuoPagare) + 1; }, Vista.PuoPagare > 1)
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
		[
			Pulsante(TAttribute<FText>::CreateLambda([this]()
			{
				return FText::Format(LOCTEXT("Paga", "Paga ({0} a settimana)"), FText::FromString(Vista.Settimana));
			}), [this]() { Chiedi(CasaPaga, FString(), Settimane); }, Vista.PuoPagare > 0)
		], 10.f);
	if (Vista.PuoPagare <= 0)
	{
		Aggiungi(Riga(FText::Format(LOCTEXT("Avanti", "Hai gia' pagato {0} settimane avanti: di piu' non si puo'."), FText::AsNumber(ValdorsoCase::SettimaneAvanti)), 15.f, TEXT("Italic")));
	}

	// gli ospiti
	Aggiungi(SNew(STextBlock)
		.Text(FText::Format(LOCTEXT("Ospiti", "Gli ospiti, che aprono la porta ({0} al massimo)"), FText::AsNumber(ValdorsoCase::OspitiMassimi)))
		.Font(Caratteri->Titolo(16.f, TEXT("Bold")))
		.ColorAndOpacity(ValdorsoTema::Rubrica()), 16.f);
	if (Vista.Ospiti.Num() == 0)
	{
		Aggiungi(Riga(LOCTEXT("NessunOspite", "Nessuno: la porta la apri solo tu."), 15.f, TEXT("Italic")), 2.f);
	}
	for (const FString& Ospite : Vista.Ospiti)
	{
		Aggiungi(SNew(SBorder)
			.BorderImage(&Riquadro)
			.Padding(FMargin(12.f, 4.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				[
					Riga(FText::FromString(Ospite), 16.f)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					Pulsante(LOCTEXT("Togli", "Togli"), [this, Ospite]() { Chiedi(CasaTogli, Ospite); })
				]
			], 3.f);
	}
	Aggiungi(SNew(SHorizontalBox)
		+ SHorizontalBox::Slot()
		.FillWidth(1.f)
		[
			SAssignNew(CasellaOspite, SEditableTextBox)
			.HintText(LOCTEXT("NomeOspite", "Il nome sulla sua tessera"))
			.Font(Caratteri->Testo(15.f, TEXT("Regular")))
		]
		+ SHorizontalBox::Slot()
		.AutoWidth()
		.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
		[
			Pulsante(LOCTEXT("AggiungiOspite", "Aggiungi"), [this]()
			{
				const FString Nome = CasellaOspite.IsValid() ? CasellaOspite->GetText().ToString().TrimStartAndEnd() : FString();
				if (!Nome.IsEmpty())
				{
					Chiedi(CasaOspite, Nome);
				}
			}, Vista.Ospiti.Num() < ValdorsoCase::OspitiMassimi)
		], 6.f);

	// (30/12, voce 5) il fuoco: la casa che brucia, i danni, il camino
	if (Vista.Fuoco > 0)
	{
		Aggiungi(Riga(FText::Format(LOCTEXT("Brucia", "LA CASA BRUCIA ({0} su 100)! Chiunque abbia un secchio d'acqua lo getti dalla porta."), FText::AsNumber(Vista.Fuoco)), 17.f, TEXT("Bold")), 12.f);
	}
	if (Vista.Danni > 0)
	{
		Aggiungi(SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				Riga(FText::Format(Vista.Danni >= ValdorsoCase::DanniBruciata
					? LOCTEXT("DanniTanti", "Il fuoco l'ha annerita ({0} su 100): niente camino ne' luce finche' non la ripari.")
					: LOCTEXT("DanniPochi", "Il fuoco ha lasciato dei danni ({0} su 100)."), FText::AsNumber(Vista.Danni)), 15.f, TEXT("Italic"))
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(FMargin(8.f, 0.f, 0.f, 0.f))
			[
				Pulsante(FText::Format(LOCTEXT("Ripara", "Ripara ({0})"), FText::FromString(Vista.Riparazione)), [this]() { Chiedi(CasaRipara); }, Vista.Fuoco <= 0)
			], 10.f);
	}
	else if (Vista.bCaminoAcceso)
	{
		Aggiungi(Riga(LOCTEXT("CaminoAccesoRiga", "Il camino e' acceso. Spegnilo quando esci: un fuoco lasciato solo puo' bruciare la casa."), 15.f, TEXT("Italic")), 10.f);
	}

	// (30/12, voce 3) i mobili, dal falegname
	Aggiungi(SNew(STextBlock)
		.Text(LOCTEXT("Mobili", "I mobili (li porta il falegname; quelli vecchi li riprende a meta' prezzo)"))
		.Font(Caratteri->Titolo(16.f, TEXT("Bold")))
		.ColorAndOpacity(ValdorsoTema::Rubrica()), 16.f);
	for (int32 R = 0; R < ValdorsoArredi::NumeroRuoli; ++R)
	{
		const int32 Adesso = Vista.Arredi.IsValidIndex(R) ? Vista.Arredi[R] : 0;
		const FString NomeRuolo = ValdorsoArredi::Ruolo(R);
		TSharedRef<SHorizontalBox> Fila = SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			.VAlign(VAlign_Center)
			[
				Riga(FText::Format(LOCTEXT("MobileRiga", "{0}: {1}"), FText::FromString(NomeRuolo), FText::FromString(ValdorsoArredi::NomeVersione(Adesso))), 15.f,
					Adesso > 0 ? TEXT("SemiBold") : TEXT("Italic"))
			];
		for (int32 V = 1; V <= ValdorsoArredi::NumeroVersioni; ++V)
		{
			Fila->AddSlot().AutoWidth().Padding(FMargin(4.f, 0.f, 0.f, 0.f))
			[
				Pulsante(FText::Format(LOCTEXT("MobileVersione", "{0} {1}"), FText::FromString(ValdorsoArredi::NomeVersione(V)),
					FText::FromString(ValdorsoMonete::Testo(ValdorsoArredi::Prezzo(R, V), 0))), [this, NomeRuolo, V]() { Chiedi(CasaMobile, NomeRuolo, V); }, Adesso != V)
			];
		}
		Fila->AddSlot().AutoWidth().Padding(FMargin(4.f, 0.f, 0.f, 0.f))
		[
			Pulsante(LOCTEXT("MobileVia", "Via"), [this, NomeRuolo]() { Chiedi(CasaMobile, NomeRuolo, 0); }, Adesso > 0)
		];
		Aggiungi(SNew(SBorder)
			.BorderImage(&Riquadro)
			.Padding(FMargin(10.f, 3.f))
			[
				Fila
			], 3.f);
	}

	// lasciarla
	Aggiungi(SNew(SButton)
		.HAlign(HAlign_Center)
		.OnClicked_Lambda([this]()
		{
			const double Adesso = FSlateApplication::Get().GetCurrentTime();
			if (Adesso <= LasciaFino)
			{
				LasciaFino = 0.0;
				Chiedi(CasaLascia);
			}
			else
			{
				LasciaFino = Adesso + CasaSecondiConferma;
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text_Lambda([this]()
			{
				const bool bConferma = FSlateApplication::Get().GetCurrentTime() <= LasciaFino;
				return bConferma
					? (Vista.bComprata ? FText::Format(LOCTEXT("LasciaSicuroResa", "Sicuro? Il Balivo ti rende {0}"), FText::FromString(Vista.Rimborso))
						: LOCTEXT("LasciaSicuro", "Sicuro? L'affitto pagato non torna"))
					: LOCTEXT("Lascia", "Lascia la casa");
			})
			.Font(Caratteri->Titolo(13.f, TEXT("Bold")))
			.ColorAndOpacity_Lambda([this]()
			{
				return FSlateColor(FSlateApplication::Get().GetCurrentTime() <= LasciaFino ? ValdorsoTema::Rubrica() : ValdorsoTema::Inchiostro());
			})
		], 18.f);
}

void SValdorsoCasa::Aggiorna(const FValdorsoCasaVista& Nuova)
{
	const bool bEraTarga = Vista.bLibera;
	Vista = Nuova;
	if (bEraTarga && Nuova.bMia)
	{
		Settimane = 1;
	}
	Rifai();
}

FReply SValdorsoCasa::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Tasto = InKeyEvent.GetKey();
	if (Tasto == EKeys::Escape || Tasto == EKeys::Gamepad_FaceButton_Right)
	{
		OnChiudi.ExecuteIfBound();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

void SValdorsoCasa::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InDeltaTime);
	if (!HasKeyboardFocus() && !HasFocusedDescendants())
	{
		FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
	}
	const APlayerController* Chi = Controllore.Get();
	const APawn* Corpo = Chi ? Chi->GetPawn() : nullptr;
	if (!Corpo || (Vista.bLibera && FVector::Dist(Corpo->GetActorLocation(), Partenza) > CasaRaggioTarga))
	{
		OnChiudi.ExecuteIfBound();
	}
}

namespace ValdorsoCasaSchermo
{
	bool Aperta(const APlayerController* Controllore)
	{
		const UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		return Zaino && Zaino->SchermataCasa.IsValid();
	}

	bool Apri(APlayerController* Controllore, const FValdorsoCasaVista& Vista)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		UWorld* Mondo = Controllore ? Controllore->GetWorld() : nullptr;
		UGameViewportClient* Viewport = Mondo ? Mondo->GetGameViewport() : nullptr;
		if (!Zaino || !Viewport || !Controllore->IsLocalController() || !Controllore->GetPawn())
		{
			return false;
		}
		// una vista vuota (la casa lasciata): si chiude
		if (Vista.Casa.IsEmpty())
		{
			Chiudi(Controllore);
			return true;
		}
		if (Zaino->SchermataCasa.IsValid())
		{
			Zaino->SchermataCasa->Aggiorna(Vista);
			return true;
		}
		const AValdorsoPlayerController* Nostro = Cast<AValdorsoPlayerController>(Controllore);
		if (ValdorsoZainoSchermo::Aperto(Controllore) || ValdorsoBottegaSchermo::Aperta(Controllore) || ValdorsoPostaSchermo::Aperta(Controllore)
			|| (Nostro && Nostro->SchermataAperta()))
		{
			return false;
		}
		TWeakObjectPtr<APlayerController> Debole(Controllore);
		SAssignNew(Zaino->SchermataCasa, SValdorsoCasa)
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
		Viewport->AddViewportWidgetContent(Zaino->SchermataCasa.ToSharedRef(), 57);
		FInputModeUIOnly Modo;
		Modo.SetWidgetToFocus(Zaino->SchermataCasa);
		Controllore->SetInputMode(Modo);
		Controllore->bShowMouseCursor = true;
		return true;
	}

	void Chiudi(APlayerController* Controllore)
	{
		UValdorsoZainoComponent* Zaino = UValdorsoZainoComponent::Di(Controllore);
		if (!Zaino || !Zaino->SchermataCasa.IsValid())
		{
			return;
		}
		const TSharedRef<SValdorsoCasa> Schermo = Zaino->SchermataCasa.ToSharedRef();
		Zaino->SchermataCasa.Reset();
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
