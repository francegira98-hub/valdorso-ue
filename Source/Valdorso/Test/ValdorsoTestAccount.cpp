// Valdorso - Test automatici degli account: sicurezza, regole e file dell'archivio.
// Scritto da Claude il 04/10/2026 (idea "subito" approvata da Fra).
//
// Come si avviano:
//   nell'editor  Strumenti -> Session Frontend -> scheda Automation -> filtro "Valdorso" -> spunta -> Start Tests
//   da fuori     Tools\Test Valdorso.cmd (avvia l'editor senza finestra, fa i test e scrive il risultato)
// Ogni test è piccolo e non tocca l'archivio vero: i file di prova vanno in Saved/Automation/Tmp e poi si cancellano.
// Se un test diventa rosso, qualcosa che prima funzionava si è rotto: il messaggio dice cosa.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "ValdorsoSicurezza.h"
#include "ValdorsoRegole.h"
#include "ValdorsoArchivista.h"
#include "ValdorsoRegistro.h"
#include "ValdorsoAspetto.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "Misc/Guid.h"
#include "UObject/GCObjectScopeGuard.h"
#include "Misc/Paths.h"

namespace ValdorsoTestAccount
{
	constexpr EAutomationTestFlags Bandiere = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;

	TArray<uint8> Bytes(const char* Testo)
	{
		TArray<uint8> Out;
		Out.Append(reinterpret_cast<const uint8*>(Testo), FCStringAnsi::Strlen(Testo));
		return Out;
	}

	FString Esadecimale(const TArray<uint8>& Dati)
	{
		return BytesToHex(Dati.GetData(), Dati.Num()).ToLower();
	}
}

