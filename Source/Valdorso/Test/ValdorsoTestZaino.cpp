// Valdorso - Test automatici dello zaino e dei bagnati (v0.1.4, seconda parte, 08/11): il catalogo degli oggetti,
// le regole dello zaino (aggiungere, impilare, spostare, il peso, la barra), quello che il colono porta dall'arrivo,
// il salvataggio nel file del personaggio, i doni dei PNG, bagnati e asciutti; (08/11) i falò e le cose da raccogliere.
// Scritto da Claude il 08/11/2026. Si avviano come gli altri (Tools\Test Valdorso.cmd, filtro "Valdorso.Zaino").

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ValdorsoArchivista.h"
#include "ValdorsoBagnato.h"
#include "ValdorsoClima.h"
#include "ValdorsoFalo.h"
#include "ValdorsoGildaDati.h"
#include "ValdorsoRaccolta.h"
#include "ValdorsoTaccuinoDati.h"
#include "ValdorsoOggetti.h"
#include "ValdorsoRegistro.h"
#include "ValdorsoTessera.h"
#include "ValdorsoMilizia.h"
#include "ValdorsoZainoDati.h"
#include "ValdorsoArti.h"
#include "ValdorsoLoggia.h"
#include "ValdorsoPosta.h"
#include "ValdorsoCase.h"
#include "ValdorsoArredi.h"
#include "ValdorsoMonete.h"
#include "ValdorsoControlli.h"
#include "ValdorsoBotteghe.h"
#include "ValdorsoQualita.h"
#include "JsonObjectConverter.h"

namespace ValdorsoTestZaino
{
	constexpr EAutomationTestFlags Bandiere = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	FValdorsoZaino Vuoto()
	{
		FValdorsoZaino Zaino;
		ValdorsoZaino::Sistema(Zaino);
		return Zaino;
	}
}

// Il catalogo: ogni oggetto ha un nome, una descrizione, un peso sensato, una pila e un disegno; niente doppioni.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoCatalogo, "Valdorso.Zaino.Catalogo", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoCatalogo::RunTest(const FString& Parameters)
{
	TSet<FName> Visti;
	for (const FValdorsoTipoOggetto& Tipo : ValdorsoOggetti::Catalogo())
	{
		const FString Nome = Tipo.Id.ToString();
		TestFalse(FString::Printf(TEXT("%s: un Id"), *Nome), Tipo.Id.IsNone());
		TestFalse(FString::Printf(TEXT("%s: non doppio"), *Nome), Visti.Contains(Tipo.Id));
		Visti.Add(Tipo.Id);
		TestTrue(FString::Printf(TEXT("%s: un nome"), *Nome), FCString::Strlen(Tipo.Nome) > 0);
		TestTrue(FString::Printf(TEXT("%s: una descrizione"), *Nome), FCString::Strlen(Tipo.Descrizione) > 10);
		TestTrue(FString::Printf(TEXT("%s: un peso sensato"), *Nome), Tipo.Peso > 0.f && Tipo.Peso < 20.f);
		TestTrue(FString::Printf(TEXT("%s: una pila"), *Nome), Tipo.Pila >= 1 && Tipo.Pila <= 99);
		TestTrue(FString::Printf(TEXT("%s: un disegno"), *Nome), ValdorsoOggetti::Disegno(Tipo.Id).Num() > 0);
		for (const TArray<FVector2D>& Linea : ValdorsoOggetti::Disegno(Tipo.Id))
		{
			TestTrue(FString::Printf(TEXT("%s: ogni linea ha due punti"), *Nome), Linea.Num() >= 2);
			for (const FVector2D& P : Linea)
			{
				TestTrue(FString::Printf(TEXT("%s: il disegno sta nel riquadro"), *Nome), FMath::Abs(P.X) <= 1.001 && FMath::Abs(P.Y) <= 1.001);
			}
		}
		if (Tipo.Uso == EValdorsoUso::Leggi)
		{
			TestTrue(FString::Printf(TEXT("%s: c'è qualcosa da leggere"), *Nome), FCString::Strlen(Tipo.Lettura) > 0);
		}
		if (Tipo.Uso == EValdorsoUso::Bevi)
		{
			TestTrue(FString::Printf(TEXT("%s: ha dei sorsi"), *Nome), Tipo.Cariche > 0);
		}
	}
	TestNull(TEXT("un oggetto che non c'è"), ValdorsoOggetti::Trova(TEXT("NessunOggetto")));
	TestEqual(TEXT("niente disegno per chi non c'è"), ValdorsoOggetti::Disegno(TEXT("NessunOggetto")).Num(), 0);
	TestTrue(TEXT("la moneta ha un disegno"), ValdorsoOggetti::DisegnoMoneta().Num() > 0);
	TestEqual(TEXT("il peso all'italiana"), ValdorsoOggetti::TestoPeso(2.45f), FString(TEXT("2,5 kg")));
	return true;
}

// Ogni risposta del Registro che porta un oggetto ha il suo oggetto nel catalogo (mestieri e ricordi).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoRegistro, "Valdorso.Zaino.Registro", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoRegistro::RunTest(const FString& Parameters)
{
	for (const FValdorsoVoceRegistro& Voce : ValdorsoRegistro::Voci(ValdorsoRegistro::EDomanda::Mestiere))
	{
		const FName Attrezzo = ValdorsoOggetti::AttrezzoDelMestiere(Voce.Chiave);
		TestNotNull(FString::Printf(TEXT("il mestiere %s ha il suo attrezzo"), Voce.Chiave), ValdorsoOggetti::Trova(Attrezzo));
	}
	for (const FValdorsoVoceRegistro& Voce : ValdorsoRegistro::Voci(ValdorsoRegistro::EDomanda::Ricordo))
	{
		const FValdorsoTipoOggetto* Ricordo = ValdorsoOggetti::Trova(ValdorsoOggetti::OggettoDelRicordo(Voce.Chiave));
		if (TestNotNull(FString::Printf(TEXT("il ricordo %s è nel catalogo"), Voce.Chiave), Ricordo))
		{
			TestTrue(FString::Printf(TEXT("il ricordo %s non si getta"), Voce.Chiave), Ricordo->bRicordo);
		}
	}

	// un colono vero: contadino, con l'anello, venuto per un debito
	FValdorsoRegistro Registro;
	Registro.Mestiere = TEXT("contadino");
	Registro.Ricordo = TEXT("anello");
	Registro.Motivo = TEXT("debito");
	FValdorsoZaino Zaino;
	ValdorsoZaino::DaiPartenza(Zaino, &Registro);
	TestTrue(TEXT("partenza data"), Zaino.bPartenzaData);
	TestEqual(TEXT("la tessera"), ValdorsoZaino::Conta(Zaino, TEXT("Tessera")), 1);
	TestEqual(TEXT("tre pani"), ValdorsoZaino::Conta(Zaino, TEXT("Pane_Nero")), 3);
	TestEqual(TEXT("la borraccia"), ValdorsoZaino::Conta(Zaino, TEXT("Borraccia")), 1);
	TestEqual(TEXT("il falcetto del contadino"), ValdorsoZaino::Conta(Zaino, TEXT("Falcetto")), 1);
	TestEqual(TEXT("l'anello"), ValdorsoZaino::Conta(Zaino, TEXT("Ricordo_Anello")), 1);
	TestEqual(TEXT("più Aureus per il debito"), Zaino.Monete, ValdorsoOggetti::MoneteDebito);
	TestEqual(TEXT("il tasto 1 è il pane"), Zaino.Azioni[0], FName(TEXT("Pane_Nero")));
	TestEqual(TEXT("il tasto 2 è la borraccia"), Zaino.Azioni[1], FName(TEXT("Borraccia")));
	const int32 Borraccia = ValdorsoZaino::PostoDi(Zaino, TEXT("Borraccia"));
	if (TestTrue(TEXT("la borraccia ha un posto"), Borraccia != INDEX_NONE))
	{
		TestEqual(TEXT("la borraccia parte piena"), Zaino.Posti[Borraccia].Cariche, ValdorsoOggetti::Trova(TEXT("Borraccia"))->Cariche);
	}
	TestTrue(TEXT("il peso dell'arrivo si porta bene"), ValdorsoOggetti::PuoCorrere(ValdorsoZaino::Peso(Zaino)));

	// un colono qualunque (l'accesso libero): le cose di tutti, gli Aureus di tutti
	FValdorsoZaino Qualunque;
	ValdorsoZaino::DaiPartenza(Qualunque, nullptr);
	TestEqual(TEXT("un colono qualunque: gli Aureus di tutti"), Qualunque.Monete, ValdorsoOggetti::MoneteIniziali);
	TestEqual(TEXT("un colono qualunque: niente ricordo"), ValdorsoZaino::Conta(Qualunque, TEXT("Ricordo_Anello")), 0);
	return true;
}

// Le regole: impilare, riempire, togliere, spostare (nel vuoto, sulla pila, scambiando), gettare, la barra.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoRegole, "Valdorso.Zaino.Regole", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoRegole::RunTest(const FString& Parameters)
{
	using namespace ValdorsoTestZaino;
	FValdorsoZaino Zaino = Vuoto();
	TestEqual(TEXT("24 posti"), Zaino.Posti.Num(), ValdorsoZaino::NumeroPosti);
	TestEqual(TEXT("8 tasti"), Zaino.Azioni.Num(), ValdorsoZaino::NumeroAzioni);
	TestEqual(TEXT("un oggetto che non c'è non entra"), ValdorsoZaino::Aggiungi(Zaino, TEXT("NessunOggetto"), 3), 0);

	// 14 pani: una pila da 10 e una da 4
	TestEqual(TEXT("14 pani entrano"), ValdorsoZaino::Aggiungi(Zaino, TEXT("Pane_Nero"), 14), 14);
	TestEqual(TEXT("prima pila piena"), Zaino.Posti[0].Quantita, 10);
	TestEqual(TEXT("seconda pila"), Zaino.Posti[1].Quantita, 4);
	TestEqual(TEXT("altri 3 vanno sulla seconda"), ValdorsoZaino::Aggiungi(Zaino, TEXT("Pane_Nero"), 3), 3);
	TestEqual(TEXT("seconda pila da 7"), Zaino.Posti[1].Quantita, 7);
	TestEqual(TEXT("17 in tutto"), ValdorsoZaino::Conta(Zaino, TEXT("Pane_Nero")), 17);

	// due borracce non si impilano
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Borraccia"), 2);
	TestEqual(TEXT("due borracce, due posti"), Zaino.Posti[2].Quantita + Zaino.Posti[3].Quantita, 2);
	TestEqual(TEXT("piene"), Zaino.Posti[2].Cariche, 5);

	// togliere
	TestTrue(TEXT("togli un pane"), ValdorsoZaino::Togli(Zaino, 1, 1));
	TestEqual(TEXT("ne restano 6 lì"), Zaino.Posti[1].Quantita, 6);
	TestFalse(TEXT("non se ne tolgono più di quanti ce ne sono"), ValdorsoZaino::Togli(Zaino, 1, 7));
	TestTrue(TEXT("tutti e sei"), ValdorsoZaino::Togli(Zaino, 1, 6));
	TestTrue(TEXT("il posto è libero"), Zaino.Posti[1].Vuoto());

	// spostare: nel vuoto, sulla stessa pila, scambiando
	TestTrue(TEXT("nel posto libero"), ValdorsoZaino::Sposta(Zaino, 0, 10));
	TestTrue(TEXT("il posto di prima è libero"), Zaino.Posti[0].Vuoto());
	TestEqual(TEXT("e i pani sono lì"), Zaino.Posti[10].Quantita, 10);
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Mela"), 1);  // va nel primo posto libero (lo 0)
	TestEqual(TEXT("la mela nel primo posto libero"), Zaino.Posti[0].Id, FName(TEXT("Mela")));
	TestTrue(TEXT("scambio pane e mela"), ValdorsoZaino::Sposta(Zaino, 0, 10));
	TestEqual(TEXT("ora il pane è nello 0"), Zaino.Posti[0].Id, FName(TEXT("Pane_Nero")));
	TestEqual(TEXT("e la mela nel 10"), Zaino.Posti[10].Id, FName(TEXT("Mela")));
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Mela"), 15);  // 9 sulla pila del 10, poi 6 nel primo posto libero (l'1)
	TestEqual(TEXT("la pila del 10 è piena"), Zaino.Posti[10].Quantita, 10);
	TestEqual(TEXT("le altre nel primo posto libero"), Zaino.Posti[1].Quantita, 6);
	TestFalse(TEXT("su una pila piena non cambia niente"), ValdorsoZaino::Sposta(Zaino, 1, 10));
	ValdorsoZaino::Togli(Zaino, 10, 4);
	TestTrue(TEXT("con posto, si unisce"), ValdorsoZaino::Sposta(Zaino, 1, 10));
	TestEqual(TEXT("10 nel 10"), Zaino.Posti[10].Quantita, 10);
	TestEqual(TEXT("e il resto resta nell'1"), Zaino.Posti[1].Quantita, 2);
	TestFalse(TEXT("un posto vuoto non si sposta"), ValdorsoZaino::Sposta(Zaino, 20, 21));
	TestFalse(TEXT("fuori dalla griglia no"), ValdorsoZaino::Sposta(Zaino, 0, 99));

	// gettare: i ricordi no
	const int32 Anello = ValdorsoZaino::Aggiungi(Zaino, TEXT("Ricordo_Anello"), 1) == 1 ? ValdorsoZaino::PostoDi(Zaino, TEXT("Ricordo_Anello")) : INDEX_NONE;
	TestFalse(TEXT("l'anello non si getta"), ValdorsoZaino::SiPuoGettare(Zaino, Anello));
	TestTrue(TEXT("il pane sì"), ValdorsoZaino::SiPuoGettare(Zaino, 0));

	// la barra: solo quello che si usa, e un oggetto in un tasto solo
	TestFalse(TEXT("l'anello non va nella barra"), ValdorsoZaino::Assegna(Zaino, 0, TEXT("Ricordo_Anello")));
	TestTrue(TEXT("il pane nel tasto 3"), ValdorsoZaino::Assegna(Zaino, 2, TEXT("Pane_Nero")));
	TestTrue(TEXT("il pane nel tasto 5"), ValdorsoZaino::Assegna(Zaino, 4, TEXT("Pane_Nero")));
	TestTrue(TEXT("e il tasto 3 si vuota"), Zaino.Azioni[2].IsNone());
	TestFalse(TEXT("fuori dalla barra no"), ValdorsoZaino::Assegna(Zaino, 8, TEXT("Pane_Nero")));
	TestTrue(TEXT("vuotare un tasto"), ValdorsoZaino::Assegna(Zaino, 4, NAME_None));

	// la borraccia: la barra prende quella con dei sorsi
	Zaino.Posti[2].Cariche = 0;
	TestEqual(TEXT("la borraccia con i sorsi"), ValdorsoZaino::PostoDi(Zaino, TEXT("Borraccia")), 3);
	TestTrue(TEXT("si riempie"), ValdorsoZaino::RiempiBorracce(Zaino));
	TestFalse(TEXT("piene: niente da riempire"), ValdorsoZaino::RiempiBorracce(Zaino));

	// pieno: quello che non entra resta fuori
	FValdorsoZaino Pieno = Vuoto();
	TestEqual(TEXT("24 coltelli entrano"), ValdorsoZaino::Aggiungi(Pieno, TEXT("Coltello"), 30), ValdorsoZaino::NumeroPosti);
	return true;
}

