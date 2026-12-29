// Valdorso - La pergamena della posta (v0.2.10 voce 1, 17/12/2026). Scritto da Claude. Vedi ValdorsoPosta.h.
//
// Si apre da Gemma ("Fammi vedere la posta"). In alto le lettere arrivate per il colono, dalla piu' nuova: chi l'ha
// scritta, quando e' arrivata, se il sigillo e' ancora intero; "Leggi" (la prima volta rompe il sigillo) e "Butta" (va
// premuto due volte). Sotto, il foglio per scriverne una: a chi (il nome sulla sua tessera), il testo, "Spedisci".
// Leggendo, la pergamena mostra la lettera, con "Torna alla posta". Tutto chiede al server
// (UValdorsoZainoComponent::ServerPosta), che rimanda la posta rifatta (Aggiorna) o la lettera (MostraLettera).
// Si chiude con Esc (la E no: si sta scrivendo), o allontanandosi da Gemma.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "ValdorsoPosta.h"

class APlayerController;
class FValdorsoCaratteri;
class SEditableTextBox;
class SMultiLineEditableTextBox;
class STextBlock;
class SVerticalBox;
class SWidgetSwitcher;
class UValdorsoZainoComponent;

class VALDORSO_API SValdorsoPosta : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValdorsoPosta) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, Controllore)
		SLATE_ARGUMENT(TWeakObjectPtr<UValdorsoZainoComponent>, Zaino)
		SLATE_ARGUMENT(FValdorsoPostaVista, Vista)
		SLATE_EVENT(FSimpleDelegate, OnChiudi)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** La posta rifatta dal server (dopo Spedisci, Leggi o Butta). */
	void Aggiorna(const FValdorsoPostaVista& Nuova);

	/** Mostra una lettera (arrivata dal server dopo "Leggi"). */
	void MostraLettera(const FValdorsoLetteraAperta& Lettera);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	/** Rifa' le righe delle lettere arrivate. */
	void RifaiElenco();
	/** (28/12) Rifa' il pezzo del sigillo (com'e', e la scelta di colore e simbolo). */
	void RifaiSigillo();
	/** (28/12 notte) Rifa' l'elenco dei prestiti e degli accordi; e chiede al server (ServerFoglio). */
	void RifaiFogli();
	/** (29/12) Rifa' la sacca dei corrieri (quelle da portare, e quelle che porta lui). */
	void RifaiSacca();
	void ChiediFoglio(uint8 Azione, const FString& Id, const FString& A, int32 Numero, int32 Giorni, const FString& Testo);
	TSharedRef<SWidget> RigaLettera(const FValdorsoLetteraVista& Lettera);
	TSharedRef<SWidget> Pulsante(const TAttribute<FText>& Testo, TFunction<void()> Azione, TAttribute<bool> Abilitato = true);
	void Chiedi(uint8 Azione, const FString& Id, const FString& A = FString(), const FString& Testo = FString());
	void Spedisci();
	void TornaAllElenco();

	TWeakObjectPtr<APlayerController> Controllore;
	TWeakObjectPtr<UValdorsoZainoComponent> Zaino;
	FValdorsoPostaVista Vista;
	FValdorsoLetteraAperta Aperta;
	FSimpleDelegate OnChiudi;
	TSharedPtr<FValdorsoCaratteri> Caratteri;
	FSlateBrush Carta;
	FSlateBrush Velo;
	FSlateBrush Riquadro;
	FSlateBrush Foglio;
	TSharedPtr<SWidgetSwitcher> Pagine;
	TSharedPtr<SVerticalBox> Elenco;
	TSharedPtr<SVerticalBox> PannelloSigillo;
	/** (28/12 notte) l'anello falso: a chi farlo copiare, e se la lettera parte con lui */
	TSharedPtr<SEditableTextBox> CasellaFalso;
	bool bUsaFalso = false;
	/** (29/12) quando consegnarla: indice in ValdorsoPosta::GiorniFuturo (0 = col corriere) */
	int32 SceltaFuturo = 0;
	/** (29/12) a mano, con un corriere; e la sacca dei corrieri */
	bool bAMano = false;
	TSharedPtr<SVerticalBox> ElencoSacca;
	/** (28/12 notte) la pagina dei prestiti e degli accordi */
	TSharedPtr<SVerticalBox> ElencoFogli;
	TSharedPtr<SEditableTextBox> CasellaFoglioA;
	TSharedPtr<SEditableTextBox> CasellaLucio;
	TSharedPtr<SEditableTextBox> CasellaGiorni;
	TSharedPtr<SMultiLineEditableTextBox> CasellaAccordo;
	bool bAccordo = false;
	bool bSceltaSigillo = false;
	uint8 SceltoColore = 0;
	uint8 SceltoSimbolo = 0;
	TSharedPtr<SEditableTextBox> CasellaA;
	TSharedPtr<SMultiLineEditableTextBox> CasellaTesto;
	/** Il testo che si sta scrivendo (per contare le lettere). */
	FString Scritto;
	/** Dove era il colono quando si e' aperta (allontanandosi si chiude). */
	FVector Partenza = FVector::ZeroVector;
	/** "Butta" premuto una volta: quale lettera e fino a quando aspetta la conferma (secondi della finestra). */
	FString ButtaChiesto;
	double ButtaFino = 0.0;
	/** Spedisci premuto: non si rimanda finche' il server non risponde (o per qualche secondo). */
	double SpeditaFino = 0.0;
};

namespace ValdorsoPostaSchermo
{
	/** Vero se su questo PC la posta e' aperta. */
	VALDORSO_API bool Aperta(const APlayerController* Controllore);

	/** Apre la posta (o, se e' gia' aperta, la rifa'). Falso se adesso non si puo' (c'e' un'altra schermata). */
	VALDORSO_API bool Apri(APlayerController* Controllore, const FValdorsoPostaVista& Vista);

	/** Se la posta e' aperta, ci mostra la lettera. */
	VALDORSO_API void MostraLettera(APlayerController* Controllore, const FValdorsoLetteraAperta& Lettera);

	/** La chiude e torna al gioco. */
	VALDORSO_API void Chiudi(APlayerController* Controllore);
}