// ------------------------------------------------------------------------------------------------
// Sicurezza
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestImpronta, "Valdorso.Sicurezza.Impronta", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestImpronta::RunTest(const FString& Parameters)
{
	using namespace ValdorsoTestAccount;
	const TArray<uint8> Sale = Bytes("salt");
	TArray<uint8> Impronta;

	// Valori noti di PBKDF2-HMAC-SHA256 (gli stessi di qualunque altra libreria): se cambiano, le password salvate non entrano più.
	TestTrue(TEXT("1 giro riesce"), ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Sale, 1, Impronta));
	TestEqual(TEXT("1 giro"), Esadecimale(Impronta), FString(TEXT("120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b")));
	ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Sale, 2, Impronta);
	TestEqual(TEXT("2 giri"), Esadecimale(Impronta), FString(TEXT("ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43")));
	ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Sale, 4096, Impronta);
	TestEqual(TEXT("4096 giri"), Esadecimale(Impronta), FString(TEXT("c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a")));

	// Le lettere accentate passano in UTF-8, come in ogni altro programma.
	ValdorsoSicurezza::CalcolaImpronta(TEXT("perché"), Sale, 1, Impronta);
	TestEqual(TEXT("password con accento"), Esadecimale(Impronta), FString(TEXT("981e7f38fd8310d69288e866296e47ac679bfa6695d9306d777ca1093a379084")));

	// Sale diverso, impronta diversa.
	TArray<uint8> Altra;
	ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Bytes("sale"), 1, Altra);
	ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Sale, 1, Impronta);
	TestNotEqual(TEXT("sale diverso"), Esadecimale(Altra), Esadecimale(Impronta));
	TestEqual(TEXT("lunghezza"), Impronta.Num(), ValdorsoSicurezza::LunghezzaImpronta);

	// Richieste sbagliate: rifiutate.
	TestFalse(TEXT("0 giri"), ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), Sale, 0, Impronta));
	TestFalse(TEXT("senza sale"), ValdorsoSicurezza::CalcolaImpronta(TEXT("password"), TArray<uint8>(), 1, Impronta));

	// I giri veri restano quelli decisi (OWASP 2023).
	TestTrue(TEXT("almeno 600.000 giri"), ValdorsoSicurezza::IterazioniCorrenti >= 600000);
	TestTrue(TEXT("sale di almeno 16 byte"), ValdorsoSicurezza::LunghezzaSale >= 16);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestConfronto, "Valdorso.Sicurezza.Confronto", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestConfronto::RunTest(const FString& Parameters)
{
	using namespace ValdorsoTestAccount;
	TestTrue(TEXT("uguali"), ValdorsoSicurezza::UgualiTempoCostante(Bytes("abcdef"), Bytes("abcdef")));
	TestFalse(TEXT("diversi"), ValdorsoSicurezza::UgualiTempoCostante(Bytes("abcdef"), Bytes("abcdeg")));
	TestFalse(TEXT("lunghezze diverse"), ValdorsoSicurezza::UgualiTempoCostante(Bytes("abc"), Bytes("abcd")));
	TestFalse(TEXT("vuoti"), ValdorsoSicurezza::UgualiTempoCostante(TArray<uint8>(), TArray<uint8>()));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestSha256, "Valdorso.Sicurezza.Sha256", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestSha256::RunTest(const FString& Parameters)
{
	// Gli inviti si riconoscono da questa impronta: se cambiasse, gli inviti già creati non varrebbero più.
	TestEqual(TEXT("abc"), ValdorsoSicurezza::Sha256Esadecimale(TEXT("abc")).ToLower(),
		FString(TEXT("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")));
	TestEqual(TEXT("con accento"), ValdorsoSicurezza::Sha256Esadecimale(TEXT("Valdorso è viva")).ToLower(),
		FString(TEXT("228167da75e4417fd2ea815ad3c521015ff04daaf7aa8028480e8225979cbf41")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestCasuale, "Valdorso.Sicurezza.Casuale", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestCasuale::RunTest(const FString& Parameters)
{
	TArray<uint8> A, B;
	TestTrue(TEXT("byte casuali"), ValdorsoSicurezza::BytesCasuali(A, 32));
	ValdorsoSicurezza::BytesCasuali(B, 32);
	TestEqual(TEXT("quanti byte"), A.Num(), 32);
	TestFalse(TEXT("due estrazioni diverse"), A == B);

	const TCHAR* Alfabeto = TEXT("23456789ABCDEFGHJKMNPQRSTUVWXYZ");
	const FString Testo = ValdorsoSicurezza::TestoCasuale(Alfabeto, 500);
	TestEqual(TEXT("lunghezza del testo"), Testo.Len(), 500);
	bool bSoloAlfabeto = true;
	TSet<TCHAR> Usati;
	for (const TCHAR C : Testo)
	{
		bSoloAlfabeto &= FCString::Strchr(Alfabeto, C) != nullptr;
		Usati.Add(C);
	}
	TestTrue(TEXT("solo caratteri dell'alfabeto (niente 0, O, 1, I, L)"), bSoloAlfabeto);
	TestTrue(TEXT("usa quasi tutto l'alfabeto"), Usati.Num() >= 28);
	TestTrue(TEXT("alfabeto troppo corto: niente"), ValdorsoSicurezza::TestoCasuale(TEXT("A"), 10).IsEmpty());
	TestTrue(TEXT("zero caratteri: niente"), ValdorsoSicurezza::TestoCasuale(Alfabeto, 0).IsEmpty());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestChiaviRSA, "Valdorso.Sicurezza.ChiaviServer", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestChiaviRSA::RunTest(const FString& Parameters)
{
	// Come al collegamento: il client chiude la chiave di sessione con la pubblica, solo la privata la apre.
	FString Privata, Pubblica, AltraPrivata, AltraPubblica;
	if (!TestTrue(TEXT("coppia di chiavi"), ValdorsoSicurezza::CreaCoppiaChiavi(Privata, Pubblica))
		|| !TestTrue(TEXT("seconda coppia"), ValdorsoSicurezza::CreaCoppiaChiavi(AltraPrivata, AltraPubblica)))
	{
		return false;
	}
	TestTrue(TEXT("la pubblica non contiene la privata"), !Pubblica.Contains(TEXT("PRIVATE")));

	TArray<uint8> Sessione, Chiusa, Aperta;
	ValdorsoSicurezza::BytesCasuali(Sessione, 32);
	TestTrue(TEXT("cifra con la pubblica"), ValdorsoSicurezza::CifraConPubblica(Pubblica, Sessione, Chiusa));
	TestTrue(TEXT("decifra con la privata"), ValdorsoSicurezza::DecifraConPrivata(Privata, Chiusa, Aperta));
	TestTrue(TEXT("torna uguale"), Aperta == Sessione);

	TArray<uint8> Sbagliata;
	TestFalse(TEXT("un'altra chiave privata non apre"), ValdorsoSicurezza::DecifraConPrivata(AltraPrivata, Chiusa, Sbagliata) && Sbagliata == Sessione);

	// Il token viaggia nell'indirizzo: Base64 senza + / =, e torna identico.
	const FString Testo = ValdorsoSicurezza::Base64PerIndirizzo(Chiusa);
	TestFalse(TEXT("senza + / ="), Testo.Contains(TEXT("+")) || Testo.Contains(TEXT("/")) || Testo.Contains(TEXT("=")));
	TArray<uint8> Riletta;
	TestTrue(TEXT("Base64 si rilegge"), ValdorsoSicurezza::DaBase64PerIndirizzo(Testo, Riletta));
	TestTrue(TEXT("Base64 torna uguale"), Riletta == Chiusa);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Regole
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestNomi, "Valdorso.Regole.Nomi", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestNomi::RunTest(const FString& Parameters)
{
	for (const TCHAR* Buono : { TEXT("Fra"), TEXT("Gaspare_il.Orso"), TEXT("bruno-99"), TEXT("Abcdefghijklmnopqrst") })
	{
		TestTrue(FString(TEXT("valido: ")) + Buono, ValdorsoRegole::NomeValido(Buono));
	}
	for (const TCHAR* Cattivo : { TEXT("Fr"), TEXT("Abcdefghijklmnopqrstu"), TEXT("1Fra"), TEXT("_Fra"), TEXT("Fra Gira"),
		TEXT("Frà"), TEXT("Fra!"), TEXT("") })
	{
		TestFalse(FString(TEXT("non valido: \"")) + Cattivo + TEXT("\""), ValdorsoRegole::NomeValido(Cattivo));
	}
	TestTrue(TEXT("riservato: admin"), ValdorsoRegole::NomeRiservato(TEXT("admin")));
	TestTrue(TEXT("riservato: valdorso"), ValdorsoRegole::NomeRiservato(TEXT("valdorso")));
	TestFalse(TEXT("non riservato: fra"), ValdorsoRegole::NomeRiservato(TEXT("fra")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestPassword, "Valdorso.Regole.Password", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestPassword::RunTest(const FString& Parameters)
{
	auto Va = [](const TCHAR* Pw, const TCHAR* Nome) { return ValdorsoRegole::ProblemaPassword(Pw, Nome).IsEmpty(); };

	TestTrue(TEXT("buona"), Va(TEXT("La valle mi accoglie 7"), TEXT("Fra")));
	TestTrue(TEXT("buona, esattamente 10"), Va(TEXT("Orso.Bruno"), TEXT("Fra")));
	TestFalse(TEXT("9 caratteri"), Va(TEXT("Orso.Brun"), TEXT("Fra")));
	TestFalse(TEXT("129 caratteri"), Va(*FString::ChrN(129, TEXT('a')).Replace(TEXT("aaaaa"), TEXT("abcde")), TEXT("Fra")));
	TestFalse(TEXT("contiene il nome, anche in maiuscolo"), Va(TEXT("IlMioNomeGASPARE7"), TEXT("Gaspare")));
	TestFalse(TEXT("comune"), Va(TEXT("Password123"), TEXT("Fra")));
	TestFalse(TEXT("comune: valdorso2026"), Va(TEXT("valdorso2026"), TEXT("Fra")));
	TestFalse(TEXT("troppo ripetuta"), Va(TEXT("abababababab"), TEXT("Fra")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestCodici, "Valdorso.Regole.CodiciInvito", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestCodici::RunTest(const FString& Parameters)
{
	// Il giocatore può scrivere il codice come vuole: con o senza VALD, trattini, spazi, minuscole.
	const FString Atteso = TEXT("7K3PABCDEFGH");
	TestEqual(TEXT("forma piena"), ValdorsoRegole::NormalizzaCodice(TEXT("VALD-7K3P-ABCD-EFGH")), Atteso);
	TestEqual(TEXT("minuscole e spazi"), ValdorsoRegole::NormalizzaCodice(TEXT(" vald 7k3p abcd efgh ")), Atteso);
	TestEqual(TEXT("senza VALD"), ValdorsoRegole::NormalizzaCodice(TEXT("7K3P-ABCD-EFGH")), Atteso);
	TestEqual(TEXT("un codice che comincia con VALD resta intero"), ValdorsoRegole::NormalizzaCodice(TEXT("VALDABCDEFGH")),
		FString(TEXT("VALDABCDEFGH")));
	TestEqual(TEXT("lunghezza del codice"), ValdorsoRegole::LunghezzaCodice, 12);

	// Scritto in modi diversi, l'impronta salvata sul server è la stessa.
	TestEqual(TEXT("stessa impronta"),
		ValdorsoSicurezza::Sha256Esadecimale(ValdorsoRegole::NormalizzaCodice(TEXT("vald-7k3p-abcd-efgh"))),
		ValdorsoSicurezza::Sha256Esadecimale(Atteso));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestBlocchi, "Valdorso.Regole.Blocchi", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestBlocchi::RunTest(const FString& Parameters)
{
	// 15 minuti, poi 30, 60... fino a 24 ore.
	TestEqual(TEXT("primo blocco: 15 minuti"), ValdorsoRegole::DurataBlocco(1), static_cast<int64>(15 * 60));
	TestEqual(TEXT("secondo: 30 minuti"), ValdorsoRegole::DurataBlocco(2), static_cast<int64>(30 * 60));
	TestEqual(TEXT("terzo: 1 ora"), ValdorsoRegole::DurataBlocco(3), static_cast<int64>(60 * 60));
	TestEqual(TEXT("settimo: 16 ore"), ValdorsoRegole::DurataBlocco(7), static_cast<int64>(16 * 60 * 60));
	TestEqual(TEXT("ottavo: 24 ore (il massimo)"), ValdorsoRegole::DurataBlocco(8), static_cast<int64>(24 * 60 * 60));
	TestEqual(TEXT("centesimo: sempre 24 ore"), ValdorsoRegole::DurataBlocco(100), static_cast<int64>(24 * 60 * 60));
	TestEqual(TEXT("zero: come il primo"), ValdorsoRegole::DurataBlocco(0), static_cast<int64>(15 * 60));
	TestEqual(TEXT("5 tentativi prima del blocco"), ValdorsoRegole::TentativiPrimaDelBlocco, 5);
	return true;
}

// ------------------------------------------------------------------------------------------------
// File dell'archivio
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestFileArchivio, "Valdorso.Archivio.FileECopie", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestFileArchivio::RunTest(const FString& Parameters)
{
	IFileManager& File = IFileManager::Get();
	const FString Cartella = FPaths::ConvertRelativePathToFull(FPaths::AutomationTransientDir() / TEXT("ValdorsoArchivio") / FGuid::NewGuid().ToString());
	File.MakeDirectory(*Cartella, true);
	const FString Percorso = Cartella / TEXT("Inviti.json");

	auto Versione = [](int64 Numero)
	{
		FValdorsoArchivioInviti Dati;
		Dati.Versione = Numero;
		FString Testo;
		FJsonObjectConverter::UStructToJsonObjectString(Dati, Testo);
		return Testo;
	};
	auto Leggi = [&Percorso](int64& OutVersione)
	{
		FValdorsoArchivioInviti Dati;
		const bool bOk = ValdorsoArchivioFile::LeggiFile(Percorso, Dati);
		OutVersione = Dati.Versione;
		return bOk;
	};

	// Tre scritture: il file ha l'ultima, .bak1 la penultima, .bak2 la prima; nessun .tmp in giro.
	ValdorsoArchivioFile::ScriviAtomico(Percorso, Versione(1));
	TestFalse(TEXT("prima scrittura: ancora nessuna copia"), File.FileExists(*(Percorso + TEXT(".bak1"))));
	ValdorsoArchivioFile::ScriviAtomico(Percorso, Versione(2));
	ValdorsoArchivioFile::ScriviAtomico(Percorso, Versione(3));
	TestFalse(TEXT("niente .tmp rimasto"), File.FileExists(*(Percorso + TEXT(".tmp"))));

	int64 Letta = 0;
	TestTrue(TEXT("si legge"), Leggi(Letta));
	TestEqual(TEXT("il file ha l'ultima versione"), Letta, static_cast<int64>(3));

	// Il file si rovina (per esempio il PC si spegne a metà): si legge la copia .bak1.
	// Gli avvisi di Unreal sui file rovinati qui sono attesi (0 = quante volte capita).
	AddExpectedError(TEXT("Unable to parse"), EAutomationExpectedErrorFlags::Contains, 0);
	FFileHelper::SaveStringToFile(TEXT("{ rovinato"), *Percorso);
	TestTrue(TEXT("rovinato: si legge lo stesso"), Leggi(Letta));
	TestEqual(TEXT("rovinato: dalla copia .bak1"), Letta, static_cast<int64>(2));

	// Rovinata anche .bak1: si legge .bak2.
	FFileHelper::SaveStringToFile(TEXT(""), *(Percorso + TEXT(".bak1")));
	TestTrue(TEXT("rovinate due: si legge lo stesso"), Leggi(Letta));
	TestEqual(TEXT("rovinate due: dalla copia .bak2"), Letta, static_cast<int64>(1));

	// Rovinate tutte: si dice di no, senza inventare niente.
	FFileHelper::SaveStringToFile(TEXT("niente"), *(Percorso + TEXT(".bak2")));
	TestFalse(TEXT("rovinate tutte: niente"), Leggi(Letta));

	File.DeleteDirectory(*Cartella, false, true);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Rientro senza password
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestRientro, "Valdorso.Archivio.Rientro", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestRientro::RunTest(const FString& Parameters)
{
	// Un archivista vuoto, solo in memoria (senza Initialize: non legge e non scrive file).
	// Un sottosistema deve stare dentro un'istanza del gioco: se ne crea una di prova.
	UGameInstance* IstanzaProva = NewObject<UGameInstance>(GetTransientPackage());
	FGCObjectScopeGuard Guardia(IstanzaProva);
	UValdorsoArchivista* Archivista = NewObject<UValdorsoArchivista>(IstanzaProva);

	const FString Primo = Archivista->CreaBiglietto(TEXT("account-di-prova"));
	TestEqual(TEXT("biglietto di 43 caratteri (32 byte)"), Primo.Len(), 43);
	TestFalse(TEXT("biglietto senza + / ="), Primo.Contains(TEXT("+")) || Primo.Contains(TEXT("/")) || Primo.Contains(TEXT("=")));
	const FString Secondo = Archivista->CreaBiglietto(TEXT("account-di-prova"));
	TestNotEqual(TEXT("ogni biglietto è diverso"), Primo, Secondo);
	TestTrue(TEXT("senza account non si crea"), Archivista->CreaBiglietto(FString()).IsEmpty());

	auto Prova = [Archivista](const FString& Biglietto)
	{
		EValdorsoEsitoAccount Risultato = EValdorsoEsitoAccount::Ok;
		Archivista->RientraConBiglietto(Biglietto, TEXT("127.0.0.1"), [&Risultato](const FValdorsoEsitoAccount& Esito) { Risultato = Esito.Esito; });
		return static_cast<int32>(Risultato);
	};
	const int32 NonValido = static_cast<int32>(EValdorsoEsitoAccount::RientroNonValido);

	// Il primo biglietto è stato sostituito dal secondo: non vale più.
	TestEqual(TEXT("il biglietto vecchio non vale"), Prova(Primo), NonValido);
	// Il secondo vale, ma l'account non esiste in questo archivio vuoto: rifiutato, e intanto è consumato.
	TestEqual(TEXT("account sconosciuto"), Prova(Secondo), NonValido);
	TestEqual(TEXT("un biglietto vale una volta"), Prova(Secondo), NonValido);
	TestEqual(TEXT("biglietto inventato"), Prova(TEXT("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQ")), NonValido);
	TestEqual(TEXT("biglietto vuoto"), Prova(FString()), NonValido);

	// Annullato (bando, sospensione, password reimpostata): non vale.
	const FString Terzo = Archivista->CreaBiglietto(TEXT("altro-account"));
	Archivista->AnnullaBiglietto(TEXT("altro-account"));
	TestEqual(TEXT("biglietto annullato"), Prova(Terzo), NonValido);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Privacy del registro
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestPrivacyRegistro, "Valdorso.Privacy.Registro", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestPrivacyRegistro::RunTest(const FString& Parameters)
{
	const FDateTime Ora(2026, 10, 4, 22, 0, 0);
	const FString Registro =
		TEXT("2026-08-01 10:00:00 UTC | ACCESSO | Fra | ip 93.41.7.12\r\n")                     // vecchia: l'IP sparisce
		TEXT("2026-09-03 21:59:59 UTC | INDIRIZZO_BLOCCATO | ip 5.6.7.8 | 30 minuti\r\n")      // 31 giorni fa: sparisce
		TEXT("2026-09-05 08:00:00 UTC | ACCESSO_SBAGLIATO | gaspare | ip 10.0.0.2\r\n")        // 29 giorni: resta
		TEXT("2026-10-04 21:00:00 UTC | ACCESSO | Gaspare | ip 127.0.0.1\r\n")                 // di oggi: resta
		TEXT("2026-07-01 09:00:00 UTC | PASSWORD_REIMPOSTATA | Fra | da console del server\r\n") // vecchia ma senza IP
		TEXT("riga senza data | ip 1.1.1.1\r\n");                                              // senza data: non si tocca

	int32 Cambiate = 0;
	const FString Pulito = ValdorsoArchivioFile::OscuraIndirizziVecchi(Registro, Ora, 30, Cambiate);
	TestEqual(TEXT("righe cambiate"), Cambiate, 2);
	TestTrue(TEXT("IP vecchio tolto"), Pulito.Contains(TEXT("| ACCESSO | Fra | ip [rimosso]\r\n")));
	TestTrue(TEXT("IP di 31 giorni tolto, il resto della riga resta"), Pulito.Contains(TEXT("| ip [rimosso] | 30 minuti")));
	TestTrue(TEXT("IP di 29 giorni resta"), Pulito.Contains(TEXT("ip 10.0.0.2")));
	TestTrue(TEXT("IP di oggi resta"), Pulito.Contains(TEXT("ip 127.0.0.1")));
	TestTrue(TEXT("riga senza data intatta"), Pulito.Contains(TEXT("riga senza data | ip 1.1.1.1")));
	TestFalse(TEXT("nessun IP vecchio rimasto"), Pulito.Contains(TEXT("93.41.7.12")) || Pulito.Contains(TEXT("5.6.7.8")));
	TestEqual(TEXT("stesse righe di prima"), Pulito.Len() - Pulito.Replace(TEXT("\n"), TEXT("")).Len(), 6);

	int32 DiNuovo = 0;
	ValdorsoArchivioFile::OscuraIndirizziVecchi(Pulito, Ora, 30, DiNuovo);
	TestEqual(TEXT("una seconda pulizia non cambia niente"), DiNuovo, 0);

	// Cancellazione di un account: il nome (maiuscole o no) sparisce dal registro, gli altri restano.
	int32 Nomi = 0;
	const FString SenzaGaspare = ValdorsoArchivioFile::SostituisciNome(Registro, TEXT("Gaspare"), TEXT("[account cancellato]"), Nomi);
	TestEqual(TEXT("due righe con Gaspare"), Nomi, 2);
	TestFalse(TEXT("Gaspare non c'è più"), SenzaGaspare.Contains(TEXT("aspare")));
	TestTrue(TEXT("Fra resta"), SenzaGaspare.Contains(TEXT("| ACCESSO | Fra |")));
	int32 Eventi = 0;
	const FString SenzaAccesso = ValdorsoArchivioFile::SostituisciNome(Registro, TEXT("Accesso"), TEXT("[account cancellato]"), Eventi);
	TestEqual(TEXT("un account di nome Accesso non tocca l'evento ACCESSO"), Eventi, 0);
	TestTrue(TEXT("a capo intatti"), SenzaGaspare.Contains(TEXT("| [account cancellato] | ip 127.0.0.1\r\n")));
	return true;
}

// ------------------------------------------------------------------------------------------------
// Codici di recupero
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestCodiciRecupero, "Valdorso.Regole.CodiciRecupero", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestCodiciRecupero::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("8 codici"), ValdorsoRegole::NumeroCodiciRecupero, 8);
	TestEqual(TEXT("16 caratteri"), ValdorsoRegole::LunghezzaCodiceRecupero, 16);

	const FString Grezzo = ValdorsoSicurezza::TestoCasuale(TEXT("23456789ABCDEFGHJKMNPQRSTUVWXYZ"), 16);
	const FString Forma = ValdorsoRegole::FormaCodiceRecupero(Grezzo);
	TestEqual(TEXT("forma XXXX-XXXX-XXXX-XXXX"), Forma.Len(), 19);
	TestTrue(TEXT("trattini al posto giusto"), Forma[4] == TEXT('-') && Forma[9] == TEXT('-') && Forma[14] == TEXT('-'));
	TestEqual(TEXT("dalla forma si torna al grezzo"), ValdorsoRegole::NormalizzaCodiceRecupero(Forma), Grezzo);
	TestEqual(TEXT("minuscole e spazi"), ValdorsoRegole::NormalizzaCodiceRecupero(TEXT(" abcd efgh-jkmn pqrs ")), FString(TEXT("ABCDEFGHJKMNPQRS")));

	// L'impronta non dipende da come lo si scrive, ma dipende dal sale dell'account.
	const FString A = ValdorsoRegole::ImprontaCodiceRecupero(Forma, TEXT("sale1"));
	TestEqual(TEXT("stessa impronta scritto in minuscolo"), ValdorsoRegole::ImprontaCodiceRecupero(Forma.ToLower(), TEXT("sale1")), A);
	TestEqual(TEXT("stessa impronta senza trattini"), ValdorsoRegole::ImprontaCodiceRecupero(Grezzo, TEXT("sale1")), A);
	TestNotEqual(TEXT("sale diverso, impronta diversa"), ValdorsoRegole::ImprontaCodiceRecupero(Forma, TEXT("sale2")), A);
	TestFalse(TEXT("l'impronta non contiene il codice"), A.Contains(Grezzo));
	return true;
}

// ------------------------------------------------------------------------------------------------
// Nomi dei personaggi
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestNomiPersonaggi, "Valdorso.Regole.NomiPersonaggi", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestNomiPersonaggi::RunTest(const FString& Parameters)
{
	auto Va = [](const TCHAR* Nome) { return ValdorsoRegole::ProblemaNomePersonaggio(ValdorsoRegole::NormalizzaNomePersonaggio(Nome)).IsEmpty(); };

	// Nomi buoni, anche con accenti, apostrofi, trattini e fino a tre parole.
	for (const TCHAR* Buono : { TEXT("Aldo"), TEXT("Niccolò"), TEXT("Gaspare d'Orso"), TEXT("Anna-Maria"), TEXT("Livia della Rocca"),
		TEXT("Nazario"), TEXT("Figaro"), TEXT("Penelope") })
	{
		TestTrue(FString(TEXT("valido: ")) + Buono, Va(Buono));
	}
	// Nomi da rifiutare.
	for (const TCHAR* Cattivo : { TEXT("Al"), TEXT("Abcdefghijklmnopqrstu"), TEXT("Aldo2"), TEXT("'Aldo"), TEXT("Aldo-"),
		TEXT("Al  -do"), TEXT("Aaaldo"), TEXT("Un Due Tre Quattro"), TEXT("Admin"), TEXT("Lo Staff"), TEXT("Stronzo"),
		TEXT("Va1dorso"), TEXT("Dio"), TEXT("Al_do") })
	{
		TestFalse(FString(TEXT("non valido: ")) + Cattivo, Va(Cattivo));
	}

	// Normalizzazione: spazi in più tolti, iniziali maiuscole.
	TestEqual(TEXT("normalizzato"), ValdorsoRegole::NormalizzaNomePersonaggio(TEXT("  gaspare   d'orso ")), FString(TEXT("Gaspare D'orso")));

	// Scheletri: lettere che si confondono e accenti danno lo stesso nome.
	TestEqual(TEXT("l e I"), ValdorsoRegole::ScheletroNome(TEXT("Igor")), ValdorsoRegole::ScheletroNome(TEXT("lgor")));
	TestEqual(TEXT("rn e m"), ValdorsoRegole::ScheletroNome(TEXT("Mara")), ValdorsoRegole::ScheletroNome(TEXT("Rnara")));
	TestEqual(TEXT("accenti"), ValdorsoRegole::ScheletroNome(TEXT("Niccolò")), ValdorsoRegole::ScheletroNome(TEXT("Niccolo")));
	TestEqual(TEXT("maiuscole e apostrofi"), ValdorsoRegole::ScheletroNome(TEXT("Gaspare d'Orso")), ValdorsoRegole::ScheletroNome(TEXT("GASPARE DORSO")));
	TestNotEqual(TEXT("nomi diversi restano diversi"), ValdorsoRegole::ScheletroNome(TEXT("Aldo")), ValdorsoRegole::ScheletroNome(TEXT("Alda")));
	TestEqual(TEXT("3 personaggi per account"), ValdorsoRegole::PersonaggiPerAccount, 3);
	return true;
}

// ------------------------------------------------------------------------------------------------
// Il Registro di Val d'Orso
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestRegistro, "Valdorso.Registro.Risposte", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestRegistro::RunTest(const FString& Parameters)
{
	using ValdorsoRegistro::EDomanda;

	// Il catalogo: ogni domanda ha almeno due risposte, con chiavi diverse.
	for (int32 i = 0; i < static_cast<int32>(EDomanda::Numero); ++i)
	{
		const EDomanda Quale = static_cast<EDomanda>(i);
		TSet<FString> Chiavi;
		for (const FValdorsoVoceRegistro& Voce : ValdorsoRegistro::Voci(Quale))
		{
			Chiavi.Add(Voce.Chiave);
		}
		TestTrue(FString(TEXT("almeno due risposte: ")) + ValdorsoRegistro::Domanda(Quale), Chiavi.Num() >= 2);
		TestEqual(FString(TEXT("chiavi diverse: ")) + ValdorsoRegistro::Domanda(Quale), Chiavi.Num(), ValdorsoRegistro::Voci(Quale).Num());
	}

	// La bozza vuota va bene; la firma no.
	FValdorsoRegistro Vuoto;
	TestTrue(TEXT("bozza vuota"), ValdorsoRegistro::Problema(Vuoto, false).IsEmpty());
	TestFalse(TEXT("firma senza risposte"), ValdorsoRegistro::Problema(Vuoto, true).IsEmpty());

	// I dadi del destino riempiono tutto con risposte valide.
	FValdorsoRegistro Pieno;
	FRandomStream Dadi(312);
	ValdorsoRegistro::Casuale(Pieno, Dadi, true);
	// (05/10) Senza firma il registro non si firma; con la firma col nome sì.
	TestFalse(TEXT("a caso ma senza firma: non si firma"), ValdorsoRegistro::Problema(Pieno, true).IsEmpty());
	TestTrue(TEXT("senza firma la bozza va bene"), ValdorsoRegistro::Problema(Pieno, false).IsEmpty());
	Pieno.Firma = ValdorsoRegistro::FirmaColNome;
	TestTrue(TEXT("a caso: tutto valido per la firma"), ValdorsoRegistro::Problema(Pieno, true).IsEmpty());

	// Risposte sbagliate.
	FValdorsoRegistro Sbagliato = Pieno;
	Sbagliato.Fede = TEXT("ilsussurro");
	TestFalse(TEXT("una fede che non c'è"), ValdorsoRegistro::Problema(Sbagliato, false).IsEmpty());
	Sbagliato = Pieno;
	Sbagliato.Eta = 12;
	TestFalse(TEXT("12 anni"), ValdorsoRegistro::Problema(Sbagliato, true).IsEmpty());
	Sbagliato = Pieno;
	Sbagliato.Storia = TEXT("Sono venuto per fare lo stronzo con tutti.");
	TestFalse(TEXT("insulto nella storia"), ValdorsoRegistro::Problema(Sbagliato, true).IsEmpty());
	Sbagliato.Storia = TEXT("Visitate www.esempio.it");
	TestFalse(TEXT("indirizzo web nella storia"), ValdorsoRegistro::Problema(Sbagliato, true).IsEmpty());
	Sbagliato.Storia = TEXT("Mio padre forgiava spade a Torre Grigia; io ho imparato a tacere.");
	TestTrue(TEXT("storia buona"), ValdorsoRegistro::Problema(Sbagliato, true).IsEmpty());

	// Il racconto del sacerdote, al maschile e al femminile.
	FValdorsoRegistro Lui = Pieno;
	Lui.Sesso = TEXT("uomo");
	Lui.Origine = TEXT("sud");
	Lui.Mestiere = TEXT("cacciatore");
	Lui.Ricordo = TEXT("anello");
	const FString RaccontoLui = ValdorsoRegistro::ComponiRacconto(Lui, TEXT("Aldo"));
	TestTrue(TEXT("il racconto ha il nome"), RaccontoLui.Contains(TEXT("Aldo")));
	TestTrue(TEXT("al maschile"), RaccontoLui.Contains(TEXT("figlio delle campagne del sud")) && RaccontoLui.Contains(TEXT("stato cacciatore")));
	TestTrue(TEXT("il ricordo con 'sua madre'"), RaccontoLui.Contains(TEXT("l'anello di sua madre")));
	TestTrue(TEXT("finisce con il Cuore"), RaccontoLui.EndsWith(TEXT("Il Cuore batte ancora.")));
	FValdorsoRegistro Lei = Lui;
	Lei.Sesso = TEXT("donna");
	const FString RaccontoLei = ValdorsoRegistro::ComponiRacconto(Lei, TEXT("Livia"));
	TestTrue(TEXT("al femminile"), RaccontoLei.Contains(TEXT("figlia delle campagne del sud")) && RaccontoLei.Contains(TEXT("stata cacciatrice")));
	TestTrue(TEXT("il racconto si può firmare"), ValdorsoRegole::ProblemaTestoLibero(RaccontoLei, ValdorsoRegistro::MassimoRacconto).IsEmpty());
	return true;
}

// Passo 4.2b (05/10): la firma vera, disegnata a tratti.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestRegistroFirma, "Valdorso.Registro.Firma", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestRegistroFirma::RunTest(const FString& Parameters)
{
	TArray<TArray<FIntPoint>> Tratti;

	// Una firma vera: due tratti.
	const FString Buona = TEXT("100,700 140,500 180,720 220,480;300,650 360,640 420,660");
	TestTrue(TEXT("si legge"), ValdorsoRegistro::LeggiFirma(Buona, Tratti));
	TestEqual(TEXT("due tratti"), Tratti.Num(), 2);
	TestTrue(TEXT("primo punto"), Tratti.Num() > 0 && Tratti[0].Num() > 0 && Tratti[0][0] == FIntPoint(100, 700));
	TestTrue(TEXT("valida"), ValdorsoRegistro::ProblemaFirma(Buona, true).IsEmpty());

	// La firma col nome e la firma che manca.
	TestTrue(TEXT("col nome: valida"), ValdorsoRegistro::ProblemaFirma(ValdorsoRegistro::FirmaColNome, true).IsEmpty());
	TestFalse(TEXT("col nome: niente tratti"), ValdorsoRegistro::LeggiFirma(ValdorsoRegistro::FirmaColNome, Tratti));
	TestFalse(TEXT("manca alla firma"), ValdorsoRegistro::ProblemaFirma(FString(), true).IsEmpty());
	TestTrue(TEXT("manca nella bozza: va bene"), ValdorsoRegistro::ProblemaFirma(FString(), false).IsEmpty());

	// Firme rotte o troppo grandi: rifiutate (il server non si fida del gioco).
	TestFalse(TEXT("fuori dal riquadro"), ValdorsoRegistro::ProblemaFirma(TEXT("100,700 1000,500 180,720 220,480"), true).IsEmpty());
	TestFalse(TEXT("numero negativo"), ValdorsoRegistro::ProblemaFirma(TEXT("100,700 -5,500 180,720 220,480"), true).IsEmpty());
	TestFalse(TEXT("lettere"), ValdorsoRegistro::ProblemaFirma(TEXT("100,700 ab,500 180,720 220,480"), true).IsEmpty());
	TestFalse(TEXT("decimali"), ValdorsoRegistro::ProblemaFirma(TEXT("100,700 1.5,500 180,720 220,480"), true).IsEmpty());
	TestFalse(TEXT("troppo corta"), ValdorsoRegistro::ProblemaFirma(TEXT("100,700 140,500"), true).IsEmpty());
	FString Enorme;
	for (int32 i = 0; i < ValdorsoRegistro::MassimoPuntiFirma + 10; ++i)
	{
		Enorme += FString::Printf(TEXT("%d,%d "), i % 1000, (i * 7) % 1000);
	}
	TestFalse(TEXT("troppi punti"), ValdorsoRegistro::ProblemaFirma(Enorme, true).IsEmpty());

	// La firma conta per le bozze: cambiarla vuol dire salvare di nuovo.
	FValdorsoRegistro A;
	FValdorsoRegistro B;
	B.Firma = Buona;
	TestFalse(TEXT("firma diversa, bozza diversa"), ValdorsoRegistro::StesseRisposte(A, B));
	return true;
}

// Passo 4.2a (05/10): quello che serve alla schermata del Registro (dadi di una pagina, bozze, pagina da riaprire).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestRegistroPagine, "Valdorso.Registro.Pagine", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestRegistroPagine::RunTest(const FString& Parameters)
{
	using ValdorsoRegistro::EDomanda;

	// Un registro nuovo riparte dalla prima pagina; senza l'età anche se il sesso c'è.
	FValdorsoRegistro Nuovo;
	TestTrue(TEXT("nuovo: si parte da Chi sei"), ValdorsoRegistro::PrimaMancante(Nuovo) == EDomanda::Sesso);
	Nuovo.Sesso = TEXT("donna");
	TestTrue(TEXT("senza età: ancora Chi sei"), ValdorsoRegistro::PrimaMancante(Nuovo) == EDomanda::Sesso);
	Nuovo.Eta = 30;
	TestTrue(TEXT("con sesso ed età: la fede"), ValdorsoRegistro::PrimaMancante(Nuovo) == EDomanda::Fede);

	// Tutto riempito: non manca niente.
	FValdorsoRegistro Pieno;
	FRandomStream Dadi(2026);
	ValdorsoRegistro::Casuale(Pieno, Dadi, true);
	TestTrue(TEXT("pieno: non manca niente"), ValdorsoRegistro::PrimaMancante(Pieno) == EDomanda::Numero);
	Pieno.Paura.Empty();
	TestTrue(TEXT("manca la paura"), ValdorsoRegistro::PrimaMancante(Pieno) == EDomanda::Paura);

	// I dadi di una pagina: sempre una risposta valida, e diversa da quella di prima.
	for (int32 Giro = 0; Giro < 50; ++Giro)
	{
		const FString Prima = Pieno.Mestiere;
		ValdorsoRegistro::CasualeUna(Pieno, EDomanda::Mestiere, Dadi);
		TestFalse(TEXT("dadi: il mestiere cambia"), Pieno.Mestiere == Prima);
		TestFalse(TEXT("dadi: un mestiere vero"), ValdorsoRegistro::Testo(EDomanda::Mestiere, Pieno.Mestiere, Pieno.Sesso).IsEmpty());
		const FString PrimaOnesta = Pieno.Onesta;
		ValdorsoRegistro::CasualeUna(Pieno, EDomanda::Onesta, Dadi);
		TestFalse(TEXT("dadi: con due risposte si passa all'altra"), Pieno.Onesta == PrimaOnesta);
	}

	// Le bozze: uguali se le risposte sono uguali; diverse appena cambia una lettera della storia o l'età.
	FValdorsoRegistro Copia = Pieno;
	TestTrue(TEXT("bozze uguali"), ValdorsoRegistro::StesseRisposte(Pieno, Copia));
	Copia.Storia = TEXT("Vengo dal lago.");
	TestFalse(TEXT("storia diversa"), ValdorsoRegistro::StesseRisposte(Pieno, Copia));
	Copia = Pieno;
	Copia.Eta = Pieno.Eta + 1;
	TestFalse(TEXT("età diversa"), ValdorsoRegistro::StesseRisposte(Pieno, Copia));
	Copia = Pieno;
	Copia.Fede = Pieno.Fede == TEXT("solara") ? TEXT("ignar") : TEXT("solara");
	TestFalse(TEXT("fede diversa"), ValdorsoRegistro::StesseRisposte(Pieno, Copia));

	// Ritocchi del 05/10: ogni risposta (tranne sesso e fede) dice cosa porterà nella valle.
	for (int32 i = 0; i < static_cast<int32>(EDomanda::Numero); ++i)
	{
		const EDomanda Quale = static_cast<EDomanda>(i);
		for (const FValdorsoVoceRegistro& Voce : ValdorsoRegistro::Voci(Quale))
		{
			const bool bHa = FCString::Strlen(ValdorsoRegistro::Vantaggio(Quale, Voce.Chiave)) > 0;
			const bool bDeveAvere = Quale != EDomanda::Sesso && Quale != EDomanda::Fede;
			TestEqual(FString::Printf(TEXT("vantaggio di %s"), Voce.Chiave), bHa, bDeveAvere);
		}
	}
	TestTrue(TEXT("nessun vantaggio per una chiave sconosciuta"), FCString::Strlen(ValdorsoRegistro::Vantaggio(EDomanda::Paura, TEXT("ragni"))) == 0);
	return true;
}

// Passo 4.5 (06/10): il filtro della storia (resta nel mondo di Valdorso) e il ricordo pronto per l'inventario.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestRegistroFiltro, "Valdorso.Registro.Filtro", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestRegistroFiltro::RunTest(const FString& Parameters)
{
	auto Va = [](const TCHAR* Testo) { return ValdorsoRegole::ProblemaTestoNelMondo(Testo).IsEmpty(); };

	// Storie buone: accenti, apostrofi, numeri piccoli, parole che contengono un nome vietato ("romano", "europeo").
	for (const TCHAR* Buona : {
		TEXT("Sono nato al passo del Corvo, l'inverno in cui il fiume gelò. Mio padre era un soldato romano di un'altra valle."),
		TEXT("Ho 3 fratelli e 12 pecore. Il mio nome l'ho preso da mia nonna, Èlia."),
		TEXT("Cerco il fabbro che riforgia le spade spezzate: dicono viva oltre il bosco."),
		TEXT("Viaggio da anni con un mercante europeo... no, di un regno lontano. Lo chiamavano Roman il Rosso."),
		TEXT("") })
	{
		TestTrue(FString(TEXT("va bene: ")) + Buona, Va(Buona));
	}
	// Storie da correggere.
	for (const TCHAR* Cattiva : {
		TEXT("Vengo da Roma e ho lasciato la mia famiglia."),
		TEXT("Sono nato in ITALIA, ma cresciuto altrove."),
		TEXT("Arrivo dall’Italia con un sogno."),
		TEXT("Scrivimi a nome.cognome@posta.it per giocare insieme."),
		TEXT("Chiamami al 333 123 4567."),
		TEXT("Ero un guerriero fortissimooooo."),
		TEXT("SONO IL PIU FORTE DI TUTTA LA VALLE E NESSUNO MI BATTE"),
		TEXT("Un cavaliere \U0001F5E1 senza paura."),
		TEXT("Il mio maestro era Gandalf il grigio."),
		TEXT("Pagavo in euro."),
		TEXT("Seguimi su Twitch") })
	{
		TestFalse(FString(TEXT("da correggere: ")) + Cattiva, Va(Cattiva));
	}

	// Il registro intero: una storia del mondo reale non si firma (e il messaggio parla della storia).
	FRandomStream Dadi(4512);
	FValdorsoRegistro Pieno;
	ValdorsoRegistro::Casuale(Pieno, Dadi, true);
	Pieno.Racconto = ValdorsoRegistro::ComponiRacconto(Pieno, TEXT("Aldo"));
	Pieno.Firma = ValdorsoRegistro::FirmaColNome;
	Pieno.Storia = TEXT("Ho combattuto a Milano.");
	const FString Motivo = ValdorsoRegistro::Problema(Pieno, true);
	TestTrue(TEXT("storia del mondo reale rifiutata"), Motivo.StartsWith(TEXT("Nella storia")));
	Pieno.Storia = TEXT("Ho combattuto al guado del Lupo, tra il 1200 e il 1300 della valle.");
	TestTrue(TEXT("storia della valle accettata"), ValdorsoRegistro::Problema(Pieno, true).IsEmpty());

	// Il nome del personaggio non conta: un colono di nome "Roma" può firmare (il racconto lo nomina).
	FValdorsoRegistro Omonimo = Pieno;
	Omonimo.Racconto = ValdorsoRegistro::ComponiRacconto(Omonimo, TEXT("Roma"));
	Omonimo.Storia = TEXT("Mi chiamo Roma, come la nonna.");
	TestTrue(TEXT("il proprio nome va bene"), ValdorsoRegistro::Problema(Omonimo, true, TEXT("Roma")).IsEmpty());
	TestFalse(TEXT("ma solo il proprio"), ValdorsoRegole::ProblemaTestoNelMondo(TEXT("Vengo da Milano."), TEXT("Roma")).IsEmpty());

	// Nessun racconto scritto dal sacerdote deve mai essere rifiutato dal filtro (altrimenti non si firmerebbe).
	for (int32 i = 0; i < 300; ++i)
	{
		FValdorsoRegistro Prova;
		ValdorsoRegistro::Casuale(Prova, Dadi, true);
		const FString Racconto = ValdorsoRegistro::ComponiRacconto(Prova, i % 2 ? TEXT("Livia") : TEXT("Aldo"));
		const FString Difetto = ValdorsoRegole::ProblemaTestoNelMondo(Racconto);
		if (!Difetto.IsEmpty())
		{
			AddError(FString::Printf(TEXT("racconto rifiutato (%s): %s"), *Difetto, *Racconto));
			break;
		}
	}

	// Ogni ricordo del catalogo ha il suo oggetto per l'inventario, con un nome diverso dagli altri.
	TSet<FName> Visti;
	for (const FValdorsoVoceRegistro& Voce : ValdorsoRegistro::Voci(ValdorsoRegistro::EDomanda::Ricordo))
	{
		const FValdorsoOggettoRicordo Oggetto = ValdorsoRegistro::OggettoDelRicordo(Voce.Chiave);
		TestFalse(FString(TEXT("oggetto per ")) + Voce.Chiave, Oggetto.Id.IsNone());
		TestTrue(FString(TEXT("nome e descrizione per ")) + Voce.Chiave, FCString::Strlen(Oggetto.Nome) > 0 && FCString::Strlen(Oggetto.Descrizione) > 0);
		TestFalse(FString(TEXT("oggetto non ripetuto: ")) + Voce.Chiave, Visti.Contains(Oggetto.Id));
		Visti.Add(Oggetto.Id);
	}
	TestTrue(TEXT("chiave sconosciuta: nessun oggetto"), ValdorsoRegistro::OggettoDelRicordo(TEXT("drago")).Id.IsNone());
	return true;
}

// Passo 4.4 (06/10): l'aspetto del colono, la parte dei dati (catalogo, controlli del server, dadi).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestAspetto, "Valdorso.Registro.Aspetto", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestAspetto::RunTest(const FString& Parameters)
{
	// Il catalogo: nomi unici, ogni scelta ha almeno un valore, il valore di partenza è valido.
	TSet<FString> Nomi;
	for (const FValdorsoVoceAspetto& Voce : ValdorsoAspetto::Voci())
	{
		TestFalse(FString(TEXT("nome ripetuto: ")) + Voce.Id, Nomi.Contains(Voce.Id));
		Nomi.Add(Voce.Id);
		TestTrue(FString(TEXT("scelte per tutti: ")) + Voce.Id, ValdorsoAspetto::Possibili(Voce, TEXT("uomo")) >= 1 && ValdorsoAspetto::Possibili(Voce, TEXT("donna")) >= 1);
		TestTrue(FString(TEXT("partenza valida: ")) + Voce.Id, Voce.Predefinito < ValdorsoAspetto::Possibili(Voce, TEXT("donna")));
	}
	TestTrue(TEXT("una ventina di voci"), ValdorsoAspetto::Voci().Num() >= 15 && ValdorsoAspetto::Voci().Num() <= 64);

	// Non scelto: va bene, e vale come quello di partenza.
	FValdorsoAspetto Vuoto;
	TestTrue(TEXT("non scelto va bene"), ValdorsoAspetto::Problema(Vuoto, TEXT("donna")).IsEmpty());
	TestEqual(TEXT("cursore nel mezzo"), ValdorsoAspetto::Cursore(Vuoto, TEXT("Mascella")), 0.f);
	TestEqual(TEXT("prima testa"), static_cast<int32>(ValdorsoAspetto::Valore(Vuoto, TEXT("Testa"))), 0);

	// Imposta e Cursore: gli estremi diventano -1 e 1.
	FValdorsoAspetto Mio;
	ValdorsoAspetto::Imposta(Mio, TEXT("NasoLunghezza"), 255);
	ValdorsoAspetto::Imposta(Mio, TEXT("Altezza"), 0);
	TestFalse(TEXT("dopo Imposta è scelto"), ValdorsoAspetto::NonScelto(Mio));
	TestTrue(TEXT("naso al massimo"), FMath::IsNearlyEqual(ValdorsoAspetto::Cursore(Mio, TEXT("NasoLunghezza")), 1.f));
	TestTrue(TEXT("altezza al minimo"), FMath::IsNearlyEqual(ValdorsoAspetto::Cursore(Mio, TEXT("Altezza")), -1.f, 0.01f));
	TestTrue(TEXT("valido"), ValdorsoAspetto::Problema(Mio, TEXT("uomo")).IsEmpty());
	TestFalse(TEXT("scelto non è uguale a non scelto"), ValdorsoAspetto::Uguali(Mio, Vuoto));

	// La barba solo per gli uomini; Adatta la toglie cambiando sesso.
	ValdorsoAspetto::Imposta(Mio, TEXT("Barba"), 3);
	TestTrue(TEXT("barba per un uomo"), ValdorsoAspetto::Problema(Mio, TEXT("uomo")).IsEmpty());
	TestFalse(TEXT("niente barba per una donna"), ValdorsoAspetto::Problema(Mio, TEXT("donna")).IsEmpty());
	FValdorsoAspetto Lei = Mio;
	ValdorsoAspetto::Adatta(Lei, TEXT("donna"));
	TestTrue(TEXT("adattato per una donna"), ValdorsoAspetto::Problema(Lei, TEXT("donna")).IsEmpty());
	TestTrue(TEXT("il resto resta"), FMath::IsNearlyEqual(ValdorsoAspetto::Cursore(Lei, TEXT("NasoLunghezza")), 1.f));

	// Il server non si fida: versione sbagliata, valori in meno, una scelta che non c'è.
	FValdorsoAspetto Rotto = Mio;
	Rotto.Versione = 99;
	TestFalse(TEXT("versione sbagliata"), ValdorsoAspetto::Problema(Rotto, TEXT("uomo")).IsEmpty());
	Rotto = Mio;
	Rotto.Valori.Pop();
	TestFalse(TEXT("un valore in meno"), ValdorsoAspetto::Problema(Rotto, TEXT("uomo")).IsEmpty());
	Rotto = Mio;
	Rotto.Valori[ValdorsoAspetto::Indice(TEXT("Testa"))] = 250;
	TestFalse(TEXT("una testa che non c'è"), ValdorsoAspetto::Problema(Rotto, TEXT("uomo")).IsEmpty());

	// I dadi del destino: sempre validi, per tutti e due i sessi, e diversi tra loro.
	FRandomStream Dadi(606);
	int32 Diversi = 0;
	FValdorsoAspetto Prima;
	for (int32 i = 0; i < 200; ++i)
	{
		const FString Sesso = i % 2 ? TEXT("donna") : TEXT("uomo");
		FValdorsoAspetto Caso;
		ValdorsoAspetto::Casuale(Caso, Sesso, Dadi);
		if (!ValdorsoAspetto::Problema(Caso, Sesso).IsEmpty())
		{
			AddError(FString::Printf(TEXT("aspetto a caso non valido per %s"), *Sesso));
			break;
		}
		Diversi += ValdorsoAspetto::Uguali(Caso, Prima) ? 0 : 1;
		Prima = Caso;
	}
	TestEqual(TEXT("i dadi cambiano sempre qualcosa"), Diversi, 200);

	// I segni (cicatrici, tatuaggi, segni particolari): la prima scelta è "nessuno", e i dadi li danno di rado.
	TestEqual(TEXT("senza cicatrice all'inizio"), static_cast<int32>(ValdorsoAspetto::Valore(FValdorsoAspetto(), TEXT("Cicatrice"))), 0);
	int32 ConTatuaggio = 0;
	for (int32 i = 0; i < 400; ++i)
	{
		FValdorsoAspetto Caso;
		ValdorsoAspetto::Casuale(Caso, TEXT("donna"), Dadi);
		ConTatuaggio += ValdorsoAspetto::Valore(Caso, TEXT("Tatuaggio")) != 0 ? 1 : 0;
	}
	TestTrue(TEXT("tatuaggi rari ma presenti"), ConTatuaggio > 10 && ConTatuaggio < 120);

	// Nel registro: i dadi riempiono anche l'aspetto, e un aspetto rotto non si firma.
	FValdorsoRegistro Registro;
	ValdorsoRegistro::Casuale(Registro, Dadi, true);
	Registro.Firma = ValdorsoRegistro::FirmaColNome;
	TestFalse(TEXT("i dadi scelgono l'aspetto"), ValdorsoAspetto::NonScelto(Registro.Aspetto));
	TestTrue(TEXT("registro a caso firmabile"), ValdorsoRegistro::Problema(Registro, true).IsEmpty());
	FValdorsoRegistro Cambiato = Registro;
	ValdorsoAspetto::Imposta(Cambiato.Aspetto, TEXT("Labbra"), static_cast<uint8>(ValdorsoAspetto::Valore(Registro.Aspetto, TEXT("Labbra")) ^ 1));
	TestFalse(TEXT("cambiare l'aspetto è una bozza nuova"), ValdorsoRegistro::StesseRisposte(Registro, Cambiato));
	Cambiato.Aspetto.Versione = 99;
	TestFalse(TEXT("aspetto rotto: non si firma"), ValdorsoRegistro::Problema(Cambiato, true).IsEmpty());

	// (02/11) Il corpo in numeri: altezza e peso credibili, il peso scelto torna (dentro i limiti), più muscoli = più peso.
	FValdorsoAspetto Corpo;
	TestTrue(TEXT("uomo nel mezzo: 178 cm"), FMath::IsNearlyEqual(ValdorsoAspetto::AltezzaCm(Corpo, TEXT("uomo")), 178.f, 0.5f));
	TestTrue(TEXT("donna nel mezzo: 165 cm"), FMath::IsNearlyEqual(ValdorsoAspetto::AltezzaCm(Corpo, TEXT("donna")), 165.f, 0.5f));
	const float PesoMezzo = ValdorsoAspetto::PesoKg(Corpo, TEXT("uomo"));
	TestTrue(TEXT("uomo nel mezzo: circa 71 kg"), PesoMezzo > 68.f && PesoMezzo < 74.f);
	ValdorsoAspetto::ImpostaPeso(Corpo, TEXT("uomo"), 80.f);
	TestTrue(TEXT("il peso scelto torna"), FMath::Abs(ValdorsoAspetto::PesoKg(Corpo, TEXT("uomo")) - 80.f) < 1.f);
	ValdorsoAspetto::ImpostaPeso(Corpo, TEXT("uomo"), 500.f);
	TestTrue(TEXT("il peso ha un massimo"), ValdorsoAspetto::PesoKg(Corpo, TEXT("uomo")) < 110.f);
	ValdorsoAspetto::ImpostaPeso(Corpo, TEXT("donna"), 1.f);
	TestTrue(TEXT("il peso ha un minimo"), ValdorsoAspetto::PesoKg(Corpo, TEXT("donna")) > 35.f);
	FValdorsoAspetto Forte;
	ValdorsoAspetto::Imposta(Forte, TEXT("Muscoli"), 255);
	TestTrue(TEXT("più muscoli, più peso"), ValdorsoAspetto::PesoKg(Forte, TEXT("uomo")) > PesoMezzo);
	return true;
}

// (09/11, v0.1.4 passo 4.2) Il gioco da solo: l'account locale nasce attivo, da giocatore, con il suo nome e un Id suo
// (che non si confonde con quelli del server); due account nuovi hanno Id diversi.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestAccountSolo, "Valdorso.Account.Solo", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestAccountSolo::RunTest(const FString& Parameters)
{
	const FValdorsoAccount Uno = UValdorsoArchivista::NuovoAccountSolo(1000);
	const FValdorsoAccount Due = UValdorsoArchivista::NuovoAccountSolo(1000);
	TestEqual(TEXT("il nome"), Uno.Nome, FString(UValdorsoArchivista::NomeAccountSolo));
	TestEqual(TEXT("la chiave in minuscolo"), Uno.NomeChiave, FString(UValdorsoArchivista::NomeAccountSolo).ToLower());
	TestTrue(TEXT("un Id da gioco da solo"), Uno.Id.StartsWith(TEXT("solo-")));
	TestNotEqual(TEXT("Id diversi"), Uno.Id, Due.Id);
	TestTrue(TEXT("attivo"), Uno.Stato == EValdorsoStatoAccount::Attivo);
	TestTrue(TEXT("da giocatore, non da staff"), Uno.Ruolo == EValdorsoRuolo::Giocatore);
	TestEqual(TEXT("nato adesso"), Uno.CreatoIl, static_cast<int64>(1000));
	return true;
}

// ------------------------------------------------------------------------------------------------
// (30/11, v0.2.8 voce 2) L'email dell'account
// ------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FValdorsoTestEmail, "Valdorso.Regole.Email", ValdorsoTestAccount::Bandiere)
bool FValdorsoTestEmail::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("email normale"), UValdorsoArchivista::EmailValida(TEXT("valdorsogame@gmail.com")));
	TestTrue(TEXT("con punto e segno piu'"), UValdorsoArchivista::EmailValida(TEXT("fra.colono+valle@esempio.it")));
	TestFalse(TEXT("senza chiocciola"), UValdorsoArchivista::EmailValida(TEXT("valdorsogame.gmail.com")));
	TestFalse(TEXT("due chiocciole"), UValdorsoArchivista::EmailValida(TEXT("a@b@esempio.it")));
	TestFalse(TEXT("niente prima della chiocciola"), UValdorsoArchivista::EmailValida(TEXT("@esempio.it")));
	TestFalse(TEXT("dominio senza punto"), UValdorsoArchivista::EmailValida(TEXT("fra@localhost")));
	TestFalse(TEXT("con uno spazio"), UValdorsoArchivista::EmailValida(TEXT("fra colono@esempio.it")));
	TestFalse(TEXT("due punti di fila"), UValdorsoArchivista::EmailValida(TEXT("fra@esempio..it")));
	TestFalse(TEXT("vuota"), UValdorsoArchivista::EmailValida(FString()));
	TestEqual(TEXT("mascherata"), UValdorsoArchivista::Mascherata(TEXT("valdorsogame@gmail.com")), FString(TEXT("v***@gmail.com")));
	TestEqual(TEXT("mascherata di una non email"), UValdorsoArchivista::Mascherata(TEXT("niente")), FString());
	// Il codice di 6 cifre usa la stessa impronta dei codici di recupero: le cifre restano cifre.
	TestEqual(TEXT("6 cifre normalizzate"), ValdorsoRegole::NormalizzaCodiceRecupero(TEXT(" 123 456 ")), FString(TEXT("123456")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
