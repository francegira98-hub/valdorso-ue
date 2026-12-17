// Valdorso - La pergamena del Libro delle Arti (v0.2.9 voce 8, 10/12/2026). Scritto da Claude. Vedi ValdorsoLoggia.h.
//
// Come la bottega: il titolo, la prima legge della Loggia, e una riga per Arte con il grado del colono, i suoi punti,
// cosa gli manca per salire (in rosso) e due pulsanti: "Sali a <grado>" (solo se puo') e "Lascia" (solo da Garzone in su;
// va premuto due volte, perche' si torna Novizio). I pulsanti chiedono al server (UValdorsoZainoComponent::ServerArte);
// il Libro rifatto dal server torna con Aggiorna. Si chiude con Esc o E, o allontanandosi dal Libro.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Styling/SlateBrush.h"
#include "ValdorsoLoggia.h"

class APlayerController;
class FValdorsoCaratteri;
class SVerticalBox;
class UValdorsoZainoComponent;

class VALDORSO_API SValdorsoLibroArti : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValdorsoLibroArti) {}
		SLATE_ARGUMENT(TWeakObjectPtr<APlayerController>, Controllore)
		SLATE_ARGUMENT(TWeakObjectPtr<UValdorsoZainoComponent>, Zaino)
		SLATE_ARGUMENT(FValdorsoLibroVista, Vista)
		SLATE_EVENT(FSimpleDelegate, OnChiudi)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Il Libro rifatto dal server (dopo "Sali" o "Lascia"). */
	void Aggiorna(const FValdorsoLibroVista& Nuova);

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;

private:
	TSharedRef<SWidget> Riga(int32 Indice);
	/** (17/12, v0.2.9 voce 10) La parte della bottega (proposta, maestro, allievi): si rifa' a ogni Aggiorna. */
	void RifaiBottega();
	TSharedRef<SWidget> Pulsante(const FText& Testo, uint8 Azione, const FString& Chi, bool bAbilitato = true);
	const FValdorsoRigaArte* RigaDi(int32 Indice) const;
	FText TestoMarchio() const;

	TWeakObjectPtr<APlayerController> Controllore;
	TWeakObjectPtr<UValdorsoZainoComponent> Zaino;
	FValdorsoLibroVista Vista;
	FSimpleDelegate OnChiudi;
	TSharedPtr<FValdorsoCaratteri> Caratteri;
	FSlateBrush Carta;
	FSlateBrush Velo;
	FSlateBrush Riquadro;
	FSlateBrush RiquadroChiuso;
	TSharedPtr<SVerticalBox> Bottega;
	/** Dove era il colono quando si e' aperto (allontanandosi si chiude). */
	FVector Partenza = FVector::ZeroVector;
	/** "Lascia" premuto una volta: quale riga e fino a quando aspetta la conferma (secondi della finestra). */
	int32 LasciaChiesto = INDEX_NONE;
	double LasciaFino = 0.0;
};

namespace ValdorsoLibroSchermo
{
	/** Vero se su questo PC il Libro e' aperto. */
	VALDORSO_API bool Aperto(const APlayerController* Controllore);

	/** Apre il Libro (o, se e' gia' aperto, lo rifa' con le righe nuove). */
	VALDORSO_API bool Apri(APlayerController* Controllore, const FValdorsoLibroVista& Vista);

	/** Lo chiude e torna al gioco. */
	VALDORSO_API void Chiudi(APlayerController* Controllore);
}