// Il peso: monete e oggetti; oltre 30 kg non si corre, oltre 40 si cammina piano.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoPeso, "Valdorso.Zaino.Peso", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoPeso::RunTest(const FString& Parameters)
{
	using namespace ValdorsoTestZaino;
	FValdorsoZaino Zaino = Vuoto();
	TestEqual(TEXT("vuoto non pesa"), ValdorsoZaino::Peso(Zaino), 0.f);
	Zaino.Monete = 100;
	TestTrue(TEXT("cento Aureus, un chilo"), FMath::IsNearlyEqual(ValdorsoZaino::Peso(Zaino), 1.f, 0.001f));
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Pane_Nero"), 10);
	TestTrue(TEXT("dieci pani, tre chili in più"), FMath::IsNearlyEqual(ValdorsoZaino::Peso(Zaino), 4.f, 0.001f));
	TestTrue(TEXT("si corre"), ValdorsoOggetti::PuoCorrere(25.f));
	TestFalse(TEXT("oltre la portata no"), ValdorsoOggetti::PuoCorrere(31.f));
	TestEqual(TEXT("si cammina normale"), ValdorsoOggetti::FattoreVelocita(35.f), 1.f);
	TestTrue(TEXT("sovraccarichi, piano"), ValdorsoOggetti::FattoreVelocita(41.f) < 1.f);
	return true;
}

// Il file del personaggio: lo zaino si salva e si rilegge uguale; un file di prima (senza zaino) si legge vuoto.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoSalvataggio, "Valdorso.Zaino.Salvataggio", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoSalvataggio::RunTest(const FString& Parameters)
{
	FValdorsoPersonaggio Personaggio;
	Personaggio.Nome = TEXT("Tessa");
	ValdorsoZaino::DaiPartenza(Personaggio.Zaino, nullptr);
	Personaggio.Zaino.Posti[0].Cariche = 0;
	FString Testo;
	TestTrue(TEXT("si scrive"), FJsonObjectConverter::UStructToJsonObjectString(Personaggio, Testo));
	FValdorsoPersonaggio Riletto;
	TestTrue(TEXT("si rilegge"), FJsonObjectConverter::JsonObjectStringToUStruct(Testo, &Riletto, 0, 0));
	ValdorsoZaino::Sistema(Riletto.Zaino);
	TestEqual(TEXT("gli Aureus"), Riletto.Zaino.Monete, Personaggio.Zaino.Monete);
	TestTrue(TEXT("la partenza resta data"), Riletto.Zaino.bPartenzaData);
	TestEqual(TEXT("i posti"), Riletto.Zaino.Posti.Num(), ValdorsoZaino::NumeroPosti);
	for (int32 i = 0; i < ValdorsoZaino::NumeroPosti; ++i)
	{
		TestTrue(FString::Printf(TEXT("il posto %d è uguale"), i), Riletto.Zaino.Posti[i] == Personaggio.Zaino.Posti[i]);
	}
	TestEqual(TEXT("la barra"), Riletto.Zaino.Azioni[0], Personaggio.Zaino.Azioni[0]);

	// un file di prima (del 07/11): niente zaino
	FValdorsoPersonaggio DiPrima;
	TestTrue(TEXT("un file senza zaino si legge"), FJsonObjectConverter::JsonObjectStringToUStruct(
		FString(TEXT("{\"versioneSchema\":2,\"nome\":\"Bruno\"}")), &DiPrima, 0, 0));
	ValdorsoZaino::Sistema(DiPrima.Zaino);
	TestFalse(TEXT("e la partenza non è ancora data"), DiPrima.Zaino.bPartenzaData);
	TestEqual(TEXT("vuoto"), ValdorsoZaino::Peso(DiPrima.Zaino), 0.f);

	// un file ritoccato a mano: via quello che non esiste, quantità nei limiti
	FValdorsoZaino Storto;
	Storto.Posti.SetNum(3);
	Storto.Posti[0].Id = TEXT("Spadone_Inventato");
	Storto.Posti[0].Quantita = 5;
	Storto.Posti[1].Id = TEXT("Pane_Nero");
	Storto.Posti[1].Quantita = 500;
	Storto.Monete = -20;
	Storto.Azioni = { TEXT("Ricordo_Anello"), TEXT("Pane_Nero") };
	ValdorsoZaino::Sistema(Storto);
	TestTrue(TEXT("via quello che non esiste"), Storto.Posti[0].Vuoto());
	TestEqual(TEXT("la pila nei limiti"), Storto.Posti[1].Quantita, 10);
	TestEqual(TEXT("niente debiti di Aureus"), Storto.Monete, 0);
	TestTrue(TEXT("via dalla barra quello che non si usa"), Storto.Azioni[0].IsNone());
	TestEqual(TEXT("il pane resta"), Storto.Azioni[1], FName(TEXT("Pane_Nero")));
	TestEqual(TEXT("la griglia intera"), Storto.Posti.Num(), ValdorsoZaino::NumeroPosti);
	return true;
}

// I doni dei PNG: Bruno alla prima scodella, Nonna Edda a chi le porta rispetto; gli altri segni niente.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoDoni, "Valdorso.Zaino.Doni", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoDoni::RunTest(const FString& Parameters)
{
	FName Oggetto;
	int32 Quanti = 0;
	TestTrue(TEXT("Bruno e la prima scodella"), ValdorsoOggetti::DonoDelSegno(TEXT("Bruno"), TEXT("PrimaScodella"), Oggetto, Quanti));
	TestEqual(TEXT("il pane nero"), Oggetto, FName(TEXT("Pane_Nero")));
	TestTrue(TEXT("Nonna Edda e il rispetto"), ValdorsoOggetti::DonoDelSegno(TEXT("NonnaEdda"), TEXT("DovutoRispetto"), Oggetto, Quanti));
	TestNotNull(TEXT("le erbe sono nel catalogo"), ValdorsoOggetti::Trova(Oggetto));
	TestFalse(TEXT("la moneta offerta alle guardie non porta niente"), ValdorsoOggetti::DonoDelSegno(TEXT("GuardiaOttone"), TEXT("MonetaOfferta"), Oggetto, Quanti));
	TestFalse(TEXT("il segno giusto al PNG sbagliato no"), ValdorsoOggetti::DonoDelSegno(TEXT("Gaspare"), TEXT("PrimaScodella"), Oggetto, Quanti));
	return true;
}

// Bagnati e asciutti: nell'acqua subito fradici, sotto la pioggia piano (con il mantello la metà), sotto un tetto ci si
// asciuga il doppio più svelti.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoBagnato, "Valdorso.Zaino.Bagnato", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoBagnato::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("nell'acqua fradici"), ValdorsoBagnato::Passo(0.f, 0.5f, true, 0.f, false, false), 1.f);
	float Senza = 0.f;
	float Con = 0.f;
	for (int32 i = 0; i < 90; ++i)
	{
		Senza = ValdorsoBagnato::Passo(Senza, 1.f, false, 1.f, false, false);
		Con = ValdorsoBagnato::Passo(Con, 1.f, false, 1.f, false, true);
	}
	TestTrue(TEXT("90 secondi di pioggia fitta: fradici"), Senza >= 0.99f);
	TestTrue(TEXT("con il mantello la metà"), FMath::IsNearlyEqual(Con, 0.5f, 0.02f));
	TestEqual(TEXT("sotto un tetto la pioggia non bagna"), ValdorsoBagnato::Passo(0.f, 10.f, false, 1.f, true, false), 0.f);
	const float Fuori = ValdorsoBagnato::Passo(1.f, 60.f, false, 0.f, false, false);
	const float Dentro = ValdorsoBagnato::Passo(1.f, 60.f, false, 0.f, true, false);
	TestTrue(TEXT("ci si asciuga"), Fuori < 1.f);
	TestTrue(TEXT("sotto un tetto più svelti"), Dentro < Fuori);
	TestTrue(TEXT("bagnati: infreddoliti"), ValdorsoBagnato::Infreddolito(0.5f));
	TestFalse(TEXT("appena umidi no"), ValdorsoBagnato::Infreddolito(0.1f));
	TestEqual(TEXT("mai sotto zero"), ValdorsoBagnato::Passo(0.f, 100.f, false, 0.f, false, false), 0.f);
	return true;
}

// (08/11) Il falò: l'acciarino si usa, servono due fasci di rami (il colono ne porta quattro), la vita del fuoco
// alla fine, e accanto al fuoco ci si asciuga anche sotto la pioggia.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoFalo, "Valdorso.Zaino.Falo", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoFalo::RunTest(const FString& Parameters)
{
	const FValdorsoTipoOggetto* Acciarino = ValdorsoOggetti::Trova(TEXT("Acciarino"));
	if (TestNotNull(TEXT("l'acciarino"), Acciarino))
	{
		TestTrue(TEXT("l'acciarino accende"), Acciarino->Uso == EValdorsoUso::Accendi);
	}
	TestNotNull(TEXT("i rami secchi"), ValdorsoOggetti::Trova(TEXT("Rami_Secchi")));
	FValdorsoZaino Zaino;
	ValdorsoZaino::DaiPartenza(Zaino, nullptr);
	TestEqual(TEXT("quattro fasci di rami all'arrivo"), ValdorsoZaino::Conta(Zaino, TEXT("Rami_Secchi")), 4);
	TestTrue(TEXT("l'acciarino va nella barra"), ValdorsoZaino::DaBarra(TEXT("Acciarino")));

	// togliere da qualunque posto, tutto o niente
	TestTrue(TEXT("due rami per il primo falò"), ValdorsoZaino::TogliOggetto(Zaino, TEXT("Rami_Secchi"), ValdorsoOggetti::RamiPerFalo));
	TestEqual(TEXT("ne restano due"), ValdorsoZaino::Conta(Zaino, TEXT("Rami_Secchi")), 2);
	TestFalse(TEXT("tre non ci sono: non se ne toglie nessuno"), ValdorsoZaino::TogliOggetto(Zaino, TEXT("Rami_Secchi"), 3));
	TestEqual(TEXT("e restano due"), ValdorsoZaino::Conta(Zaino, TEXT("Rami_Secchi")), 2);
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Rami_Secchi"), 15);  // una pila piena e una da 7
	TestTrue(TEXT("da due pile insieme"), ValdorsoZaino::TogliOggetto(Zaino, TEXT("Rami_Secchi"), 12));
	TestEqual(TEXT("ne restano cinque"), ValdorsoZaino::Conta(Zaino, TEXT("Rami_Secchi")), 5);

	// la vita del fuoco: pieno fino all'ultimo mezzo minuto, poi cala, poi spento
	TestEqual(TEXT("appena acceso"), ValdorsoFaloRegole::Vita(ValdorsoFaloRegole::Durata), 1.f);
	TestEqual(TEXT("a un minuto dalla fine"), ValdorsoFaloRegole::Vita(60.f), 1.f);
	TestTrue(TEXT("a metà dello spegnimento"), FMath::IsNearlyEqual(ValdorsoFaloRegole::Vita(ValdorsoFaloRegole::Spegnimento * 0.5f), 0.5f, 0.01f));
	TestEqual(TEXT("spento"), ValdorsoFaloRegole::Vita(0.f), 0.f);
	TestEqual(TEXT("spento da un pezzo"), ValdorsoFaloRegole::Vita(-20.f), 0.f);

	// al fuoco ci si asciuga in mezzo minuto, anche sotto la pioggia; nell'acqua no
	TestTrue(TEXT("al fuoco, sotto la pioggia, ci si asciuga"), ValdorsoBagnato::Passo(1.f, 10.f, false, 1.f, false, false, true) < 1.f);
	TestEqual(TEXT("mezzo minuto al fuoco: asciutti"), ValdorsoBagnato::Passo(1.f, ValdorsoBagnato::SecondiAsciugaFuoco, false, 0.f, false, false, true), 0.f);
	TestEqual(TEXT("nell'acqua il fuoco non asciuga"), ValdorsoBagnato::Passo(0.f, 1.f, true, 0.f, false, false, true), 1.f);
	return true;
}

