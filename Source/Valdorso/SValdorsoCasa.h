// Valdorso - La pergamena della casa (v0.2.11 voce 1, 29/12/2026). Scritto da Claude. Vedi ValdorsoCase.h.
//
// Due facce:
// - la targa del Balivo, sulla porta di una casa libera: il prezzo per comprarla (con la tassa della settimana) e
//   l'affitto; "Compra" e "Affitta per N settimane" (N si sceglie da 1 a 4);
// - la propria casa (/casa, o appena presa): comprata o affittata, fino a quando e' pagata, "Paga N settimane", gli
//   ospiti (aggiungere col nome della tessera, togliere) e "Lascia la casa" (va premuto due volte).
// Tutto chiede al server (UValdorsoZainoComponent::ServerCasa), che rimanda la casa rifatta (Aggiorna). Esc chiude; la
// targa si chiude anche allontanandosi dalla porta.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "ValdorsoCase.h"

class APlayerController;
class FValdorsoCaratteri;
class SEditableTextBox;
class SVerticalBox;
class UValdorsoZainoComponent;

class VALDORSO_API SValdorsoCasa : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValdorsoCasa) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, Controllore)
		SLATE_ARGUMENT(TWeakObjectPtr<UValdorsoZainoComponent>, Zaino)
		SLATE_ARGUMENT(FValdorsoCasaVista, Vista)
		SLATE_EVENT(FSimpleDelegate, OnChiudi)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** La casa rifatta dal server. */
	void Aggiorna(const FValdorsoCasaVista& Nuova);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	/** Rifa' il contenuto (targa o casa sua). */
	void Rifai();
	TSharedRef<SWidget> Pulsante(const TAttribute<FText>& Testo, TFunction<void()> Azione, TAttribute<bool> Abilitato = true);
	TSharedRef<SWidget> Riga(const FText& Testo, float Dimensione = 17.f, FName Stile = TEXT("Regular"));
	void Chiedi(uint8 Azione, const FString& Nome = FString(), int32 Numero = 0);

	TWeakObjectPtr<APlayerController> Controllore;
	TWeakObjectPtr<UValdorsoZainoComponent> Zaino;
	FValdorsoCasaVista Vista;
	FSimpleDelegate OnChiudi;
	TSharedPtr<FValdorsoCaratteri> Caratteri;
	FSlateBrush Carta;
	FSlateBrush Velo;
	FSlateBrush Riquadro;
	TSharedPtr<SVerticalBox> Contenuto;
	TSharedPtr<SEditableTextBox> CasellaOspite;
	/** Quante settimane (affitto, o da pagare). */
	int32 Settimane = 1;
	/** "Lascia la casa" premuto una volta: fino a quando aspetta la conferma (secondi della finestra). */
	double LasciaFino = 0.0;
	/** Dove era il colono quando si e' aperta la targa (allontanandosi si chiude; la casa sua no). */
	FVector Partenza = FVector::ZeroVector;
};

namespace ValdorsoCasaSchermo
{
	/** Vero se su questo PC la pergamena della casa e' aperta. */
	VALDORSO_API bool Aperta(const APlayerController* Controllore);

	/** La apre (o, se e' gia' aperta, la rifa'; una vista vuota la chiude). Falso se adesso non si puo'. */
	VALDORSO_API bool Apri(APlayerController* Controllore, const FValdorsoCasaVista& Vista);

	/** La chiude e torna al gioco. */
	VALDORSO_API void Chiudi(APlayerController* Controllore);
}
