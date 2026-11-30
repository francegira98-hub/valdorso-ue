// Valdorso - "La tua email" (vedi il .h). Scritto da Claude il 30/11/2026.

#include "SValdorsoEmail.h"
#include "SValdorsoAccesso.h"
#include "ValdorsoTemaUI.h"
#include "HAL/PlatformTime.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "ValdorsoEmail"

void SValdorsoEmail::Construct(const FArguments& InArgs)
{
	Stile = MakeShared<FValdorsoStileAccesso>();
	OnManda = InArgs._OnManda;
	OnConferma = InArgs._OnConferma;
	OnChiudi = InArgs._OnChiudi;
	Messaggio = LOCTEXT("Chiedo", "Chiedo al server...");

	FSlateFontInfo FontTitolo = Stile->Caratteri->Titolo(30.f, TEXT("Bold"));
	FontTitolo.LetterSpacing = 30;

	const TAttribute<bool> Liberi = TAttribute<bool>::CreateLambda([this]() { return !bAttesa; });

	CampoEmail = Stile->Campo(LOCTEXT("SugEmail", "nome@esempio.it"), false,
		FOnTextCommitted::CreateLambda([this](const FText&, ETextCommit::Type Tipo) { if (Tipo == ETextCommit::OnEnter) { Manda(); } }));
	CampoCodice = Stile->Campo(LOCTEXT("SugCodice", "6 cifre"), false,
		FOnTextCommitted::CreateLambda([this](const FText&, ETextCommit::Type Tipo) { if (Tipo == ETextCommit::OnEnter) { Conferma(); } }));

	auto Riga = [this](const FText& Titolo, const TSharedRef<SWidget>& Contenuto)
	{
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 4.f)) [ Stile->Etichetta(Titolo) ]
			+ SVerticalBox::Slot().AutoHeight() [ Contenuto ];
	};

	ChildSlot
	[
		SNew(SOverlay)

		+ SOverlay::Slot()
		[
			SNew(SImage).Image(&Stile->Velo)
		]

		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(&Stile->SfondoPannello)
			.Padding(FMargin(50.f, 36.f))
			[
				SNew(SBox).WidthOverride(560.f)
				[
					SNew(SVerticalBox)

					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Titolo", "La tua email"))
						.Font(FontTitolo)
						.ColorAndOpacity_Lambda([]()
						{
							const float Colpo = ValdorsoTema::Battito(FPlatformTime::Seconds());
							return FSlateColor(FMath::Lerp(ValdorsoTema::Oro(), ValdorsoTema::OroChiaro(), Colpo * 0.6f));
						})
					]

					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f, 0.f, 6.f))
					[
						Stile->Separatore(260.f)
					]

					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 0.f, 0.f, 8.f))
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Spiega", "Con un'email verificata, se dimentichi la password il gioco ti manda li' un codice per sceglierne una nuova. L'email la vede solo il server: nessun colono, nemmeno lo staff dal gioco."))
						.Font(Stile->Caratteri->Testo(18.f, TEXT("Italic")))
						.ColorAndOpacity(ValdorsoTema::TestoSecondario())
						.AutoWrapText(true)
					]

					// Lo stato: che email c'e' adesso
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 4.f, 0.f, 4.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this]() { return TestoStato(); })
						.Font(Stile->Caratteri->Testo(20.f))
						.ColorAndOpacity_Lambda([this]() { return FSlateColor(bVerificata ? ValdorsoTema::OroChiaro() : ValdorsoTema::Pergamena()); })
						.AutoWrapText(true)
					]

					+ SVerticalBox::Slot().AutoHeight()
					[
						Riga(LOCTEXT("EtEmail", "EMAIL NUOVA"), CampoEmail.ToSharedRef())
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f))
					[
						SNew(SBox).WidthOverride(360.f)
						[
							Stile->Pulsante(LOCTEXT("Manda", "Mandami il codice"), FSimpleDelegate::CreateLambda([this]() { Manda(); }), 20.f, Liberi)
						]
					]

					+ SVerticalBox::Slot().AutoHeight()
					[
						Riga(LOCTEXT("EtCodice", "CODICE ARRIVATO PER EMAIL"), CampoCodice.ToSharedRef())
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 10.f))
					[
						SNew(SBox).WidthOverride(360.f)
						[
							Stile->Pulsante(LOCTEXT("Conferma", "Conferma"), FSimpleDelegate::CreateLambda([this]() { Conferma(); }), 20.f, Liberi)
						]
					]

					// Il messaggio del server
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0.f, 10.f, 0.f, 0.f))
					[
						SNew(STextBlock)
						.Text_Lambda([this]() { return Messaggio; })
						.Font(Stile->Caratteri->Testo(19.f))
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
						.Visibility_Lambda([this]() { return Messaggio.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
						.ColorAndOpacity_Lambda([this]() { return FSlateColor(bErrore ? ValdorsoTema::Brace() : ValdorsoTema::Pergamena()); })
					]

					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0.f, 16.f, 0.f, 0.f))
					[
						SNew(SBox).WidthOverride(260.f)
						[
							Stile->Pulsante(LOCTEXT("Indietro", "Indietro"), FSimpleDelegate::CreateLambda([this]() { OnChiudi.ExecuteIfBound(); }), 18.f)
						]
					]
				]
			]
		]
	];
}

