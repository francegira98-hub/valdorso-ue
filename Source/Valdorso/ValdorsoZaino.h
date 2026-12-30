// Valdorso - Lo zaino, con il peso e le monete (v0.1.4 "Pericoli", seconda parte). Scritto da Claude il 08/11/2026.
//
// Come funziona:
// - UValdorsoZainoComponent sta sul PlayerController (uno per giocatore). Lo zaino vero lo tiene il server: il PC
//   chiede (usa, sposta, getta, metti nella barra) e il server controlla e decide; al giocatore arriva lo zaino come
//   è (solo a lui, COND_OwnerOnly). Le regole stanno in ValdorsoZainoDati.h, gli oggetti in ValdorsoOggetti.h.
// - Lo zaino si salva con il personaggio (FValdorsoPersonaggio::Zaino): il PlayerController lo dà al componente
//   quando il personaggio entra (Carica, con il suo Registro) e lo riprende quando salva (Dati). Chi entra la prima
//   volta riceve quello che ha portato con sé: la tessera, pane, mele, la borraccia, coltello, acciarino, mantello,
//   l'attrezzo del vecchio mestiere, il ricordo e gli Aureus (di più per chi è venuto per un debito). Chi entra con
//   l'accesso libero dell'editor riceve le cose di un colono qualunque (e non si salva niente).
// - Il peso: oltre 30 kg non si corre, oltre 40 si cammina piano (lo applicano allo stesso modo il server e il PC,
//   UValdorsoMovementComponent::FattoreCarico). Il mantello nello zaino dimezza la pioggia (ValdorsoBagnato.h).
// - Usare: il pane e le mele si mangiano (salute e stamina), la borraccia si beve a sorsi (si riempie da sola
//   entrando nell'acqua del lago o del fiume), le erbe di Nonna Edda curano, la tessera, il quaderno e il libro si
//   leggono. Un oggetto ogni secondo, e non da caduti.
// - La barra delle azioni (tasti 1-8, ValdorsoBarre.h) usa gli oggetti messi nei suoi posti; si sceglie nello zaino.
// - Lo zaino (tasto I): la pergamena con la griglia 6 x 4, il peso, gli Aureus e gli 8 tasti (SValdorsoZaino.h).
// - (08/11) I doni dei PNG: Bruno alla prima scodella (il pane nero), Nonna Edda a chi le porta rispetto (le erbe).
// Comandi di console (sul server, o giocando da soli): Valdorso.Zaino.Dai <Id> [quanti], Valdorso.Zaino.Monete <n>,
// Valdorso.Zaino.Svuota, Valdorso.Zaino.Elenco (gli Id degli oggetti).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "ValdorsoZainoDati.h"
#include "ValdorsoTessera.h"
#include "ValdorsoLoggia.h"
#include "ValdorsoPosta.h"
#include "ValdorsoCase.h"
#include "ValdorsoZaino.generated.h"

class APlayerController;
class SValdorsoZaino;
class SValdorsoTessera;
class SValdorsoContratto;
class SValdorsoBottega;
class SValdorsoBaule;
class SValdorsoLibroArti;
class SValdorsoPosta;
class SValdorsoCasa;
class AValdorsoPorta;
class AValdorsoPostoArredo;
struct FValdorsoRegistro;