// (08/11) Le cose da raccogliere: sempre gli stessi posti, nei luoghi giusti, lontani tra loro, oggetti veri.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoRaccolta, "Valdorso.Zaino.Raccolta", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoRaccolta::RunTest(const FString& Parameters)
{
	const TArray<FValdorsoPuntoRaccolta>& Punti = ValdorsoRaccolta::Punti();
	// (10/11) con le cozze del lago una settantina; (11/11, v0.1.9) con alberi secchi, massi e ferro un centinaio
	TestTrue(TEXT("un centinaio di posti"), Punti.Num() >= 90 && Punti.Num() <= 130);
	TestEqual(TEXT("sempre gli stessi"), ValdorsoRaccolta::Punti().Num(), Punti.Num());
	int32 Rami = 0;
	int32 Erbe = 0;
	int32 Cozze = 0;
	for (int32 i = 0; i < Punti.Num(); ++i)
	{
		const FValdorsoPuntoRaccolta& Punto = Punti[i];
		if (Punto.Oggetto == FName(TEXT("Cozze")))
		{
			++Cozze;
			TestTrue(FString::Printf(TEXT("posto %d: le cozze stanno sul fondale"), i), Punto.bFondale);
		}
		TestNotNull(FString::Printf(TEXT("posto %d: un oggetto vero"), i), ValdorsoOggetti::Trova(Punto.Oggetto));
		TestTrue(FString::Printf(TEXT("posto %d: se ne prende almeno uno"), i), Punto.Quantita >= 1);
		TestTrue(FString::Printf(TEXT("posto %d: ricresce"), i), Punto.Ricrescita >= 60.f);
		Rami += Punto.Oggetto == FName(TEXT("Rami_Secchi")) ? 1 : 0;
		Erbe += Punto.Oggetto == FName(TEXT("Erbe_Palude")) ? 1 : 0;
		// dentro un luogo della valle
		bool bInUnLuogo = false;
		for (const FValdorsoLuogo& Luogo : ValdorsoLuoghi::Tutti())
		{
			bInUnLuogo |= FVector::Dist2D(Luogo.Posizione, Punto.Posizione) <= Luogo.Raggio;
		}
		TestTrue(FString::Printf(TEXT("posto %d: in un luogo della valle"), i), bInUnLuogo);
		for (int32 k = i + 1; k < Punti.Num(); ++k)
		{
			if (FVector::Dist2D(Punti[k].Posizione, Punto.Posizione) < ValdorsoRaccolta::DistanzaMinima)
			{
				AddError(FString::Printf(TEXT("i posti %d e %d sono troppo vicini"), i, k));
			}
		}
	}
	TestTrue(TEXT("ci sono rami per i falò"), Rami >= 10);
	TestTrue(TEXT("ci sono le erbe della palude"), Erbe >= 5);
	TestTrue(TEXT("ci sono le cozze del lago"), Cozze >= 15);
	return true;
}

// (08/11) La mappa della valle: nella partenza; chi era già arrivato la riceve una volta sola con Aggiorna.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoMappa, "Valdorso.Zaino.Mappa", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoMappa::RunTest(const FString& Parameters)
{
	FValdorsoZaino Nuovo;
	ValdorsoZaino::DaiPartenza(Nuovo, nullptr);
	TestEqual(TEXT("la mappa all'arrivo"), ValdorsoZaino::Conta(Nuovo, TEXT("Mappa_Valle")), 1);
	TestEqual(TEXT("la partenza segna tutti gli aggiornamenti"), Nuovo.Aggiornamenti, ValdorsoZaino::UltimoAggiornamento);
	TestFalse(TEXT("niente da aggiornare"), ValdorsoZaino::Aggiorna(Nuovo));

	// un colono arrivato prima (partenza data, senza mappa)
	FValdorsoZaino DiPrima;
	ValdorsoZaino::Sistema(DiPrima);
	DiPrima.bPartenzaData = true;
	ValdorsoZaino::Aggiungi(DiPrima, TEXT("Pane_Nero"), 2);
	TestTrue(TEXT("riceve la mappa"), ValdorsoZaino::Aggiorna(DiPrima));
	TestEqual(TEXT("una"), ValdorsoZaino::Conta(DiPrima, TEXT("Mappa_Valle")), 1);
	TestFalse(TEXT("una volta sola"), ValdorsoZaino::Aggiorna(DiPrima));
	TestEqual(TEXT("sempre una"), ValdorsoZaino::Conta(DiPrima, TEXT("Mappa_Valle")), 1);

	// chi non è ancora arrivato non riceve niente (prima la partenza)
	FValdorsoZaino MaiArrivato;
	ValdorsoZaino::Sistema(MaiArrivato);
	TestFalse(TEXT("prima la partenza"), ValdorsoZaino::Aggiorna(MaiArrivato));
	return true;
}

// (09/11) Il caldo e il freddo: la stagione, l'ora, la quota e il tempo fanno l'aria; bagnati si sente più freddo, il
// mantello, il tetto e il fuoco riparano; le soglie, i freni della stamina e le ore canoniche.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestClima, "Valdorso.Clima.Temperatura", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestClima::RunTest(const FString& Parameters)
{
	using namespace ValdorsoClima;
	const float Piazza = 5500.f;
	TestTrue(TEXT("l'estate è più calda dell'inverno"), Aria(12.f, TEXT("estate"), Piazza, 0.f, 0.f, 0.f) > Aria(12.f, TEXT("inverno"), Piazza, 0.f, 0.f, 0.f) + 10.f);
	TestTrue(TEXT("alle tre del pomeriggio più caldo che all'alba"), Aria(15.f, TEXT("autunno"), Piazza, 0.f, 0.f, 0.f) > Aria(5.f, TEXT("autunno"), Piazza, 0.f, 0.f, 0.f) + 8.f);
	TestTrue(TEXT("le nuvole appiattiscono il giorno"),
		Aria(15.f, TEXT("autunno"), Piazza, 1.f, 0.f, 0.f) - Aria(5.f, TEXT("autunno"), Piazza, 1.f, 0.f, 0.f)
		< Aria(15.f, TEXT("autunno"), Piazza, 0.f, 0.f, 0.f) - Aria(5.f, TEXT("autunno"), Piazza, 0.f, 0.f, 0.f));
	TestTrue(TEXT("in alto più freddo"), Aria(12.f, TEXT("autunno"), 18000.f, 0.f, 0.f, 0.f) < Aria(12.f, TEXT("autunno"), Piazza, 0.f, 0.f, 0.f) - 1.f);
	TestTrue(TEXT("la pioggia rinfresca"), Aria(12.f, TEXT("estate"), Piazza, 0.f, 1.f, 0.f) < Aria(12.f, TEXT("estate"), Piazza, 0.f, 0.f, 0.f));

	const float Fuori = 6.f;
	TestTrue(TEXT("bagnati più freddo"), Percepita(Fuori, 1.f, false, 10.f, false, false, false) < Fuori - 5.f);
	TestTrue(TEXT("il mantello ripara"), Percepita(Fuori, 0.f, false, 10.f, true, false, false) > Fuori);
	TestEqual(TEXT("il mantello non scalda d'estate"), Percepita(28.f, 0.f, false, 10.f, true, false, false), 28.f);
	TestTrue(TEXT("al fuoco si sta caldi"), Percepita(-5.f, 1.f, false, 10.f, false, false, true) >= 18.f);
	TestTrue(TEXT("ma non si arrostisce"), Percepita(25.f, 0.f, false, 10.f, false, false, true) <= 26.f);
	TestEqual(TEXT("nell'acqua conta l'acqua"), Percepita(30.f, 1.f, true, 4.f, true, true, true), 2.f);

	TestTrue(TEXT("sotto zero: gelo"), Sensazione(-1.f) == EValdorsoSensazione::Gelo);
	TestTrue(TEXT("5 gradi: freddo"), Sensazione(5.f) == EValdorsoSensazione::Freddo);
	TestTrue(TEXT("20 gradi: mite"), Sensazione(20.f) == EValdorsoSensazione::Mite);
	TestTrue(TEXT("35 gradi: afa"), Sensazione(35.f) == EValdorsoSensazione::Afa);
	TestEqual(TEXT("mite: nessun freno"), FrenoTemperatura(20.f), 0.f);
	TestTrue(TEXT("il gelo frena più del freddo"), FrenoTemperatura(-3.f) > FrenoTemperatura(4.f));
	TestEqual(TEXT("bagnati e gelati: al massimo tre quarti"), FrenoTotale(0.5f, 0.5f), 0.75f);

	TestEqual(TEXT("le 18:40"), OraEMinuti(18.f + 40.f / 60.f + 0.001f), FString(TEXT("18:40")));
	TestEqual(TEXT("lo zero davanti"), OraEMinuti(7.0834f), FString(TEXT("07:05")));
	TestEqual(TEXT("vespro"), OraCanonica(19.f).ToString(), FString(TEXT("Vespro")));
	TestEqual(TEXT("mattutino"), OraCanonica(1.f).ToString(), FString(TEXT("Mattutino")));
	TestEqual(TEXT("compieta"), OraCanonica(23.9f).ToString(), FString(TEXT("Compieta")));
	return true;
}

// (09/11) La tessera del colono: il numero è sempre lo stesso per lo stesso personaggio, la tessera nuova ha qualifica,
// rilascio e il timbro della capitana; Sistema rilascia quella che manca e accorcia quella troppo lunga; Vista legge il
// Registro (la fede corta) e si salva nel file del personaggio.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestTessera, "Valdorso.Tessera.Regole", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestTessera::RunTest(const FString& Parameters)
{
	const FString Numero = ValdorsoTessera::Numero(TEXT("personaggio-1"));
	TestEqual(TEXT("sempre lo stesso numero"), ValdorsoTessera::Numero(TEXT("personaggio-1")), Numero);
	TestEqual(TEXT("maiuscole o minuscole, uguale"), ValdorsoTessera::Numero(TEXT("PERSONAGGIO-1")), Numero);
	TestNotEqual(TEXT("un altro personaggio, un altro numero"), ValdorsoTessera::Numero(TEXT("personaggio-2")), Numero);
	TestEqual(TEXT("lungo come VO-312-XXXX"), Numero.Len(), 11);
	TestTrue(TEXT("comincia con VO-312-"), Numero.StartsWith(TEXT("VO-312-")));
	for (int32 i = 7; i < Numero.Len(); ++i)
	{
		TestTrue(TEXT("niente 0, O, 1 o I"), Numero[i] != TEXT('0') && Numero[i] != TEXT('O') && Numero[i] != TEXT('1') && Numero[i] != TEXT('I'));
	}

	const FValdorsoTessera Nuova = ValdorsoTessera::Nuova(TEXT("personaggio-1"));
	TestEqual(TEXT("la nuova ha il numero"), Nuova.Numero, Numero);
	TestFalse(TEXT("la qualifica"), Nuova.Qualifica.IsEmpty());
	TestFalse(TEXT("il rilascio"), Nuova.Rilascio.IsEmpty());
	TestEqual(TEXT("il timbro della capitana"), Nuova.Timbri.Num(), 1);

	// un file senza tessera (un personaggio di prima): Sistema la rilascia
	FValdorsoTessera DiPrima;
	ValdorsoTessera::Sistema(DiPrima, TEXT("personaggio-1"));
	TestEqual(TEXT("rilasciata"), DiPrima.Numero, Numero);

	// un file rovinato: tutto troppo lungo e troppi timbri
	FValdorsoTessera Rovinata = Nuova;
	Rovinata.Qualifica = FString::ChrN(500, TEXT('a'));
	for (int32 i = 0; i < 40; ++i)
	{
		Rovinata.Timbri.Add(FString::ChrN(300, TEXT('t')));
		Rovinata.Note.Add(TEXT("nota"));
	}
	ValdorsoTessera::Sistema(Rovinata, TEXT("personaggio-1"));
	TestEqual(TEXT("qualifica accorciata"), Rovinata.Qualifica.Len(), ValdorsoTessera::MassimaLunghezza);
	TestEqual(TEXT("timbri al massimo"), Rovinata.Timbri.Num(), ValdorsoTessera::MassimoTimbri);
	TestEqual(TEXT("note al massimo"), Rovinata.Note.Num(), ValdorsoTessera::MassimoNote);
	TestEqual(TEXT("il primo timbro resta"), Rovinata.Timbri[0], Nuova.Timbri[0]);
	for (const FString& Timbro : Rovinata.Timbri)
	{
		TestTrue(TEXT("timbro accorciato"), Timbro.Len() <= ValdorsoTessera::MassimaLunghezza);
	}
	FValdorsoTessera SenzaQualifica = Nuova;
	SenzaQualifica.Qualifica.Reset();
	ValdorsoTessera::Sistema(SenzaQualifica, TEXT("personaggio-1"));
	TestFalse(TEXT("la qualifica torna"), SenzaQualifica.Qualifica.IsEmpty());

	// quello che si vede: dal Registro
	FValdorsoRegistro Registro;
	Registro.Sesso = TEXT("donna");
	Registro.Eta = 27;
	Registro.Fede = TEXT("nereia");
	Registro.Mestiere = TEXT("contadino");
	Registro.Firma = TEXT("@");
	const FValdorsoTesseraVista Vista = ValdorsoTessera::Vista(TEXT("Mara"), &Registro, Nuova);
	TestEqual(TEXT("il nome"), Vista.Nome, FString(TEXT("Mara")));
	TestEqual(TEXT("l'età"), Vista.Eta, 27);
	TestEqual(TEXT("la fede corta"), Vista.Fede, FString(TEXT("Nereia")));
	TestFalse(TEXT("il mestiere"), Vista.Mestiere.IsEmpty());
	TestEqual(TEXT("la firma"), Vista.Firma, FString(TEXT("@")));
	TestEqual(TEXT("il numero"), Vista.Tessera.Numero, Numero);
	const FValdorsoTesseraVista SenzaRegistro = ValdorsoTessera::Vista(TEXT("Prova"), nullptr, Nuova);
	TestEqual(TEXT("senza Registro: solo nome e tessera"), SenzaRegistro.Eta, 0);

	// la tessera si salva nel file del personaggio e torna uguale
	FValdorsoPersonaggio Personaggio;
	Personaggio.Tessera = Rovinata;
	FString Testo;
	TestTrue(TEXT("si scrive"), FJsonObjectConverter::UStructToJsonObjectString(Personaggio, Testo));
	FValdorsoPersonaggio Letto;
	TestTrue(TEXT("si legge"), FJsonObjectConverter::JsonObjectStringToUStruct(Testo, &Letto, 0, 0));
	TestEqual(TEXT("il numero torna"), Letto.Tessera.Numero, Numero);
	TestEqual(TEXT("i timbri tornano"), Letto.Tessera.Timbri.Num(), ValdorsoTessera::MassimoTimbri);
	return true;
}

