// Valdorso - "La tua email" (30/11/2026, scritto da Claude; v0.2.8, voce 2 "email e recupero della password").
//
// Dalla pausa (Esc -> La tua email), nello stile "Oro e brace": mostra l'email dell'account (mascherata, f***@gmail.com)
// e se e' verificata. Si scrive l'email nuova -> "Mandami il codice" (il server la manda dal postino, 6 cifre, 30
// minuti) -> si scrive il codice -> "Conferma": da li' l'email e' quella dell'account, e se si dimentica la password,
// in "Ho perso la password" arriva li' un codice. Esc chiude e torna alla pausa. Tutto il lavoro lo fa il server
// (UValdorsoArchivista::ImpostaEmail / VerificaEmail): qui ci sono solo i campi e i messaggi.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class FValdorsoStileAccesso;
class SEditableTextBox;

DECLARE_DELEGATE_OneParam(FValdorsoSuTestoEmail, const FString&);

class VALDORSO_API SValdorsoEmail : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValdorsoEmail) {}
		/** "Mandami il codice": l'email scritta. */
		SLATE_EVENT(FValdorsoSuTestoEmail, OnManda)
		/** "Conferma": il codice scritto. */
		SLATE_EVENT(FValdorsoSuTestoEmail, OnConferma)
		SLATE_EVENT(FSimpleDelegate, OnChiudi)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** La risposta del server: l'email (mascherata) e se e' verificata, quella che aspetta il codice, e un messaggio. */
	void MostraStato(const FString& Email, bool bVerificata, const FString& InAttesa, const FText& Messaggio, bool bErrore);

	/** Il widget a cui dare il fuoco. */
	TSharedPtr<SWidget> FuocoIniziale() const;

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void Manda();
	void Conferma();
	FText TestoStato() const;

	TSharedPtr<FValdorsoStileAccesso> Stile;
	FValdorsoSuTestoEmail OnManda;
	FValdorsoSuTestoEmail OnConferma;
	FSimpleDelegate OnChiudi;

	TSharedPtr<SEditableTextBox> CampoEmail;
	TSharedPtr<SEditableTextBox> CampoCodice;

	FString Email;
	bool bVerificata = false;
	FString InAttesa;
	FText Messaggio;
	bool bErrore = false;
	/** Vero mentre si aspetta il server (i pulsanti si spengono). */
	bool bAttesa = true;
};