UCLASS(ClassGroup = (Valdorso))
class VALDORSO_API UValdorsoZainoComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UValdorsoZainoComponent();

	/** Lo zaino del giocatore di quel PlayerController (nullptr se non ce l'ha). */
	static UValdorsoZainoComponent* Di(const APlayerController* Controllore);

	/** Lo zaino com'è adesso (sul server quello vero, sul PC quello arrivato dal server). */
	const FValdorsoZaino& Contenuto() const { return Zaino; }

	/** Il peso di adesso, in kg. */
	float Peso() const;

	/** Cresce a ogni cambiamento dello zaino su questo PC: la schermata e la barra lo guardano per rifarsi. */
	int32 Cambiamenti() const { return NumeroCambiamenti; }

	// --- Sul server ---------------------------------------------------------------------------------

	/** Il personaggio entra: il suo zaino letto dal file (e, la prima volta, quello che porta dall'arrivo). */
	void Carica(const FValdorsoZaino& Salvato, const FValdorsoRegistro* Registro);

	/** (16/11, v0.2.6) Server: vero dopo Carica (c'e' un personaggio con il suo file). */
	bool HaPersonaggio() const { return bPersonaggio; }

	/** Lo zaino com'è adesso, da salvare nel file del personaggio. */
	FValdorsoZaino Dati() const { return Zaino; }

	/** Dà oggetti al colono (con l'avviso "Ricevi: ..."); restituisce quanti ne sono entrati. (14/11, v0.2.3) Con il grado
	 *  (ValdorsoQualita.h) e la provenienza ("Trovata nella grotta del nord"), se ce l'hanno. */
	int32 Dai(FName Id, int32 Quantita, bool bAvvisa = true, uint8 Qualita = 0, const FString& Provenienza = FString());

	/** (14/11, v0.2.3) Lo zaino di chi comanda quel corpo (nullptr per i lupi, i PNG, i manichini). */
	static UValdorsoZainoComponent* DelCorpo(const AActor* Corpo);

	/** (14/11, v0.2.3) Quanto colpisce (falso: la destra) o para (vero: la sinistra) quello che ha in mano: il grado, e la
	 *  meta' se e' rovinato. 1 se non ha niente. */
	float ForzaInMano(bool bSinistra, bool bParata) const;

	/** (14/11, v0.2.3) L'arma (o lo scudo) in mano si consuma; se si rovina, il colono lo legge. */
	void ConsumaInMano(bool bSinistra, int32 Quanto = 1);

	/** (14/11, v0.2.3) Il grado di quello che ha in mano (per le frecce: l'arco). */
	uint8 QualitaInMano(bool bSinistra) const;

	/** (10/11) Cambia lo zaino da fuori (la Gilda: il foglio, la paga, la consegna). Cosa restituisce vero se ha cambiato
	 *  qualcosa: allora lo zaino arriva al PC e si salva. */
	bool Cambia(TFunctionRef<bool(FValdorsoZaino&)> Cosa);

	/** Per le prove (console): cambia gli Aureus, svuota lo zaino. */
	void ImpostaMonete(int32 Monete);
	void Svuota();

	/** (09/11) La tessera del personaggio, come si vede (la mette il PlayerController quando il personaggio entra). */
	void ImpostaTessera(const FValdorsoTesseraVista& Vista);

	/** (09/11) Mostra la tessera a chi si ha davanti (un altro colono entro 3,5 m): a lui si apre. */
	UFUNCTION(Server, Reliable)
	void ServerMostraTessera();

	/** (09/11) Apre una tessera su questo PC: la propria, o quella che un altro colono (Colono) ti mostra. */
	UFUNCTION(Client, Reliable)
	void ClientTessera(const FValdorsoTesseraVista& Vista, APawn* Colono, bool bPropria);

	/** (18/11, v0.2.7) Server: offre un contratto da firmare (ValdorsoContratto.h). DaChi e' chi lo porge (Livia): la
	 *  firma vale solo li' vicino e per pochi minuti. Al giocatore si apre la pergamena. */
	void OffriContratto(FValdorsoContrattoVista Vista, AActor* DaChi);

	/** (19/11) Server: il nome e cognome scritti sulla tessera (per le firme sui registri). */
	FString NomeSullaTessera();

	/** (29/12, v0.2.10 voce 6) Server: la tessera vera (i timbri), e un timbro nuovo, che resta nel file del personaggio
	 *  (ValdorsoControlli.h). */
	const FValdorsoTessera& TesseraVera();
	void Timbra(const FString& Timbro);
	/** (29/12) Server: le guardie di notte (ValdorsoControlli::Giro): il giorno della valle in cui l'hanno chiamato
	 *  (-1: no), dove, e se se n'e' andato senza tessera ed e' gia' stato annotato. */
	int64 NotteRichiamato = -1;
	FVector NotteDove = FVector::ZeroVector;
	bool bNotteAnnotato = false;

	/** (19/11) Server: fa leggere un foglio (il registro della ronda con le firme): la stessa pergamena del contratto,
	 *  senza firma. Non offre niente: una firma mandata per questo foglio viene rifiutata. */
	void MostraFoglio(FValdorsoContrattoVista Vista);

	/** (18/11) Apre la pergamena del contratto su questo PC (SValdorsoContratto.h). */
	UFUNCTION(Client, Reliable)
	void ClientContratto(const FValdorsoContrattoVista& Vista);

	/** (18/11) Il giocatore ha firmato il contratto che gli e' stato offerto. */
	UFUNCTION(Server, Reliable)
	void ServerFirmaContratto(FName Tipo, const FString& Firma);

	// --- Dal PC del giocatore (il server controlla) ------------------------------------------------------

	UFUNCTION(Server, Reliable)
	void ServerUsa(int32 Posto);

	/** Il tasto della barra delle azioni (0..7): usa il suo oggetto. */
	UFUNCTION(Server, Reliable)
	void ServerUsaAzione(int32 Tasto);

	UFUNCTION(Server, Reliable)
	void ServerSposta(int32 Da, int32 A);

	UFUNCTION(Server, Reliable)
	void ServerGetta(int32 Posto);

	/** Mette l'oggetto di un posto dello zaino in un tasto della barra (Posto INDEX_NONE = vuota il tasto). */
	UFUNCTION(Server, Reliable)
	void ServerAssegna(int32 Tasto, int32 Posto);

	/** (10/11) Il colono e' a un banco (o a un falo'): si apre la sua bottega su questo PC (ValdorsoBotteghe.h). */
	UFUNCTION(Client, Reliable)
	void ClientApriBottega(uint8 Banco);

	/** (10/11) Fa una ricetta di bottega (cuocere, conciare, comprare, vendere): il server controlla il banco e lo zaino. */
	UFUNCTION(Server, Reliable)
	void ServerRicetta(FName Ricetta);

	/** (12/11) Il colono e' davanti al suo baule (ValdorsoBaule.h): si apre su questo PC. */
	UFUNCTION(Client, Reliable)
	void ClientApriBaule();

	/** (12/11) Mette nel baule quello che c'e' in un posto dello zaino (il server controlla che il baule sia vicino). */
	UFUNCTION(Server, Reliable)
	void ServerDeposita(int32 Posto);

	/** (12/11) Riprende nello zaino quello che c'e' in un posto del baule. */
	UFUNCTION(Server, Reliable)
	void ServerRitira(int32 PostoBaule);

	/** (10/12, v0.2.9 voce 8) Server: il colono usa un punto della Loggia (EValdorsoPostoLoggia: il Libro delle Arti, la
	 *  bacheca, il registro dei marchi). Lo chiama AValdorsoPuntoLoggia::Interagisci. */
	void ApriLoggia(uint8 Posto);

	/** (10/12) Apre (o rifa') il Libro delle Arti su questo PC (SValdorsoLibroArti.h). */
	UFUNCTION(Client, Reliable)
	void ClientLibro(const FValdorsoLibroVista& Vista);

	/** (10/12) Al Libro delle Arti: sale di un grado in quell'Arte (EValdorsoArte), o la lascia (bLascia). Il server
	 *  controlla che il colono sia al Libro e le regole delle Arti (ValdorsoArti.h). */
	UFUNCTION(Server, Reliable)
	void ServerArte(uint8 Arte, bool bLascia);

	/** (17/12, v0.2.9 voce 10) Al Libro delle Arti, la bottega: 0 il maestro propone a Chi (il colono li' vicino) di venire
	 *  a bottega, 1 l'allievo accetta, 2 rifiuta, 3 l'allievo lascia la bottega, 4 il maestro congeda Chi. Il server
	 *  controlla tutto (al Libro tutti e due, le regole di ValdorsoArti.h). */
	UFUNCTION(Server, Reliable)
	void ServerBottega(uint8 Azione, const FString& Chi);

	/** (17/12) Rifa' il Libro delle Arti su questo PC, ma solo se e' gia' aperto (per chi sta a bottega con chi lo cambia). */
	UFUNCTION(Client, Reliable)
	void ClientLibroSeAperto(const FValdorsoLibroVista& Vista);

	/** (17/12) Server: quanto rende adesso un uso dell'abilita' di quell'Arte (a bottega da un maestro: di piu',
	 *  ValdorsoArti::CrescitaABottega). */
	float CrescitaABottega(EValdorsoArte Arte);

	/** (17/12, v0.2.10 voce 1) Server: apre la posta al colono (ValdorsoPosta.h). La chiama AValdorsoPNG quando Gemma
	 *  ha finito di parlare ("Fammi vedere la posta"). */
	void ApriPosta();

	/** (17/12) La posta su questo PC: bApri la apre (appena il dialogo si e' chiuso), se no la rifa' solo se e' aperta. */
	UFUNCTION(Client, Reliable)
	void ClientPosta(const FValdorsoPostaVista& Vista, bool bApri);

	/** (17/12) Alla posta: 0 spedisce (A, Testo), 1 apre e legge la lettera Id, 2 la butta, 3 (28/12) fa il sigillo
	 *  (A = colore della cera, Testo = simbolo, come numeri), 4 (28/12 notte) l'anello falso (A = di chi); spedendo,
	 *  Id = "falso" usa l'anello falso. (29/12) 5 prende dalla sacca dei corrieri la lettera Id, 6 la apre di nascosto;
	 *  spedendo, Id "mano" la manda a mano con un corriere. Il server controlla tutto
	 *  (vicino a Gemma, il nome di chi la riceve, le monete, le regole di ValdorsoPosta.h). */
	UFUNCTION(Server, Reliable)
	void ServerPosta(uint8 Azione, const FString& Id, const FString& A, const FString& Testo);

	/** (28/12 notte) Prestiti e accordi da Gemma (ValdorsoPosta.h): 0 propone un prestito (A, Numero = Lucio, Giorni),
	 *  1 propone un accordo (A, Testo), 2 firma (accetta) il foglio Id, 3 lo rifiuta, 4 lo annulla (chi l'ha proposto),
	 *  5 restituisce Numero Lucio, 6 butta la propria copia. */
	UFUNCTION(Server, Reliable)
	void ServerFoglio(uint8 Azione, const FString& Id, const FString& A, int32 Numero, int32 Giorni, const FString& Testo);

	/** (17/12) Una lettera da leggere, sulla pergamena della posta. */
	UFUNCTION(Client, Reliable)
	void ClientLettera(const FValdorsoLetteraAperta& Lettera);

	/** (17/12) La posta aperta (solo sul PC del giocatore, SValdorsoPosta.h). */
	TSharedPtr<SValdorsoPosta> SchermataPosta;

	/** (29/12, v0.2.11 voce 1) Server: la targa della porta di una casa libera (ValdorsoCase.h): apre la pergamena della
	 *  casa con i prezzi di quella porta. La chiama AValdorsoPorta. */
	void ApriTargaCasa(AValdorsoPorta* Porta);

	/** (29/12) Server: la pergamena della propria casa (/casa). */
	void ApriCasa();

	/** (30/12, voce 5) Server: accende o spegne il camino di quel posto (padrone o ospite), e getta un secchio d'acqua
	 *  sull'incendio della casa di quella porta (chiunque, con un secchio pieno). */
	void ToccaCamino(AValdorsoPostoArredo* Posto);
	void GettaAcqua(AValdorsoPorta* Porta);

	/** (29/12) La casa su questo PC: bApri la apre, se no la rifa' solo se e' aperta. */
	UFUNCTION(Client, Reliable)
	void ClientCasa(const FValdorsoCasaVista& Vista, bool bApri);

	/** (29/12) La casa: 0 compra Casa, 1 la affitta per Numero settimane, 2 paga Numero settimane della propria, 3
	 *  aggiunge l'ospite Nome, 4 lo toglie, 5 lascia la casa. (30/12) 6 un mobile (Nome = ruolo, Numero = versione,
	 *  0 = via), 7 ripara i danni del fuoco. Il server controlla tutto (vicino alla porta per prenderla,
	 *  le monete, le regole di ValdorsoCase.h). */
	UFUNCTION(Server, Reliable)
	void ServerCasa(uint8 Azione, const FString& Casa, const FString& Nome, int32 Numero);

	/** (29/12) La pergamena della casa aperta (solo sul PC del giocatore, SValdorsoCasa.h). */
	TSharedPtr<SValdorsoCasa> SchermataCasa;

	/** (10/12) Il Libro delle Arti aperto (solo sul PC del giocatore). */
	TSharedPtr<SValdorsoLibroArti> SchermataLibro;

	/** (12/11) Il baule aperto (solo sul PC del giocatore). */
	TSharedPtr<SValdorsoBaule> SchermataBaule;

	/** (10/11) La bottega aperta (solo sul PC del giocatore). */
	TSharedPtr<SValdorsoBottega> SchermataBottega;

	/** La schermata aperta (solo sul PC del giocatore). */
	TSharedPtr<SValdorsoZaino> Schermata;

	/** (09/11) La tessera aperta (solo sul PC del giocatore, ValdorsoTesseraSchermo). */
	TSharedPtr<SValdorsoTessera> SchermataTessera;

	/** (18/11) Il contratto aperto (solo sul PC del giocatore, ValdorsoContrattoSchermo). */
	TSharedPtr<SValdorsoContratto> SchermataContratto;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Server: usa l'oggetto di un posto (le regole: mangiare, bere, curarsi, leggere). */
	void Usa(int32 Posto);
	/** Server: lo zaino è cambiato (al PC arriva da solo); il file si salva fra poco, una volta sola. */
	void Cambiato();
	/** Server: (09/11) il colono ha in mano quello che dice lo zaino (ValdorsoArmi.h). */
	void ArmiInMano();
	/** Server: troppe richieste dal PC in un secondo? (chi ne manda di più sta barando) */
	bool TroppeRichieste();
	/** Server e PC: il peso sul movimento del colono. */
	void ApplicaPeso();
	/** Server: la borraccia si riempie nell'acqua. */
	void ControllaAcqua();
	/** Server: senza personaggio (l'accesso libero dell'editor) una tessera di prova, con il nome di chi gioca. */
	void TesseraDiProva();
	/** Server: (18/11) la tessera come si vede adesso: con la qualifica del grado nelle Guardie di Valdorso. */
	FValdorsoTesseraVista TesseraDiAdesso() const;
	/** PC: (18/11) prova ad aprire il contratto arrivato; se c'e' ancora il dialogo aperto riprova fra un attimo. */
	void ProvaAdAprireIlContratto();
	/** Server: (10/12) il Libro delle Arti del colono com'e' adesso (i punti dalla sua crescita, il nome dalla tessera;
	 *  (17/12) e la bottega: allievi, maestro, proposte). */
	FValdorsoLibroVista LibroDiAdesso();
	/** Server: (17/12) lo zaino del colono con quel nome sulla tessera, se e' nella valle adesso (nullptr se no). */
	UValdorsoZainoComponent* ColonoDiNome(const FString& Nome);
	/** Server: (17/12) il nome di chi riceve una lettera come e' scritto sulla sua tessera (bEsiste falso se nella valle
	 *  nessuno si chiama cosi'). */
	FString DestinatarioVero(const FString& A, bool& bEsiste);
	/** Server: (28/12 notte) i soldi che aspettano nella cassa di Gemma passano nello zaino. */
	void RitiraCassa();
	/** Server: (29/12) il corriere consegna le lettere che porta a chi ha vicino. */
	void ConsegneDelCorriere();
	/** Server: (29/12, v0.2.11) le case scadute tornano libere; e la prima volta avvisa il colono della sua casa. */
	void GiroCase();
	bool bCasaAvvisata = false;
	/** PC: (17/12) prova ad aprire la posta arrivata; se c'e' ancora il dialogo con Gemma riprova fra un attimo. */
	void ProvaAdAprireLaPosta();
	/** Server: un avviso breve in alto sullo schermo del giocatore. */
	void Avvisa(const FText& Testo, float Secondi = 2.5f);

	UFUNCTION()
	void OnRep_Zaino();

	UPROPERTY(ReplicatedUsing = OnRep_Zaino)
	FValdorsoZaino Zaino;

	/** Server: la tessera di chi gioca (vuota finché il personaggio non entra: allora una di prova). */
	FValdorsoTesseraVista Tessera;
	double ProssimaTesseraMostrata = 0.0;

	/** Server: (18/11) il contratto offerto (NAME_None = nessuno), chi lo porge e fino a quando vale (secondi del mondo). */
	FName ContrattoOfferto;
	TWeakObjectPtr<AActor> ContrattoDa;
	double ContrattoFino = 0.0;
	/** PC: il contratto arrivato che aspetta di aprirsi, e quante volte ha provato. */
	FValdorsoContrattoVista ContrattoInArrivo;
	int32 ContrattoProve = 0;
	FTimerHandle ContrattoTimer;

	/** PC: (17/12) la posta arrivata che aspetta di aprirsi, e quante volte ha provato. */
	FValdorsoPostaVista PostaInArrivo;
	bool bPostaInArrivo = false;
	int32 PostaProve = 0;
	FTimerHandle PostaTimer;
	/** Server: (17/12) quando guardare di nuovo se e' arrivata una lettera, e quante sigillate c'erano (-1: ancora mai). */
	double ProssimaPosta = 0.0;
	/** Server: (29/12) quando guardare di nuovo se una guardia lo chiama, di notte. */
	double ProssimaNotte = 0.0;
	/** Server: (29/12) le consegne del corriere, e le opere da scrivano di oggi (al massimo OpereScrivanoGiorno). */
	double ProssimaConsegna = 0.0;
	int64 GiornoOpereScrivano = -1;
	int32 OpereScrivanoOggi = 0;
	int32 PostaSigillate = -1;
	/** Server: (28/12 notte) quanti fogli da firmare e quanti soldi in cassa c'erano l'ultima volta. */
	int32 PostaFogli = -1;
	int32 PostaCassa = -1;

	/** Server: vero dopo Carica (c'è un personaggio con il suo file). */
	bool bPersonaggio = false;
	bool bDaSalvare = false;
	double SalvaDopo = 0.0;
	double ProssimoUso = 0.0;
	double ProssimoControllo = 0.0;
	double InizioRichieste = 0.0;
	int32 RichiesteFatte = 0;
	int32 NumeroCambiamenti = 0;
};

namespace ValdorsoZainoSchermo
{
	/** Vero se su questo PC lo zaino è aperto. */
	VALDORSO_API bool Aperto(const APlayerController* Controllore);

	/** Apre lo zaino (se il colono c'è); falso se non si può. */
	VALDORSO_API bool Apri(APlayerController* Controllore);

	/** Lo chiude e torna al gioco. */
	VALDORSO_API void Chiudi(APlayerController* Controllore);

	/** Il tasto I: apre o chiude. */
	VALDORSO_API void Alterna(APlayerController* Controllore);
}