// (08/12, v0.2.9 voce 5) Le armature: quindici pezzi (tre corredi di cinque), ognuno al suo posto; si indossano e si
// tolgono; un posto, un pezzo; la protezione e l'ingombro si sommano; lasciato il pezzo, non e' piu' addosso.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestArmature, "Valdorso.Zaino.Armature", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestArmature::RunTest(const FString& Parameters)
{
	int32 Pezzi = 0;
	for (const TCHAR* Corredo : { TEXT("Cuoio"), TEXT("Maglia"), TEXT("Piastre") })
	{
		float Protezione = 0.f;
		for (const TCHAR* Pezzo : { TEXT("Elmo"), TEXT("Pettorale"), TEXT("Spallacci"), TEXT("Bracciali"), TEXT("Schinieri") })
		{
			const FString Id = FString::Printf(TEXT("%s_%s"), Pezzo, Corredo);
			const FValdorsoTipoOggetto* Tipo = ValdorsoOggetti::Trova(FName(*Id));
			if (TestNotNull(*Id, Tipo))
			{
				++Pezzi;
				TestTrue(FString::Printf(TEXT("%s: si indossa, al suo posto"), *Id), Tipo->Uso == EValdorsoUso::Indossa && Tipo->PostoArmatura >= 1 && Tipo->PostoArmatura <= ValdorsoZaino::PostiArmatura);
				TestTrue(FString::Printf(TEXT("%s: ferma qualcosa"), *Id), Tipo->Protezione > 0.f);
				Protezione += Tipo->Protezione;
			}
		}
		TestTrue(FString::Printf(TEXT("il corredo di %s intero sta sotto il massimo"), Corredo), Protezione > 0.1f && Protezione <= ValdorsoZaino::ProtezioneMassima);
	}
	TestEqual(TEXT("quindici pezzi"), Pezzi, 15);
	FValdorsoZaino Zaino;
	ValdorsoZaino::Sistema(Zaino);
	TestEqual(TEXT("senza armatura niente protezione"), ValdorsoZaino::Protezione(Zaino), 0.f);
	TestFalse(TEXT("un pezzo che non si ha non si indossa"), ValdorsoZaino::Indossa(Zaino, TEXT("Elmo_Cuoio")));
	TestFalse(TEXT("una mela non si indossa"), ValdorsoZaino::Indossa(Zaino, TEXT("Mela")));
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Elmo_Cuoio"), 1, -1);
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Elmo_Piastre"), 1, -1);
	ValdorsoZaino::Aggiungi(Zaino, TEXT("Pettorale_Maglia"), 1, -1);
	TestTrue(TEXT("l'elmo di cuoio in testa"), ValdorsoZaino::Indossa(Zaino, TEXT("Elmo_Cuoio")));
	TestEqual(TEXT("e' addosso"), ValdorsoZaino::Indossato(Zaino, 1), FName(TEXT("Elmo_Cuoio")));
	const float SoloElmo = ValdorsoZaino::Protezione(Zaino);
	TestTrue(TEXT("ferma un poco"), SoloElmo > 0.f);
	TestTrue(TEXT("l'elmo di piastre prende il suo posto"), ValdorsoZaino::Indossa(Zaino, TEXT("Elmo_Piastre")));
	TestEqual(TEXT("in testa ce n'e' uno solo"), ValdorsoZaino::Indossato(Zaino, 1), FName(TEXT("Elmo_Piastre")));
	TestTrue(TEXT("e ferma di piu'"), ValdorsoZaino::Protezione(Zaino) > SoloElmo);
	const float Elmo = ValdorsoZaino::Protezione(Zaino);
	TestTrue(TEXT("il pettorale di maglia"), ValdorsoZaino::Indossa(Zaino, TEXT("Pettorale_Maglia")));
	TestTrue(TEXT("i pezzi si sommano"), ValdorsoZaino::Protezione(Zaino) > Elmo);
	TestTrue(TEXT("e pesano"), ValdorsoZaino::Ingombro(Zaino) > 0.f && ValdorsoZaino::Ingombro(Zaino) <= ValdorsoZaino::IngombroMassimo);
	TestFalse(TEXT("di nuovo: si toglie"), ValdorsoZaino::Indossa(Zaino, TEXT("Pettorale_Maglia")));
	TestTrue(TEXT("torna come prima"), FMath::IsNearlyEqual(ValdorsoZaino::Protezione(Zaino), Elmo));
	// lasciato l'elmo, non e' piu' addosso
	ValdorsoZaino::TogliOggetto(Zaino, TEXT("Elmo_Piastre"), 1);
	ValdorsoZaino::SistemaMani(Zaino);
	TestTrue(TEXT("lasciato l'elmo, la testa e' nuda"), ValdorsoZaino::Indossato(Zaino, 1).IsNone());
	TestEqual(TEXT("e non ferma piu' niente"), ValdorsoZaino::Protezione(Zaino), 0.f);
	return true;
}

// (09/12, v0.2.9 voci 8 e 9) Le Arti: si sale un grado alla volta, con i punti e (da Lavorante) un capolavoro fatto da
// se'; Lavorante in due Arti al massimo, Maestro in una; il marchio dal Lavorante in su; la qualita' segue il grado.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestArti, "Valdorso.Zaino.Arti", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestArti::RunTest(const FString& Parameters)
{
	using A = EValdorsoArte;
	using G = EValdorsoGradoArte;
	EValdorsoArte Arte = A::Cuochi;
	TestTrue(TEXT("la fucina e' dei fabbri"), ValdorsoArti::ArteDelBanco(EValdorsoTipoBanco::Fucina, Arte) && Arte == A::Fabbri);
	TestTrue(TEXT("il banco dell'armaiolo degli armaioli"), ValdorsoArti::ArteDelBanco(EValdorsoTipoBanco::Armaiolo, Arte) && Arte == A::Armaioli);
	TestFalse(TEXT("la locanda non e' ancora di un'Arte aperta"), ValdorsoArti::ArteDelBanco(EValdorsoTipoBanco::Locanda, Arte));
	TestTrue(TEXT("un pettorale e' degli armaioli"), ValdorsoArti::ArteDellOggetto(TEXT("Pettorale_Maglia"), Arte) && Arte == A::Armaioli);
	TestTrue(TEXT("una spada corta dei fabbri"), ValdorsoArti::ArteDellOggetto(TEXT("Spada_Corta"), Arte) && Arte == A::Fabbri);
	TestFalse(TEXT("una mela di nessuno"), ValdorsoArti::ArteDellOggetto(TEXT("Mela"), Arte));
	FValdorsoZaino Zaino;
	ValdorsoZaino::Sistema(Zaino);
	TestTrue(TEXT("si comincia novizi"), ValdorsoArti::Grado(Zaino, A::Fabbri) == G::Novizio);
	TestFalse(TEXT("con 10 punti niente garzone"), ValdorsoArti::Sali(Zaino, A::Fabbri, 10.f, -1));
	TestTrue(TEXT("con 25 si'"), ValdorsoArti::Sali(Zaino, A::Fabbri, 25.f, -1));
	TestTrue(TEXT("garzone dei fabbri"), ValdorsoArti::Grado(Zaino, A::Fabbri) == G::Garzone);
	TestFalse(TEXT("lavorante senza capolavoro no"), ValdorsoArti::Sali(Zaino, A::Fabbri, 60.f, -1));
	TestFalse(TEXT("con un capolavoro comune nemmeno"), ValdorsoArti::Sali(Zaino, A::Fabbri, 60.f, ValdorsoQualita::Comune));
	// il capolavoro: una spada fatta da lui, Buona; quella di un altro non vale, e nemmeno quella di "Franco" per "Fra"
	ValdorsoZaino::AggiungiCon(Zaino, TEXT("Spada_Corta"), 1, ValdorsoQualita::Rara, TEXT("Forgiata da Franco"));
	TestEqual(TEXT("la spada di Franco non e' di Fra"), ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Fabbri, TEXT("Fra")), -1);
	ValdorsoZaino::AggiungiCon(Zaino, TEXT("Spada_Corta"), 1, ValdorsoQualita::Buona, TEXT("Forgiata da Fra"));
	TestEqual(TEXT("la sua, Buona, si'"), ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Fabbri, TEXT("Fra")), static_cast<int32>(ValdorsoQualita::Buona));
	TestEqual(TEXT("ma non vale per gli armaioli"), ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Armaioli, TEXT("Fra")), -1);
	TestTrue(TEXT("lavorante con il capolavoro"), ValdorsoArti::Sali(Zaino, A::Fabbri, 60.f, ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Fabbri, TEXT("Fra"))));
	TestEqual(TEXT("prima il nome"), ValdorsoArti::Marchio(TEXT("Fra"), A::Fabbri, G::Garzone), FString(TEXT("Forgiata da Fra")));
	TestEqual(TEXT("poi il marchio"), ValdorsoArti::Marchio(TEXT("Fra"), A::Fabbri, G::Lavorante), FString(TEXT("Marchio di Fra, lavorante dei fabbri")));
	// una cosa con il marchio vale come capolavoro per il grado dopo
	ValdorsoZaino::AggiungiCon(Zaino, TEXT("Spada_Lunga"), 1, ValdorsoQualita::Rara, ValdorsoArti::Marchio(TEXT("Fra"), A::Fabbri, G::Lavorante));
	TestEqual(TEXT("il capolavoro raro, con il marchio"), ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Fabbri, TEXT("Fra")), static_cast<int32>(ValdorsoQualita::Rara));
	TestFalse(TEXT("maestro con 60 punti no"), ValdorsoArti::Sali(Zaino, A::Fabbri, 60.f, ValdorsoQualita::Rara));
	TestTrue(TEXT("con 80 e il capolavoro raro si'"), ValdorsoArti::Sali(Zaino, A::Fabbri, 80.f, ValdorsoQualita::Rara));
	TestTrue(TEXT("maestro dei fabbri"), ValdorsoArti::Grado(Zaino, A::Fabbri) == G::Maestro);
	TestFalse(TEXT("oltre il maestro non si sale"), ValdorsoArti::Sali(Zaino, A::Fabbri, 100.f, ValdorsoQualita::Epica));
	// contro i tuttologi
	TestTrue(TEXT("garzone degli armaioli"), ValdorsoArti::Sali(Zaino, A::Armaioli, 80.f, -1));
	TestTrue(TEXT("lavorante degli armaioli (il secondo)"), ValdorsoArti::Sali(Zaino, A::Armaioli, 80.f, ValdorsoQualita::Buona));
	TestFalse(TEXT("maestro di due Arti no"), ValdorsoArti::Sali(Zaino, A::Armaioli, 80.f, ValdorsoQualita::Rara));
	TestTrue(TEXT("garzone dei falegnami"), ValdorsoArti::Sali(Zaino, A::Falegnami, 80.f, -1));
	TestFalse(TEXT("lavorante in tre Arti no"), ValdorsoArti::Sali(Zaino, A::Falegnami, 80.f, ValdorsoQualita::Buona));
	TestFalse(TEXT("i cuochi non accolgono ancora"), ValdorsoArti::Sali(Zaino, A::Cuochi, 80.f, ValdorsoQualita::Rara));
	TestTrue(TEXT("lascia i fabbri"), ValdorsoArti::Lascia(Zaino, A::Fabbri));
	TestTrue(TEXT("e torna novizio"), ValdorsoArti::Grado(Zaino, A::Fabbri) == G::Novizio);
	TestFalse(TEXT("due volte non si lascia"), ValdorsoArti::Lascia(Zaino, A::Fabbri));
	TestTrue(TEXT("adesso maestro degli armaioli si'"), ValdorsoArti::Sali(Zaino, A::Armaioli, 80.f, ValdorsoQualita::Rara));
	// la qualita' segue il grado (la tabella del Design)
	TestEqual(TEXT("al novizio di solito esce comune"), ValdorsoArti::QualitaFatta(G::Novizio, 0.f, 0.5f), ValdorsoQualita::Comune);
	TestEqual(TEXT("con molta fortuna una buona"), ValdorsoArti::QualitaFatta(G::Novizio, 0.f, 0.97f), ValdorsoQualita::Buona);
	TestEqual(TEXT("mai una rara"), ValdorsoArti::QualitaFatta(G::Novizio, 0.f, 1.f), ValdorsoQualita::Buona);
	TestEqual(TEXT("al maestro la stessa fortuna da' una buona"), ValdorsoArti::QualitaFatta(G::Maestro, 75.f, 0.5f), ValdorsoQualita::Buona);
	TestEqual(TEXT("e con piu' fortuna una rara"), ValdorsoArti::QualitaFatta(G::Maestro, 75.f, 0.9f), ValdorsoQualita::Rara);
	TestEqual(TEXT("solo al maestro, con la fortuna migliore, un'epica"), ValdorsoArti::QualitaFatta(G::Maestro, 100.f, 0.99f), ValdorsoQualita::Epica);
	TestEqual(TEXT("al lavorante no"), ValdorsoArti::QualitaFatta(G::Lavorante, 100.f, 1.f), ValdorsoQualita::Rara);
	return true;
}