FText SValdorsoEmail::TestoStato() const
{
	if (bVerificata && !InAttesa.IsEmpty())
	{
		return FText::Format(LOCTEXT("StatoCambio", "Email verificata: {0}. In attesa del codice per: {1}."), FText::FromString(Email), FText::FromString(InAttesa));
	}
	if (bVerificata)
	{
		return FText::Format(LOCTEXT("StatoOk", "Email verificata: {0}."), FText::FromString(Email));
	}
	if (!InAttesa.IsEmpty())
	{
		return FText::Format(LOCTEXT("StatoAttesa", "Nessuna email verificata. In attesa del codice per: {0}."), FText::FromString(InAttesa));
	}
	return LOCTEXT("StatoNiente", "Nessuna email: se dimentichi la password ti restano solo i codici di recupero.");
}

void SValdorsoEmail::MostraStato(const FString& InEmail, bool bInVerificata, const FString& InInAttesa, const FText& InMessaggio, bool bInErrore)
{
	Email = InEmail;
	bVerificata = bInVerificata;
	InAttesa = InInAttesa;
	Messaggio = InMessaggio;
	bErrore = bInErrore;
	bAttesa = false;
	if (!bInErrore && bInVerificata && InInAttesa.IsEmpty() && CampoCodice.IsValid())
	{
		CampoCodice->SetText(FText::GetEmpty());
	}
}

void SValdorsoEmail::Manda()
{
	if (bAttesa || !CampoEmail.IsValid())
	{
		return;
	}
	const FString Scritta = CampoEmail->GetText().ToString().TrimStartAndEnd();
	if (Scritta.IsEmpty() || !Scritta.Contains(TEXT("@")))
	{
		Messaggio = LOCTEXT("Vuota", "Scrivi la tua email (nome@esempio.it).");
		bErrore = true;
		return;
	}
	bAttesa = true;
	bErrore = false;
	Messaggio = LOCTEXT("Mando", "Mando il codice...");
	OnManda.ExecuteIfBound(Scritta);
}

void SValdorsoEmail::Conferma()
{
	if (bAttesa || !CampoCodice.IsValid())
	{
		return;
	}
	FString Cifre;
	for (const TCHAR C : CampoCodice->GetText().ToString())
	{
		if (FChar::IsDigit(C))
		{
			Cifre.AppendChar(C);
		}
	}
	if (Cifre.Len() != 6)
	{
		Messaggio = LOCTEXT("Sei", "Il codice ha 6 cifre: lo trovi nell'ultima email arrivata.");
		bErrore = true;
		return;
	}
	bAttesa = true;
	bErrore = false;
	Messaggio = LOCTEXT("Controllo", "Controllo il codice...");
	OnConferma.ExecuteIfBound(Cifre);
}

TSharedPtr<SWidget> SValdorsoEmail::FuocoIniziale() const
{
	return CampoEmail;
}

FReply SValdorsoEmail::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Tasto = InKeyEvent.GetKey();
	if (Tasto == EKeys::Escape || Tasto == EKeys::Gamepad_FaceButton_Right)
	{
		OnChiudi.ExecuteIfBound();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(MyGeometry, InKeyEvent);
}

#undef LOCTEXT_NAMESPACE