// (12/11, v0.2.0) Il baule del colono: mettere e prendere, le pile, il baule pieno, la tessera, il peso, il salvataggio.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestZainoBaule, "Valdorso.Zaino.Baule", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestZainoBaule::RunTest(const FString& Parameters)
{
	const FName Mela(TEXT("Mela"));
	const FName Borraccia(TEXT("Borraccia"));
	const FName Tessera(TEXT("Tessera"));
	FValdorsoZaino Z;
	ValdorsoZaino::Sistema(Z);
	TestEqual(TEXT("il baule ha i suoi posti"), Z.Baule.Num(), ValdorsoZaino::PostiBaule);
	TestEqual(TEXT("tre mele"), ValdorsoZaino::Aggiungi(Z, Mela, 3), 3);
	ValdorsoZaino::Aggiungi(Z, Borraccia, 1, 2);
	ValdorsoZaino::Aggiungi(Z, Tessera, 1);
	const float PesoPrima = ValdorsoZaino::Peso(Z);
	const int32 PostoMele = ValdorsoZaino::PostoDi(Z, Mela);
	TestTrue(TEXT("le mele vanno nel baule"), ValdorsoZaino::Deposita(Z, PostoMele));
	TestEqual(TEXT("nello zaino non ci sono piu'"), ValdorsoZaino::Conta(Z, Mela), 0);
	TestTrue(TEXT("nel baule non pesano"), ValdorsoZaino::Peso(Z) < PesoPrima);
	TestEqual(TEXT("sono nel baule"), Z.Baule[0].Id, Mela);
	TestEqual(TEXT("tutte e tre"), Z.Baule[0].Quantita, 3);
	// altre due mele si impilano con quelle del baule
	ValdorsoZaino::Aggiungi(Z, Mela, 2);
	TestTrue(TEXT("altre mele"), ValdorsoZaino::Deposita(Z, ValdorsoZaino::PostoDi(Z, Mela)));
	TestEqual(TEXT("sulla stessa pila"), Z.Baule[0].Quantita, 5);
	TestTrue(TEXT("il secondo posto del baule e' libero"), Z.Baule[1].Vuoto());
	// la borraccia tiene i suoi sorsi
	TestTrue(TEXT("la borraccia nel baule"), ValdorsoZaino::Deposita(Z, ValdorsoZaino::PostoDi(Z, Borraccia)));
	TestEqual(TEXT("con i suoi sorsi"), Z.Baule[1].Cariche, 2);
	// la tessera no
	const int32 PostoTessera = ValdorsoZaino::PostoDi(Z, Tessera);
	TestFalse(TEXT("la tessera non si mette"), ValdorsoZaino::SiPuoDepositare(Z, PostoTessera));
	TestFalse(TEXT("la tessera non va nel baule"), ValdorsoZaino::Deposita(Z, PostoTessera));
	TestEqual(TEXT("la tessera resta"), ValdorsoZaino::Conta(Z, Tessera), 1);
	// nemmeno il foglio di un incarico della Gilda (la Gilda lo cerca nello zaino)
	const int32 PostoFoglio = ValdorsoZaino::AggiungiNumerato(Z, ValdorsoGilda::IdFoglio, 7);
	TestTrue(TEXT("c'e' il foglio"), PostoFoglio != INDEX_NONE);
	TestFalse(TEXT("il foglio non va nel baule"), ValdorsoZaino::Deposita(Z, PostoFoglio));
	// riprendere
	TestTrue(TEXT("si riprendono le mele"), ValdorsoZaino::Ritira(Z, 0));
	TestEqual(TEXT("cinque mele nello zaino"), ValdorsoZaino::Conta(Z, Mela), 5);
	TestTrue(TEXT("il posto del baule si libera"), Z.Baule[0].Vuoto());
	TestFalse(TEXT("un posto vuoto non si riprende"), ValdorsoZaino::Ritira(Z, 0));
	TestFalse(TEXT("un posto che non c'e'"), ValdorsoZaino::Ritira(Z, 999));
	TestFalse(TEXT("un posto dello zaino che non c'e'"), ValdorsoZaino::Deposita(Z, -1));
	// il baule pieno: niente si perde
	FValdorsoZaino P;
	ValdorsoZaino::Sistema(P);
	for (FValdorsoPostoZaino& Posto : P.Baule)
	{
		Posto.Id = Borraccia;
		Posto.Quantita = 1;
		Posto.Cariche = 1;
	}
	ValdorsoZaino::Aggiungi(P, Borraccia, 1);
	const int32 PostoB = ValdorsoZaino::PostoDi(P, Borraccia);
	TestFalse(TEXT("nel baule pieno non entra"), ValdorsoZaino::Deposita(P, PostoB));
	TestEqual(TEXT("e resta nello zaino"), ValdorsoZaino::Conta(P, Borraccia), 1);
	// lo zaino pieno: dal baule non si riprende
	FValdorsoZaino Q;
	ValdorsoZaino::Sistema(Q);
	for (FValdorsoPostoZaino& Posto : Q.Posti)
	{
		Posto.Id = Borraccia;
		Posto.Quantita = 1;
	}
	Q.Baule[3].Id = Mela;
	Q.Baule[3].Quantita = 2;
	TestFalse(TEXT("nello zaino pieno non entra"), ValdorsoZaino::Ritira(Q, 3));
	TestEqual(TEXT("e resta nel baule"), Q.Baule[3].Quantita, 2);
	// si salva e si rilegge
	FValdorsoPersonaggio Personaggio;
	Personaggio.Zaino = Z;
	FString Testo;
	TestTrue(TEXT("si scrive"), FJsonObjectConverter::UStructToJsonObjectString(Personaggio, Testo));
	FValdorsoPersonaggio Riletto;
	TestTrue(TEXT("si rilegge"), FJsonObjectConverter::JsonObjectStringToUStruct(Testo, &Riletto, 0, 0));
	ValdorsoZaino::Sistema(Riletto.Zaino);
	TestEqual(TEXT("la borraccia e' ancora nel baule"), Riletto.Zaino.Baule[1].Id, Borraccia);
	// un oggetto che non esiste piu' sparisce dal baule
	Riletto.Zaino.Baule[5].Id = FName(TEXT("NonEsiste"));
	Riletto.Zaino.Baule[5].Quantita = 1;
	ValdorsoZaino::Sistema(Riletto.Zaino);
	TestTrue(TEXT("via quello che non esiste"), Riletto.Zaino.Baule[5].Vuoto());
	return true;
}

// (10/12, v0.2.9 voce 8) Il Libro delle Arti: una riga per Arte con il grado, i punti e il perche'; chi puo' salire ha il
// perche' vuoto; le Arti chiuse non accolgono; il marchio arriva dal Lavorante; la bacheca ha le regole.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestLibroArti, "Valdorso.Zaino.Libro", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestLibroArti::RunTest(const FString& Parameters)
{
	using A = EValdorsoArte;
	FValdorsoZaino Zaino = ValdorsoTestZaino::Vuoto();
	float PuntiFabbri = 30.f;
	auto Punti = [&PuntiFabbri](EValdorsoArte Arte) { return Arte == EValdorsoArte::Fabbri ? PuntiFabbri : 0.f; };
	FValdorsoLibroVista Libro = ValdorsoLoggia::Vista(Zaino, TEXT("Fra"), Punti);
	TestEqual(TEXT("una riga per Arte"), Libro.Righe.Num(), ValdorsoArti::NumeroArti);
	TestEqual(TEXT("il nome per il marchio"), Libro.Nome, FString(TEXT("Fra")));
	const FValdorsoRigaArte& Fabbri = Libro.Righe[static_cast<int32>(A::Fabbri)];
	TestEqual(TEXT("si comincia novizi"), Fabbri.Grado, static_cast<uint8>(EValdorsoGradoArte::Novizio));
	TestTrue(TEXT("i fabbri accolgono"), Fabbri.bAperta);
	TestEqual(TEXT("con i suoi punti"), Fabbri.Punti, 30);
	TestTrue(TEXT("con 30 punti puo' diventare garzone"), Fabbri.Perche.IsEmpty());
	TestFalse(TEXT("negli armaioli, a 0 punti, no"), Libro.Righe[static_cast<int32>(A::Armaioli)].Perche.IsEmpty());
	TestFalse(TEXT("i conciatori non accolgono ancora"), Libro.Righe[static_cast<int32>(A::Conciatori)].bAperta);
	TestFalse(TEXT("e dicono perche'"), Libro.Righe[static_cast<int32>(A::Conciatori)].Perche.IsEmpty());
	TestTrue(TEXT("niente marchio da novizio"), ValdorsoLoggia::MarchioDi(Zaino, TEXT("Fra")).IsEmpty());
	// garzone: per il lavorante servono 50 punti e il capolavoro
	TestTrue(TEXT("sale a garzone"), ValdorsoArti::Sali(Zaino, A::Fabbri, PuntiFabbri, -1));
	Libro = ValdorsoLoggia::Vista(Zaino, TEXT("Fra"), Punti);
	TestEqual(TEXT("il Libro lo scrive garzone"), Libro.Righe[static_cast<int32>(A::Fabbri)].Grado, static_cast<uint8>(EValdorsoGradoArte::Garzone));
	TestFalse(TEXT("con 30 punti lavorante no"), Libro.Righe[static_cast<int32>(A::Fabbri)].Perche.IsEmpty());
	PuntiFabbri = 55.f;
	Libro = ValdorsoLoggia::Vista(Zaino, TEXT("Fra"), Punti);
	TestFalse(TEXT("con 55 punti ma senza capolavoro nemmeno"), Libro.Righe[static_cast<int32>(A::Fabbri)].Perche.IsEmpty());
	ValdorsoZaino::AggiungiCon(Zaino, TEXT("Spada_Corta"), 1, ValdorsoQualita::Buona, TEXT("Forgiata da Fra"));
	Libro = ValdorsoLoggia::Vista(Zaino, TEXT("Fra"), Punti);
	TestTrue(TEXT("con la spada buona fatta da lui si'"), Libro.Righe[static_cast<int32>(A::Fabbri)].Perche.IsEmpty());
	TestTrue(TEXT("il Libro di un altro non vede il suo capolavoro"), !ValdorsoLoggia::Vista(Zaino, TEXT("Franco"), Punti).Righe[static_cast<int32>(A::Fabbri)].Perche.IsEmpty());
	TestTrue(TEXT("sale a lavorante"), ValdorsoArti::Sali(Zaino, A::Fabbri, PuntiFabbri, ValdorsoArti::CapolavoroNelloZaino(Zaino, A::Fabbri, TEXT("Fra"))));
	TestEqual(TEXT("il marchio nel registro"), ValdorsoLoggia::MarchioDi(Zaino, TEXT("Fra")), FString(TEXT("Marchio di Fra, lavorante dei fabbri")));
	// la bacheca e gli inviti
	TestTrue(TEXT("la bacheca ha le regole"), ValdorsoLoggia::Regole().Num() >= 5);
	TestFalse(TEXT("l'invito del Libro"), ValdorsoLoggia::Invito(EValdorsoPostoLoggia::Libro).IsEmpty());
	TestFalse(TEXT("l'invito del registro"), ValdorsoLoggia::Invito(EValdorsoPostoLoggia::Registro).IsEmpty());
	return true;
}

// (17/12, v0.2.9 voce 10) A bottega da un maestro: le regole (ValdorsoArti.h) e il registro delle botteghe (ValdorsoLoggia.h)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestBottegaMaestro, "Valdorso.Zaino.Bottega", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestBottegaMaestro::RunTest(const FString& Parameters)
{
	using A = EValdorsoArte;
	using G = EValdorsoGradoArte;
	// le regole
	TestTrue(TEXT("un maestro prende un novizio"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Novizio, A::Fabbri, 0, false, false).IsEmpty());
	TestTrue(TEXT("e un garzone"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Garzone, A::Fabbri, 2, false, false).IsEmpty());
	TestFalse(TEXT("un lavorante no: ha imparato"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Lavorante, A::Fabbri, 0, false, false).IsEmpty());
	TestFalse(TEXT("chi non e' maestro no"), ValdorsoArti::PercheNoBottega(G::Lavorante, G::Novizio, A::Fabbri, 0, false, false).IsEmpty());
	TestFalse(TEXT("in un'Arte chiusa no"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Novizio, A::Cuochi, 0, false, false).IsEmpty());
	TestFalse(TEXT("con tre allievi no"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Novizio, A::Fabbri, ValdorsoArti::AllieviMassimi, false, false).IsEmpty());
	TestFalse(TEXT("chi sta gia' a bottega no"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Novizio, A::Fabbri, 0, true, false).IsEmpty());
	TestFalse(TEXT("se stesso no"), ValdorsoArti::PercheNoBottega(G::Maestro, G::Novizio, A::Fabbri, 0, false, true).IsEmpty());
	TestEqual(TEXT("fama per il garzone"), ValdorsoArti::FamaPerGrado(G::Garzone), 1);
	TestEqual(TEXT("fama per il lavorante"), ValdorsoArti::FamaPerGrado(G::Lavorante), 2);
	TestEqual(TEXT("niente per il maestro"), ValdorsoArti::FamaPerGrado(G::Maestro), 0);
	TestTrue(TEXT("da lavorante ha imparato"), ValdorsoArti::HaImparato(G::Lavorante));
	TestFalse(TEXT("da garzone no"), ValdorsoArti::HaImparato(G::Garzone));
	TestEqual(TEXT("fuori di bottega si cresce come sempre"), ValdorsoArti::CrescitaABottega(false, true), 1.f);
	TestEqual(TEXT("a bottega la meta' in piu'"), ValdorsoArti::CrescitaABottega(true, false), ValdorsoArti::CrescitaAllievo);
	TestEqual(TEXT("col maestro vicino il doppio"), ValdorsoArti::CrescitaABottega(true, true), ValdorsoArti::CrescitaAllievoVicino);
	// il maestro nello zaino
	FValdorsoZaino Marta = ValdorsoTestZaino::Vuoto();
	A Arte = A::Cuochi;
	TestFalse(TEXT("un novizio non e' maestro di niente"), ValdorsoArti::ArteDaMaestro(Marta, Arte));
	Marta.GradiArti.SetNumZeroed(ValdorsoArti::NumeroArti);
	Marta.GradiArti[static_cast<int32>(A::Fabbri)] = static_cast<uint8>(G::Maestro);
	TestTrue(TEXT("maestra dei fabbri"), ValdorsoArti::ArteDaMaestro(Marta, Arte) && Arte == A::Fabbri);
	// il registro
	FValdorsoBotteghe Registro;
	TestTrue(TEXT("Marta prende Aldo"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Aldo"), A::Fabbri));
	TestFalse(TEXT("Aldo due volte no"), ValdorsoLoggia::Prendi(Registro, TEXT("Ugo"), TEXT("Aldo"), A::Fabbri));
	TestFalse(TEXT("se stessa no"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Marta"), A::Fabbri));
	TestTrue(TEXT("Bice"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Bice"), A::Fabbri));
	TestTrue(TEXT("Carlo"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Carlo"), A::Fabbri));
	TestFalse(TEXT("il quarto no"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Dino"), A::Fabbri));
	TArray<FString> Nomi;
	TestEqual(TEXT("tre allievi"), ValdorsoLoggia::AllieviDi(Registro, TEXT("Marta"), &Nomi), 3);
	TestTrue(TEXT("con i nomi"), Nomi.Contains(TEXT("Bice")));
	const FValdorsoABottega* DiAldo = ValdorsoLoggia::MaestroDi(Registro, TEXT("Aldo"));
	TestTrue(TEXT("Aldo sta da Marta, nei fabbri"), DiAldo && DiAldo->Maestro == TEXT("Marta") && DiAldo->Arte == static_cast<uint8>(A::Fabbri));
	TestEqual(TEXT("la fama sale"), ValdorsoLoggia::AggiungiFama(Registro, TEXT("Marta"), 2), 2);
	TestEqual(TEXT("e si somma"), ValdorsoLoggia::AggiungiFama(Registro, TEXT("Marta"), 1), 3);
	TestTrue(TEXT("Aldo esce"), ValdorsoLoggia::Chiudi(Registro, TEXT("Aldo")));
	TestFalse(TEXT("due volte no"), ValdorsoLoggia::Chiudi(Registro, TEXT("Aldo")));
	TestTrue(TEXT("ora c'e' posto"), ValdorsoLoggia::Prendi(Registro, TEXT("Marta"), TEXT("Dino"), A::Fabbri));
	// il file: si rilegge uguale
	const FValdorsoBotteghe Riletto = ValdorsoLoggia::BottegheDaJson(ValdorsoLoggia::BottegheInJson(Registro));
	TestEqual(TEXT("riletto: gli allievi"), ValdorsoLoggia::AllieviDi(Riletto, TEXT("Marta")), 3);
	TestEqual(TEXT("riletto: la fama"), ValdorsoLoggia::FamaDi(Riletto, TEXT("Marta")), 3);
	TestEqual(TEXT("un file rotto: vuoto"), ValdorsoLoggia::BottegheDaJson(TEXT("{rotto")).Righe.Num(), 0);
	// il registro dei marchi dice degli allievi
	TestTrue(TEXT("nel registro dei marchi la fama"), ValdorsoLoggia::RigaRegistro(Marta, TEXT("Marta"), Registro).Contains(TEXT("fama di maestro 3")));
	TestEqual(TEXT("chi lascia l'Arte chiude la bottega"), ValdorsoLoggia::ChiudiTutte(Registro, TEXT("Marta")), 3);
	TestEqual(TEXT("e non ha piu' allievi"), ValdorsoLoggia::AllieviDi(Registro, TEXT("Marta")), 0);
	// le proposte
	ValdorsoLoggia::Proponi(TEXT("Elsa"), TEXT("Marta"), A::Fabbri, 100.0);
	FString Chi;
	A ArteProposta = A::Cuochi;
	TestTrue(TEXT("la proposta c'e'"), ValdorsoLoggia::PropostaPer(TEXT("Elsa"), 50.0, Chi, ArteProposta) && Chi == TEXT("Marta") && ArteProposta == A::Fabbri);
	TestFalse(TEXT("e scade"), ValdorsoLoggia::PropostaPer(TEXT("Elsa"), 150.0, Chi, ArteProposta));
	ValdorsoLoggia::TogliProposta(TEXT("Elsa"));
	TestFalse(TEXT("tolta"), ValdorsoLoggia::PropostaPer(TEXT("Elsa"), 50.0, Chi, ArteProposta));
	return true;
}

// (29/12, v0.2.10 voce 6) La tessera controllata: la notte, i timbri delle guardie (ValdorsoControlli.h)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestControlli, "Valdorso.Tessera.Controlli", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestControlli::RunTest(const FString& Parameters)
{
	namespace C = ValdorsoControlli;
	TestTrue(TEXT("alle 23 e' notte"), C::Notte(23.f));
	TestTrue(TEXT("alle 3 e' notte"), C::Notte(3.f));
	TestFalse(TEXT("alle 12 no"), C::Notte(12.f));
	TestFalse(TEXT("alle 6 e' gia' mattina"), C::Notte(6.f));
	TestEqual(TEXT("il giorno della valle"), C::GiornoValle(ValdorsoMilizia::SecondiPerGiorno * 5 + 10), static_cast<int64>(5));
	FValdorsoTessera Tessera = ValdorsoTessera::Nuova(TEXT("prova"));
	TestFalse(TEXT("all'inizio nessun timbro di guardia"), C::GiaTimbrata(Tessera, 5, false));
	C::AggiungiTimbro(Tessera, C::Timbro(TEXT("Tebaldo"), 5, false));
	TestTrue(TEXT("timbrata di giorno"), C::GiaTimbrata(Tessera, 5, false));
	TestFalse(TEXT("ma non di notte"), C::GiaTimbrata(Tessera, 5, true));
	TestFalse(TEXT("ne' il giorno dopo"), C::GiaTimbrata(Tessera, 6, false));
	TestFalse(TEXT("il giorno 15 non e' il 5"), C::GiaTimbrata(Tessera, 15, false));
	C::AggiungiTimbro(Tessera, C::Timbro(TEXT("Fulvio"), 5, true));
	TestTrue(TEXT("timbrata di notte"), C::GiaTimbrata(Tessera, 5, true));
	for (int32 i = 0; i < 30; ++i)
	{
		C::AggiungiTimbro(Tessera, C::Timbro(TEXT("Tebaldo"), 100 + i, false));
	}
	TestEqual(TEXT("mai piu' dei timbri massimi"), Tessera.Timbri.Num(), ValdorsoTessera::MassimoTimbri);
	TestEqual(TEXT("il primo (la capitana) resta"), Tessera.Timbri[0], FString(TEXT("Visto al passo: L. Serra, capitana")));
	TestTrue(TEXT("l'ultimo e' il piu' nuovo"), C::GiaTimbrata(Tessera, 129, false));
	TestEqual(TEXT("le guardie della Corona"), C::NomeGuardia(TEXT("GuardiaCorrado")), FString(TEXT("Tebaldo")));
	TestTrue(TEXT("Gemma non e' una guardia"), C::NomeGuardia(TEXT("Ostessa")).IsEmpty());
	return true;
}

// (17/12, v0.2.10 voce 1) Le lettere e la posta: scrivere, il viaggio, il sigillo, la casella, il registro (ValdorsoPosta.h)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestPosta, "Valdorso.Zaino.Posta", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestPosta::RunTest(const FString& Parameters)
{
	namespace P = ValdorsoPosta;
	// il testo
	TestEqual(TEXT("a capo di Windows e spazi in fondo"), P::Pulisci(TEXT("  Cara Agnese,\r\nti scrivo.\t \r\n")), FString(TEXT("Cara Agnese,\nti scrivo.")));
	FString Campanello(TEXT("a"));
	Campanello.AppendChar(TCHAR(7));
	Campanello += TEXT("b");
	TestEqual(TEXT("niente caratteri di controllo"), P::Pulisci(Campanello), FString(TEXT("ab")));
	TestEqual(TEXT("non piu' lunga del massimo"), P::Pulisci(FString::ChrN(P::LunghezzaMassima + 50, TEXT('x'))).Len(), P::LunghezzaMassima);
	FString Righe;
	for (int32 i = 0; i < P::RigheMassime + 10; ++i)
	{
		Righe += TEXT("riga\n");
	}
	int32 ACapo = 0;
	for (const TCHAR C : P::Pulisci(Righe))
	{
		ACapo += C == TEXT('\n') ? 1 : 0;
	}
	TestTrue(TEXT("non piu' delle righe massime"), ACapo < P::RigheMassime);

	// le regole
	FValdorsoPostaRegistro R;
	const int64 T = 1000000;
	TestFalse(TEXT("senza destinatario no"), P::PercheNo(R, TEXT("Marta"), TEXT(" "), TEXT("ciao"), true, T).IsEmpty());
	TestFalse(TEXT("vuota no"), P::PercheNo(R, TEXT("Marta"), TEXT("Elsa"), FString(), true, T).IsEmpty());
	TestFalse(TEXT("a nessuno no"), P::PercheNo(R, TEXT("Marta"), TEXT("Nessuno"), TEXT("ciao"), false, T).IsEmpty());
	TestTrue(TEXT("a Elsa si'"), P::PercheNo(R, TEXT("Marta"), TEXT("Elsa"), TEXT("ciao"), true, T).IsEmpty());

	// spedire, il viaggio
	FString Id;
	TestTrue(TEXT("si spedisce"), P::Scrivi(R, TEXT("Marta"), TEXT("Elsa"), TEXT("Vieni alla forgia domani."), T, Id) && !Id.IsEmpty());
	TestEqual(TEXT("per strada non e' ancora arrivata"), P::Arrivate(R, TEXT("Elsa"), T + 10).Num(), 0);
	TestEqual(TEXT("ma e' per strada per lei"), P::InViaggioPer(R, TEXT("Elsa"), T + 10), 1);
	TestEqual(TEXT("ed e' di Marta"), P::InViaggioDa(R, TEXT("Marta"), T + 10), 1);
	FValdorsoLetteraAperta Letta;
	TestFalse(TEXT("prima di arrivare non si legge"), P::Leggi(R, Id, TEXT("Elsa"), T + 10, Letta));
	const int64 Dopo = T + P::SecondiViaggio;
	TestEqual(TEXT("arrivata"), P::Arrivate(R, TEXT("Elsa"), Dopo).Num(), 1);
	TestEqual(TEXT("il nome senza badare alle maiuscole"), P::Arrivate(R, TEXT("elsa"), Dopo).Num(), 1);
	TestEqual(TEXT("non per Marta"), P::Arrivate(R, TEXT("Marta"), Dopo).Num(), 0);

	// il sigillo
	TestFalse(TEXT("Marta non la legge: non e' sua"), P::Leggi(R, Id, TEXT("Marta"), Dopo, Letta));
	FValdorsoPostaVista Vista = P::Vista(R, TEXT("Elsa"), Dopo);
	TestTrue(TEXT("nella casella, sigillata"), Vista.Lettere.Num() == 1 && !Vista.Lettere[0].bAperta && Vista.Lettere[0].Da == TEXT("Marta"));
	TestTrue(TEXT("Elsa la apre e rompe il sigillo"), P::Leggi(R, Id, TEXT("Elsa"), Dopo, Letta) && Letta.bSigilloRottoAdesso && Letta.Testo == TEXT("Vieni alla forgia domani."));
	TestTrue(TEXT("la seconda volta il sigillo e' gia' rotto"), P::Leggi(R, Id, TEXT("Elsa"), Dopo, Letta) && !Letta.bSigilloRottoAdesso);
	TestTrue(TEXT("e si vede"), P::Vista(R, TEXT("Elsa"), Dopo).Lettere[0].bAperta);

	// il registro, salvato e riletto
	const FValdorsoPostaRegistro Riletto = P::RegistroDaJson(P::RegistroInJson(R));
	TestTrue(TEXT("il registro si rilegge uguale"), Riletto.Lettere.Num() == 1 && Riletto.Lettere[0].Id == Id && Riletto.Lettere[0].bAperta
		&& Riletto.Lettere[0].ArrivaUtc == Dopo && Riletto.Lettere[0].Testo == R.Lettere[0].Testo);
	TestEqual(TEXT("un registro rotto e' vuoto"), P::RegistroDaJson(TEXT("{ non e' json")).Lettere.Num(), 0);

	// buttare
	TestFalse(TEXT("Marta non la butta"), P::Butta(R, Id, TEXT("Marta"), Dopo));
	TestTrue(TEXT("Elsa si'"), P::Butta(R, Id, TEXT("Elsa"), Dopo) && R.Lettere.Num() == 0);

	// i limiti: per strada e la casella
	for (int32 i = 0; i < P::InViaggioMassime; ++i)
	{
		P::Scrivi(R, TEXT("Marta"), TEXT("Elsa"), TEXT("ancora"), T, Id);
	}
	TestFalse(TEXT("troppe lettere per strada"), P::PercheNo(R, TEXT("Marta"), TEXT("Elsa"), TEXT("ciao"), true, T + 1).IsEmpty());
	TestTrue(TEXT("arrivate, si riscrive"), P::PercheNo(R, TEXT("Marta"), TEXT("Elsa"), TEXT("ciao"), true, Dopo).IsEmpty());
	while (R.Lettere.Num() < P::CasellaMassima)
	{
		P::Scrivi(R, TEXT("Bruno"), TEXT("Elsa"), TEXT("ancora"), T, Id);
	}
	TestFalse(TEXT("la casella piena"), P::PercheNo(R, TEXT("Agnese"), TEXT("Elsa"), TEXT("ciao"), true, Dopo).IsEmpty());

	// quando
	TestEqual(TEXT("poco fa"), P::Quando(T, T + 30), FString(TEXT("poco fa")));
	TestEqual(TEXT("ieri"), P::Quando(T, T + 100000), FString(TEXT("ieri")));

	// (28/12) i sigilli: senza, la cera rossa e il nome; con, il colore e il simbolo scelti
	FValdorsoPostaRegistro S;
	TestNull(TEXT("all'inizio nessun sigillo"), P::SigilloDi(S, TEXT("Marta")));
	FString IdS;
	P::Scrivi(S, TEXT("Marta"), TEXT("Elsa"), TEXT("senza sigillo"), T, IdS);
	FValdorsoLetteraAperta Ls;
	P::Leggi(S, IdS, TEXT("Elsa"), Dopo, Ls);
	TestEqual(TEXT("cera di Gemma, solo il nome"), Ls.Sigillo, FString(TEXT("cera rossa, con il nome di Marta")));
	TestFalse(TEXT("un colore che non c'e'"), P::FaiSigillo(S, TEXT("Marta"), P::NumeroColori, 0));
	TestFalse(TEXT("un simbolo che non c'e'"), P::FaiSigillo(S, TEXT("Marta"), 0, P::NumeroSimboli));
	TestTrue(TEXT("Marta si fa il sigillo"), P::FaiSigillo(S, TEXT("Marta"), 1, 1));
	TestTrue(TEXT("e lo si trova anche in minuscolo"), P::SigilloDi(S, TEXT("marta")) != nullptr);
	P::Scrivi(S, TEXT("Marta"), TEXT("Elsa"), TEXT("con il sigillo"), T, IdS);
	P::Leggi(S, IdS, TEXT("Elsa"), Dopo, Ls);
	TestEqual(TEXT("la lettera porta il suo sigillo"), Ls.Sigillo, FString(TEXT("cera verde, con la spiga e il nome di Marta")));
	const FValdorsoPostaVista Vm = P::Vista(S, TEXT("Marta"), Dopo);
	TestTrue(TEXT("nella vista il sigillo e il prezzo per cambiarlo"), Vm.bHaSigillo && Vm.MioColore == 1 && Vm.MioSimbolo == 1 && Vm.PrezzoSigillo != TEXT("gratis"));
	TestEqual(TEXT("per Elsa farselo e' gratis"), P::Vista(S, TEXT("Elsa"), Dopo).PrezzoSigillo, FString(TEXT("gratis")));
	const FValdorsoPostaRegistro Sr = P::RegistroDaJson(P::RegistroInJson(S));
	const FValdorsoSigillo* SigilloRiletto = P::SigilloDi(Sr, TEXT("Marta"));
	TestTrue(TEXT("i sigilli si salvano"), SigilloRiletto && SigilloRiletto->Colore == 1 && SigilloRiletto->Simbolo == 1);
	TestTrue(TEXT("e anche quello delle lettere"), Sr.Lettere.Num() == 2 && Sr.Lettere[0].Simbolo == P::SenzaSimbolo && Sr.Lettere[1].Colore == 1);

	// (28/12 notte) i sigilli falsi: Bruno copia l'anello di Marta, e la lettera sembra di Marta
	TestFalse(TEXT("senza anello falso non si spedisce falsa"), P::ScriviFalsa(S, TEXT("Bruno"), TEXT("Elsa"), TEXT("x"), T, IdS));
	TestFalse(TEXT("non il proprio"), P::FaiAnelloFalso(S, TEXT("Bruno"), TEXT("bruno")));
	TestTrue(TEXT("Bruno si fa l'anello di Marta"), P::FaiAnelloFalso(S, TEXT("Bruno"), TEXT("Marta")));
	TestEqual(TEXT("e ce l'ha"), P::AnelloFalsoDi(S, TEXT("Bruno")), FString(TEXT("Marta")));
	TestTrue(TEXT("spedisce con l'anello falso"), P::ScriviFalsa(S, TEXT("Bruno"), TEXT("Elsa"), TEXT("Vieni al ponte."), T, IdS));
	P::Leggi(S, IdS, TEXT("Elsa"), Dopo, Ls);
	TestEqual(TEXT("Elsa la vede di Marta"), Ls.Da, FString(TEXT("Marta")));
	TestEqual(TEXT("col sigillo di Marta"), Ls.Sigillo, FString(TEXT("cera verde, con la spiga e il nome di Marta")));
	TestEqual(TEXT("ma per il server l'ha scritta Bruno"), S.Lettere.Last().Da, FString(TEXT("Bruno")));
	TestEqual(TEXT("si nota sempre uguale"), P::SiNota(S.Lettere.Last()), Ls.bSospetta);
	TestFalse(TEXT("una lettera vera non si nota mai"), P::SiNota(S.Lettere[0]));
	int32 Notate = 0;
	for (int32 i = 0; i < 200; ++i)
	{
		FValdorsoLettera Prova;
		Prova.Id = FString::Printf(TEXT("prova%d"), i);
		Prova.Firma = TEXT("Marta");
		Notate += P::SiNota(Prova) ? 1 : 0;
	}
	TestTrue(TEXT("a volte si nota, a volte no"), Notate > 20 && Notate < 120);
	const FValdorsoPostaRegistro Sf = P::RegistroDaJson(P::RegistroInJson(S));
	TestTrue(TEXT("anelli falsi e firme si salvano"), P::AnelloFalsoDi(Sf, TEXT("Bruno")) == TEXT("Marta") && Sf.Lettere.Last().Firma == TEXT("Marta"));

	// (28/12 notte) prestiti e accordi
	FValdorsoPostaRegistro G;
	TestFalse(TEXT("con se stessi no"), P::PercheNoFoglio(G, P::FoglioPrestito, TEXT("Marta"), TEXT("marta"), true, 10, 7, FString()).IsEmpty());
	TestFalse(TEXT("prestito di zero no"), P::PercheNoFoglio(G, P::FoglioPrestito, TEXT("Marta"), TEXT("Elsa"), true, 0, 7, FString()).IsEmpty());
	TestFalse(TEXT("scadenza troppo lunga no"), P::PercheNoFoglio(G, P::FoglioPrestito, TEXT("Marta"), TEXT("Elsa"), true, 10, P::GiorniMassimi + 1, FString()).IsEmpty());
	TestFalse(TEXT("accordo vuoto no"), P::PercheNoFoglio(G, P::FoglioAccordo, TEXT("Marta"), TEXT("Elsa"), true, 0, 0, FString()).IsEmpty());
	TestTrue(TEXT("prestito giusto si'"), P::PercheNoFoglio(G, P::FoglioPrestito, TEXT("Marta"), TEXT("Elsa"), true, 40, 7, FString()).IsEmpty());
	const FString Pr = P::Proponi(G, P::FoglioPrestito, TEXT("Marta"), TEXT("Elsa"), 40, 7, FString(), T);
	TestFalse(TEXT("chi presta non firma al posto dell'altro"), P::Accetta(G, Pr, TEXT("Marta"), T));
	TestFalse(TEXT("un estraneo non lo vede"), P::FoglioDi(G, Pr, TEXT("Bruno")) != nullptr);
	TestTrue(TEXT("Elsa firma"), P::Accetta(G, Pr, TEXT("Elsa"), T));
	TestEqual(TEXT("e i soldi sono nella sua cassa"), P::Ritira(G, TEXT("Elsa")), 40);
	TestEqual(TEXT("ritirati una volta sola"), P::Ritira(G, TEXT("Elsa")), 0);
	FValdorsoFoglio* Fp = P::FoglioDi(G, Pr, TEXT("Elsa"));
	TestTrue(TEXT("il debito e' 40"), Fp && P::Debito(*Fp) == 40);
	TestFalse(TEXT("non ancora scaduto"), Fp && P::Scaduto(*Fp, T + 86400));
	TestTrue(TEXT("dopo 8 giorni si'"), Fp && P::Scaduto(*Fp, T + 8 * 86400));
	TestFalse(TEXT("un prestito aperto non si butta"), P::ButtaCopia(G, Pr, TEXT("Elsa")));
	TestEqual(TEXT("Elsa rende 15"), P::Restituisci(G, Pr, TEXT("Elsa"), 15), 15);
	TestEqual(TEXT("Marta non 'restituisce' a se stessa"), P::Restituisci(G, Pr, TEXT("Marta"), 5), 0);
	TestEqual(TEXT("al massimo il resto"), P::Restituisci(G, Pr, TEXT("Elsa"), 100), 25);
	Fp = P::FoglioDi(G, Pr, TEXT("Elsa"));
	TestTrue(TEXT("saldato"), Fp && Fp->Stato == P::FoglioSaldato);
	TestEqual(TEXT("Marta ritrova i 40"), P::Ritira(G, TEXT("Marta")), 40);
	// rifiutato: i soldi tornano a chi li aveva messi
	const FString Pr2 = P::Proponi(G, P::FoglioPrestito, TEXT("Marta"), TEXT("Elsa"), 30, 3, FString(), T);
	TestTrue(TEXT("Elsa rifiuta"), P::Rifiuta(G, Pr2, TEXT("Elsa")));
	TestEqual(TEXT("i 30 tornano a Marta"), P::Ritira(G, TEXT("Marta")), 30);
	// l'accordo
	const FString Ac = P::Proponi(G, P::FoglioAccordo, TEXT("Marta"), TEXT("Bruno"), 0, 0, TEXT("Ti costruisco la stalla."), T);
	TestTrue(TEXT("Bruno firma l'accordo"), P::Accetta(G, Ac, TEXT("Bruno"), T));
	const FValdorsoPostaVista Vb = P::Vista(G, TEXT("Bruno"), T);
	TestTrue(TEXT("Bruno lo vede, col testo"), Vb.Fogli.Num() == 1 && Vb.Fogli[0].Testo == TEXT("Ti costruisco la stalla.") && !Vb.Fogli[0].bMio);
	TestEqual(TEXT("Marta vede i suoi tre fogli"), P::Vista(G, TEXT("Marta"), T).Fogli.Num(), 3);
	TestTrue(TEXT("Bruno butta la sua copia"), P::ButtaCopia(G, Ac, TEXT("Bruno")));
	TestEqual(TEXT("e non la vede piu'"), P::Vista(G, TEXT("Bruno"), T).Fogli.Num(), 0);
	TestEqual(TEXT("Marta si'"), P::Vista(G, TEXT("Marta"), T).Fogli.Num(), 3);
	P::InCassa(G, TEXT("Agnese"), 12);
	const FValdorsoPostaRegistro Gr = P::RegistroDaJson(P::RegistroInJson(G));
	TestTrue(TEXT("fogli e cassa si salvano"), Gr.Fogli.Num() == 3 && Gr.Cassa.FindRef(TEXT("agnese")) == 12 && Gr.Fogli[0].Restituito == 40);
	TestEqual(TEXT("fogli aperti di Marta: nessuno"), P::FogliApertiDi(G, TEXT("Marta")), 0);

	// (29/12) lettere al futuro
	FValdorsoPostaRegistro Fu;
	TestFalse(TEXT("giorni che non si possono scegliere"), P::PercheNo(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("ciao"), true, T, 3).IsEmpty());
	FString IdF;
	TestTrue(TEXT("una lettera fra una settimana"), P::Scrivi(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("Buon anno, Elsa."), T, IdF, 7));
	TestEqual(TEXT("non e' arrivata dopo un giorno"), P::Arrivate(Fu, TEXT("Elsa"), T + 86400).Num(), 0);
	TestEqual(TEXT("e il corriere non la conta"), P::InViaggioPer(Fu, TEXT("Elsa"), T + 86400), 0);
	TestEqual(TEXT("non occupa i posti per strada di Marta"), P::InViaggioDa(Fu, TEXT("Marta"), T + 86400), 0);
	TestEqual(TEXT("ma Marta sa che c'e'"), P::FuturoDa(Fu, TEXT("Marta"), T + 86400), 1);
	TestEqual(TEXT("dopo sette giorni arriva"), P::Arrivate(Fu, TEXT("Elsa"), T + 7 * 86400).Num(), 1);
	P::Scrivi(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("due"), T, IdF, 30);
	P::Scrivi(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("tre"), T, IdF, 365);
	TestFalse(TEXT("al massimo tre per il futuro"), P::PercheNo(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("quattro"), true, T, 1).IsEmpty());
	TestTrue(TEXT("ma col corriere si' "), P::PercheNo(Fu, TEXT("Marta"), TEXT("Elsa"), TEXT("subito"), true, T, 0).IsEmpty());
	const FValdorsoPostaRegistro Fr = P::RegistroDaJson(P::RegistroInJson(Fu));
	TestTrue(TEXT("si salva che e' al futuro"), Fr.Lettere.Num() == 3 && Fr.Lettere[0].bFuturo && Fr.Lettere[2].ArrivaUtc == T + 365 * 86400);

	// (29/12) la sacca dei corrieri: a mano, la paga, le scadute, la cera rifatta; e le opere degli scrivani
	FValdorsoPostaRegistro Sa;
	FString IdSacca;
	P::Scrivi(Sa, TEXT("Marta"), TEXT("Elsa"), TEXT("A mano, Elsa."), T, IdSacca);
	TestTrue(TEXT("va nella sacca"), P::MettiInSacca(Sa, IdSacca, P::PagaCorriereLucio, T));
	TestEqual(TEXT("nella sacca non arriva da sola"), P::Arrivate(Sa, TEXT("Elsa"), T + 3000).Num(), 0);
	TestEqual(TEXT("c'e' una lettera da portare"), P::DaPortare(Sa).Num(), 1);
	TestFalse(TEXT("Marta non porta la sua"), P::PercheNoPrendi(Sa, IdSacca, TEXT("Marta")).IsEmpty());
	TestFalse(TEXT("Elsa non porta la sua"), P::PercheNoPrendi(Sa, IdSacca, TEXT("Elsa")).IsEmpty());
	const FValdorsoPostaVista Vt = P::Vista(Sa, TEXT("Tito"), T);
	TestTrue(TEXT("Tito la vede nella sacca"), Vt.Sacca.Num() == 1 && !Vt.Sacca[0].bMia && Vt.Sacca[0].A == TEXT("Elsa"));
	TestTrue(TEXT("Tito la prende"), P::PrendiDallaSacca(Sa, IdSacca, TEXT("Tito"), T + 60));
	TestEqual(TEXT("e non e' piu' da portare"), P::DaPortare(Sa).Num(), 0);
	TestEqual(TEXT("ce l'ha Tito"), P::InManoDi(Sa, TEXT("Tito")).Num(), 1);
	TestEqual(TEXT("Bruno non la consegna"), P::Consegna(Sa, IdSacca, TEXT("Bruno"), T + 120), -1);
	FValdorsoLetteraAperta Sbirciata;
	TestTrue(TEXT("Tito la apre di nascosto"), P::ApriDiNascosto(Sa, IdSacca, TEXT("Tito"), Sbirciata) && Sbirciata.bDiNascosto && Sbirciata.Testo == TEXT("A mano, Elsa."));
	TestEqual(TEXT("Tito la consegna e prende la paga"), P::Consegna(Sa, IdSacca, TEXT("Tito"), T + 120), P::PagaCorriereLucio);
	FValdorsoLetteraAperta Ricevuta;
	TestTrue(TEXT("Elsa la legge subito"), P::Leggi(Sa, IdSacca, TEXT("Elsa"), T + 121, Ricevuta) && Ricevuta.AMano == TEXT("Tito"));
	FValdorsoLetteraAperta ConOcchio;
	TestTrue(TEXT("uno scrivano maestro nota sempre la cera rifatta"), P::Leggi(Sa, IdSacca, TEXT("Elsa"), T + 122, ConOcchio, 100) && ConOcchio.bCeraRifatta);
	// scadute: nessuno la prende, la manda Gemma e rende la paga
	FString IdV;
	P::Scrivi(Sa, TEXT("Marta"), TEXT("Elsa"), TEXT("Nessuno la porta."), T, IdV);
	P::MettiInSacca(Sa, IdV, P::PagaCorriereLucio, T);
	TestEqual(TEXT("prima del tempo resta nella sacca"), P::RiportaScadute(Sa, T + 60), 0);
	TestEqual(TEXT("dopo due ore la manda Gemma"), P::RiportaScadute(Sa, T + P::SecondiAttesaSacca), 1);
	TestEqual(TEXT("e la paga torna a Marta"), Sa.Cassa.FindRef(TEXT("marta")), P::PagaCorriereLucio);
	TestEqual(TEXT("e arriva col corriere di sempre"), P::Arrivate(Sa, TEXT("Elsa"), T + P::SecondiAttesaSacca + P::SecondiViaggio).Num(), 2);
	// al massimo tre in mano
	for (int32 k = 0; k < 4; ++k)
	{
		FString IdK;
		P::Scrivi(Sa, TEXT("Marta"), TEXT("Elsa"), FString::Printf(TEXT("n%d"), k), T, IdK);
		P::MettiInSacca(Sa, IdK, 2, T);
		P::PrendiDallaSacca(Sa, IdK, TEXT("Tito"), T);
	}
	TestEqual(TEXT("Tito ne porta al massimo tre"), P::InManoDi(Sa, TEXT("Tito")).Num(), P::InManoMassime);
	FValdorsoPostaRegistro SaccaRiletta = P::RegistroDaJson(P::RegistroInJson(Sa));
	const FValdorsoLettera* LetteraSacca = P::LetteraPerId(SaccaRiletta, IdSacca);
	TestTrue(TEXT("la sacca si salva"), LetteraSacca && LetteraSacca->ConsegnataDa == TEXT("Tito") && LetteraSacca->bRisigillata && P::InManoDi(SaccaRiletta, TEXT("Tito")).Num() == 3);
	// scrivani: la bella grafia, il notaio e le opere
	FValdorsoPostaRegistro Sc;
	FString IdG;
	P::Scrivi(Sc, TEXT("Ugo"), TEXT("Elsa"), TEXT("Bella grafia."), T, IdG);
	P::LetteraPerId(Sc, IdG)->Scrivano = TEXT("Ugo");
	TestTrue(TEXT("la grafia si vede"), P::Vista(Sc, TEXT("Elsa"), T + P::SecondiViaggio + 1).Lettere[0].Grafia.Contains(TEXT("Ugo")));
	const FString Acc = P::Proponi(Sc, P::FoglioAccordo, TEXT("Ugo"), TEXT("Elsa"), 0, 0, TEXT("Ti scrivo le lettere."), T);
	P::FoglioDi(Sc, Acc, TEXT("Ugo"))->Notaio = TEXT("Ugo");
	TestTrue(TEXT("Elsa firma l'accordo registrato"), P::Accetta(Sc, Acc, TEXT("Elsa"), T));
	FValdorsoPostaRegistro Sco = P::RegistroDaJson(P::RegistroInJson(Sc));
	TestEqual(TEXT("un'opera aspetta Ugo (anche salvata)"), P::RitiraOpere(Sco, TEXT("ugo")), 1);
	TestEqual(TEXT("Ugo la ritira"), P::RitiraOpere(Sc, TEXT("Ugo")), 1);
	TestEqual(TEXT("e si ritira una volta sola"), P::RitiraOpere(Sc, TEXT("Ugo")), 0);
	FValdorsoZaino Zo;
	ValdorsoArti::AggiungiOpera(Zo, EValdorsoArte::Corrieri, 3);
	TestEqual(TEXT("le opere dei corrieri si contano"), ValdorsoArti::Opere(Zo, EValdorsoArte::Corrieri), 3);
	TestEqual(TEXT("e non quelle degli scrivani"), ValdorsoArti::Opere(Zo, EValdorsoArte::Scrivani), 0);
	return true;
}

// (29/12, v0.2.11 voce 1) Casa mia: comprare e affittare, una casa sola, la tassa e l'affitto, gli ospiti, lasciarla,
// le scadenze e il registro (ValdorsoCase.h)
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestCase, "Valdorso.Case.Regole", ValdorsoTestZaino::Bandiere)
bool FValdorsoTestCase::RunTest(const FString& Parameters)
{
	namespace C = ValdorsoCase;
	const int64 T = 1798000000;
	const int64 W = C::SecondiSettimana;
	TestEqual(TEXT("il nome bello"), C::NomeBello(TEXT("Casa_Ponte_O2")), FString(TEXT("la casa al ponte, sulla riva ovest, la seconda")));
	TestEqual(TEXT("il nome bello dell'anello"), C::NomeBello(TEXT("Casa_Anello_12")), FString(TEXT("la casa sull'anello, numero 12")));
	TestEqual(TEXT("la casa dalla porta"), C::CasaDaEtichetta(TEXT("Casa_Ponte_E1 (fase 3) porta")), FString(TEXT("Casa_Ponte_E1")));
	TestEqual(TEXT("la tassa e' il due per cento"), C::Tassa(600), 12);
	FValdorsoCaseRegistro R;
	TestTrue(TEXT("Marta compra"), C::Compra(R, TEXT("Casa_Sud_1"), TEXT("Marta"), 600, 30, T));
	TestFalse(TEXT("Bruno non compra la stessa"), C::PercheNoPrendi(R, TEXT("Casa_Sud_1"), TEXT("Bruno")).IsEmpty());
	TestFalse(TEXT("Marta non ne prende un'altra"), C::Affitta(R, TEXT("Casa_Sud_2"), TEXT("marta"), 600, 30, 1, T));
	TestFalse(TEXT("affitto di cinque settimane no"), C::Affitta(R, TEXT("Casa_Sud_2"), TEXT("Bruno"), 600, 30, 5, T));
	TestTrue(TEXT("Bruno affitta per due settimane"), C::Affitta(R, TEXT("Casa_Sud_2"), TEXT("Bruno"), 600, 30, 2, T));
	FValdorsoCasa* M = C::CasaDi(R, TEXT("Marta"));
	TestTrue(TEXT("la prima settimana di tassa e' compresa"), M && C::Arretrate(*M, T + W - 10) == 0 && C::Arretrate(*M, T + W + 10) == 1);
	TestEqual(TEXT("Marta puo' pagare ancora tre settimane"), M ? C::PuoPagare(*M, T) : -1, 3);
	TestFalse(TEXT("ma non quattro"), M && C::Paga(*M, 4, T));
	TestTrue(TEXT("tre si'"), M && C::Paga(*M, 3, T));
	TestEqual(TEXT("e poi basta"), M ? C::PuoPagare(*M, T) : -1, 0);
	TestEqual(TEXT("una settimana per Bruno costa l'affitto"), C::PerSettimana(*C::CasaDi(R, TEXT("Bruno"))), 30);
	TestTrue(TEXT("Elsa ospite di Marta"), M && C::AggiungiOspite(*M, TEXT("Elsa")));
	TestFalse(TEXT("due volte no"), M && C::AggiungiOspite(*M, TEXT("elsa")));
	TestTrue(TEXT("Elsa entra"), C::PuoEntrare(R, TEXT("Casa_Sud_1"), TEXT("ELSA")));
	TestFalse(TEXT("Bruno no"), C::PuoEntrare(R, TEXT("Casa_Sud_1"), TEXT("Bruno")));
	for (const TCHAR* Nome : { TEXT("Ugo"), TEXT("Tito"), TEXT("Lia") })
	{
		C::AggiungiOspite(*M, Nome);
	}
	TestFalse(TEXT("al massimo quattro ospiti"), C::PercheNoOspite(*M, TEXT("Agnese")).IsEmpty());
	TestTrue(TEXT("Tito tolto"), C::TogliOspite(*M, TEXT("tito")) && !C::PuoEntrare(R, TEXT("Casa_Sud_1"), TEXT("Tito")));
	const FValdorsoCaseRegistro R2 = C::RegistroDaJson(C::RegistroInJson(R));
	const FValdorsoCasa* M2 = C::CasaDi(R2, TEXT("Marta"));
	TestTrue(TEXT("il registro si salva"), R2.Case.Num() == 2 && M2 && M2->bComprata && M2->Ospiti.Num() == 3 && M2->PagataFinoUtc == T + 4 * W);
	// le scadenze: l'affitto di Bruno finisce dopo due settimane e un giorno; Marta e' pignorata dopo quattro di arretrati
	TArray<FValdorsoCasaFinita> Finite;
	TestEqual(TEXT("prima del tempo niente"), C::Scadute(R, T + 2 * W + 60, Finite), 0);
	TestEqual(TEXT("l'affitto finisce"), C::Scadute(R, T + 2 * W + C::SecondiGrazia + 60, Finite), 1);
	TestTrue(TEXT("Bruno non ha piu' casa"), !C::CasaDi(R, TEXT("Bruno")) && Finite.Num() == 1 && !Finite[0].bPignorata);
	Finite.Reset();
	TestEqual(TEXT("Marta in regola fino a otto settimane dopo"), C::Scadute(R, T + 8 * W - 60, Finite), 0);
	TestEqual(TEXT("poi la pignorano"), C::Scadute(R, T + 8 * W + 60, Finite), 1);
	TestTrue(TEXT("con meta' del prezzo"), Finite.Num() == 1 && Finite[0].bPignorata && Finite[0].Rimborso == 300);
	// lasciarla
	C::Compra(R, TEXT("Casa_Est_1"), TEXT("Ugo"), 800, 40, T);
	C::Affitta(R, TEXT("Casa_Est_2"), TEXT("Lia"), 800, 40, 1, T);
	// (30/12) i mobili: il catalogo, metterli, il registro, la ripresa a meta' prezzo
	namespace A = ValdorsoArredi;
	TestEqual(TEXT("sette ruoli"), A::IndiceRuolo(TEXT("dispensa")), 6);
	TestEqual(TEXT("il letto ricco"), A::Modello(0, 3), FString(TEXT("/Game/Valle/Case/Arredi/SM_Arredo_Letto_Ricco.SM_Arredo_Letto_Ricco")));
	TestTrue(TEXT("il ricco costa piu' del buono, il buono del povero"), A::Prezzo(2, 3) > A::Prezzo(2, 2) && A::Prezzo(2, 2) > A::Prezzo(2, 1));
	FValdorsoCasa* U = C::CasaDi(R, TEXT("Ugo"));
	TestEqual(TEXT("una casa nuova e' vuota"), U ? C::Arredo(*U, 0) : -1, 0);
	TestEqual(TEXT("il letto buono al posto di niente"), U ? C::MettiArredo(*U, 0, 2) : -1, 0);
	TestEqual(TEXT("il camino ricco"), U ? C::MettiArredo(*U, 2, 3) : -1, 0);
	TestEqual(TEXT("versione sbagliata no"), U ? C::MettiArredo(*U, 1, 4) : 0, -1);
	TestEqual(TEXT("il falegname riprende a meta'"), U ? C::RipresaArredi(*U) : -1, (A::Prezzo(0, 2) + A::Prezzo(2, 3)) / 2);
	const FValdorsoCaseRegistro R3 = C::RegistroDaJson(C::RegistroInJson(R));
	const FValdorsoCasa* U3 = C::CasaDi(R3, TEXT("Ugo"));
	TestTrue(TEXT("i mobili si salvano"), U3 && C::Arredo(*U3, 0) == 2 && C::Arredo(*U3, 2) == 3 && C::Arredo(*U3, 6) == 0);
	TestTrue(TEXT("e si vedono nella pergamena"), U && C::VistaSua(*U, T).Arredi.Num() == A::NumeroRuoli && C::VistaSua(*U, T).Arredi[2] == 3);
	TestEqual(TEXT("comprata: il Balivo rende meta', e i mobili a meta'"), C::Lascia(R, TEXT("Ugo")), 400 + (A::Prezzo(0, 2) + A::Prezzo(2, 3)) / 2);
	TestEqual(TEXT("affittata: niente"), C::Lascia(R, TEXT("Lia")), 0);
	TestEqual(TEXT("chi non ha casa"), C::Lascia(R, TEXT("Lia")), -1);
	TestTrue(TEXT("le case sono di nuovo libere"), R.Case.Num() == 0);
	// (30/12, voce 5) il fuoco: il camino, l'incendio, l'acqua, la casa bruciata e la riparazione
	FValdorsoCaseRegistro Rf;
	C::Compra(Rf, TEXT("Casa_Sud_3"), TEXT("Elsa"), 600, 30, T);
	FValdorsoCasa* E = C::CasaDi(Rf, TEXT("Elsa"));
	TestFalse(TEXT("senza camino non si accende"), E && C::Camino(*E, true, T));
	C::MettiArredo(*E, A::IndiceRuolo(TEXT("Camino")), 1);
	C::MettiArredo(*E, A::IndiceRuolo(TEXT("Letto")), 3);
	TestTrue(TEXT("col camino si'"), C::Camino(*E, true, T) && E->bCaminoAcceso);
	TArray<FValdorsoCasaIncendio> Inc;
	auto Nessuno = [](const FValdorsoCasa&) { return false; };
	auto Lei = [](const FValdorsoCasa&) { return true; };
	auto Sfortuna = []() { return 0.f; };
	TestFalse(TEXT("appena acceso non brucia"), C::GiroFuoco(Rf, T + 60, Nessuno, Sfortuna, Inc));
	TestFalse(TEXT("con lei in casa non brucia"), C::GiroFuoco(Rf, T + 3600, Lei, Sfortuna, Inc));
	TestTrue(TEXT("lasciato solo, scoppia"), C::GiroFuoco(Rf, T + 3600, Nessuno, Sfortuna, Inc) && E->Fuoco == C::FuocoPerGiro && Inc.Num() == 1 && Inc[0].bScoppiato);
	C::GiroFuoco(Rf, T + 3660, Nessuno, Sfortuna, Inc);
	TestTrue(TEXT("cresce e fa danni"), E->Fuoco == 2 * C::FuocoPerGiro && E->Danni == C::DanniPerGiro);
	TestTrue(TEXT("un secchio lo spegne (20 meno 25)"), C::Getta(*E) && E->Fuoco == 0 && !E->bCaminoAcceso);
	TestFalse(TEXT("sulla casa spenta l'acqua non serve"), C::Getta(*E));
	TestEqual(TEXT("riparare costa"), C::CostoRiparazione(*E), E->Danni * 600 / 200);
	// ora brucia tutta
	C::Camino(*E, true, T);
	Inc.Reset();
	for (int32 k = 0; k < 12; ++k)
	{
		C::GiroFuoco(Rf, T + 7200 + k * 60, Nessuno, Sfortuna, Inc);
	}
	TestTrue(TEXT("bruciata del tutto"), E->Danni == 100 && E->Fuoco == 0 && !E->bCaminoAcceso && Inc.Last().bBruciata);
	TestTrue(TEXT("i mobili scendono di una versione"), C::Arredo(*E, A::IndiceRuolo(TEXT("Letto"))) == 2 && C::Arredo(*E, A::IndiceRuolo(TEXT("Camino"))) == 0);
	TestTrue(TEXT("e la casa resta sua"), C::CasaDi(Rf, TEXT("Elsa")) == E);
	const FValdorsoCaseRegistro Rf2 = C::RegistroDaJson(C::RegistroInJson(Rf));
	TestTrue(TEXT("i danni si salvano"), C::CasaDi(Rf2, TEXT("Elsa")) && C::CasaDi(Rf2, TEXT("Elsa"))->Danni == 100);
	C::Ripara(*E);
	TestEqual(TEXT("riparata"), C::CostoRiparazione(*E), 0);
	const FValdorsoCasaVista V = C::VistaLibera(TEXT("Casa_Est_1"), 800, 40);
	TestTrue(TEXT("la targa"), V.bLibera && !V.bMia && V.Tassa == ValdorsoMonete::Testo(16, 0));
	return true;
}

#endif
