// Valdorso - Il launcher: la segnalazione dei crash (v0.2.8 voce 3, launcher 1.4). Scritto da Claude l'30/11/2026.
//
// "Se il gioco si chiude da solo, il launcher propone di mandare la segnalazione" (roadmap 0.2.8).
// Come se ne accorge: ogni volta che il gioco si chiude bene, Unreal scrive in fondo al suo registro
// (Gioco\Valdorso\Saved\Logs\Valdorso.log) la riga "Log file closed". Se quella riga manca e il gioco non è aperto,
// l'ultima volta si è chiuso da solo. Se in Saved\Crashes c'è la cartella del crash di quella sessione (il suo nome è
// scritto in cima al registro: "Session CrashGUID"), è un crash vero, e lì c'è anche il punto dove si è fermato.
// Quando se ne accorge: all'apertura del launcher (dopo aver letto il manifesto) e, se il launcher è rimasto aperto,
// appena il gioco si chiude.
// Cosa manda (solo se il giocatore preme "Manda"): la versione, il tipo (crash o chiusura), l'errore e il punto dove si
// è fermato, le ultime 400 righe del registro del gioco, che PC è (Windows, processore, memoria, scheda video) e due
// righe scritte dal giocatore. Niente minidump (dentro c'è la memoria del gioco), niente immagini, niente password.
// Dal registro toglie le email, il nome dell'utente di Windows nei percorsi (C:\Users\***) e il nome del PC.
// Dove: POST a http://<server>:7780/segnalazione (ValdorsoStatoMondo.cpp), che la salva in Saved\CrashGiocatori.
// Se il server non risponde, la tiene da parte (cache\Segnalazioni) e riprova alla prossima apertura.
// Ogni sessione si propone una volta sola (cache\segnalazioni_viste.txt), anche se il giocatore dice "Non ora".

using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Net;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Forms;
using System.Xml;

namespace Valdorso.Launcher
{
    /// <summary>Una chiusura del gioco da segnalare.</summary>
    public class ChiusuraDelGioco
    {
        /// <summary>"crash" (c'è la cartella del crash) o "chiusura" (il registro si ferma senza "Log file closed").</summary>
        public string Tipo = "chiusura";
        /// <summary>Per riconoscere la sessione: la prima riga del registro e il CrashGUID.</summary>
        public string Chiave = "";
        public string CrashGuid = "";
        /// <summary>Quando il registro è stato scritto l'ultima volta (più o meno l'ora della chiusura).</summary>
        public DateTime Quando;
        public string CodaRegistro = "";
        public string InizioRegistro = "";
        public string CartellaCrash = "";
        public Dictionary<string, object> Crash = new Dictionary<string, object>();
    }

    public static class Segnalazioni
    {
        /// <summary>Quante righe del registro si mandano, e al massimo quanto pesano (in caratteri).</summary>
        const int RigheRegistro = 400;
        const int MassimoRegistro = 150 * 1024;
        /// <summary>Le chiusure più vecchie di così non si propongono più.</summary>
        static readonly TimeSpan TroppoVecchia = TimeSpan.FromDays(7);
        /// <summary>Le segnalazioni tenute da parte (server spento): al massimo 5, per 14 giorni.</summary>
        const int MassimoDaParte = 5;
        static readonly TimeSpan DaParteScade = TimeSpan.FromDays(14);

        /// <summary>Le voci di CrashContext.runtime-xml che si mandano (le altre no: ci sono il nome dell'utente e del PC).</summary>
        static readonly string[] VociCrash = new string[]
        {
            "ErrorMessage", "CrashType", "CallStack", "SecondsSinceStart", "IsOOM", "EngineVersion", "BuildVersion",
            "BuildConfiguration", "MemoryStats.TotalPhysicalGB", "Misc.CPUBrand", "Misc.PrimaryGPUBrand",
            "Misc.OSVersionMajor", "Misc.OSVersionMinor", "Misc.NumberOfCores", "Misc.NumberOfCoresIncludingHyperthreads"
        };

        static string FileViste
        {
            get { return Path.Combine(Cartelle.Cache, "segnalazioni_viste.txt"); }
        }

        static string CartellaDaParte
        {
            get { return Path.Combine(Cartelle.Cache, "Segnalazioni"); }
        }

        // ------------------------------------------------------------------------------------ cercare

        /// <summary>Il gioco è aperto adesso? (Valdorso.exe o il suo eseguibile vero dentro Binaries.)</summary>
        public static bool GiocoAperto()
        {
            foreach (string nome in new string[] { "Valdorso", "Valdorso-Win64-Shipping", "Valdorso-Win64-Development", "Valdorso-Win64-Test" })
            {
                try
                {
                    Process[] trovati = Process.GetProcessesByName(nome);
                    bool c = trovati.Length > 0;
                    foreach (Process p in trovati)
                    {
                        p.Dispose();
                    }
                    if (c)
                    {
                        return true;
                    }
                }
                catch (Exception)
                {
                }
            }
            return false;
        }

        /// <summary>L'ultima volta il gioco si è chiuso da solo? Null se no (o se è già stata proposta, o se il gioco è aperto).
        /// cartellaGioco è quella di Valdorso.exe.</summary>
        public static ChiusuraDelGioco Cerca(string cartellaGioco)
        {
            try
            {
                string salvati = Path.Combine(cartellaGioco, "Valdorso", "Saved");
                string registro = Path.Combine(salvati, "Logs", "Valdorso.log");
                FileInfo info = new FileInfo(registro);
                if (!info.Exists || info.Length == 0)
                {
                    return null;
                }
                if (DateTime.Now - info.LastWriteTime > TroppoVecchia)
                {
                    return null;
                }
                if (GiocoAperto())
                {
                    return null;
                }
                string testa = LeggiPezzo(registro, false, 64 * 1024);
                string coda = LeggiPezzo(registro, true, 512 * 1024);
                if (coda.IndexOf("Log file closed", StringComparison.Ordinal) >= 0)
                {
                    return null;
                }
                ChiusuraDelGioco c = new ChiusuraDelGioco();
                c.Quando = info.LastWriteTime;
                string primaRiga = PrimaRiga(testa);
                Match guid = Regex.Match(testa, @"Session CrashGUID\s*>\s*(UECC-[A-Za-z0-9\-]+)");
                c.CrashGuid = guid.Success ? guid.Groups[1].Value : "";
                c.Chiave = primaRiga + "|" + (c.CrashGuid.Length > 0 ? c.CrashGuid : info.LastWriteTimeUtc.Ticks.ToString(CultureInfo.InvariantCulture));
                if (GiaVista(c.Chiave))
                {
                    return null;
                }
                c.CodaRegistro = Pulisci(UltimeRighe(coda, RigheRegistro, MassimoRegistro));
                c.InizioRegistro = Pulisci(RigheDelPC(testa));
                c.CartellaCrash = CartellaDelCrash(Path.Combine(salvati, "Crashes"), c.CrashGuid, info.CreationTime);
                if (c.CartellaCrash.Length > 0)
                {
                    c.Tipo = "crash";
                    c.Crash = LeggiCrash(c.CartellaCrash);
                }
                Registro.Scrivi("segnalazione: il gioco si è chiuso da solo (" + c.Tipo + ", " + c.Quando.ToString("dd/MM HH:mm", CultureInfo.InvariantCulture) +
                    (c.CartellaCrash.Length > 0 ? ", " + Path.GetFileName(c.CartellaCrash) : "") + ")");
                return c;
            }
            catch (Exception e)
            {
                Registro.Scrivi("segnalazione: non riesco a guardare il registro del gioco: " + e.Message);
                return null;
            }
        }

        /// <summary>L'inizio o la fine di un file che può essere ancora aperto da un altro programma.</summary>
        static string LeggiPezzo(string file, bool dallaFine, int quanto)
        {
            using (FileStream f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                long da = dallaFine ? Math.Max(0, f.Length - quanto) : 0;
                int n = (int)Math.Min(quanto, f.Length - da);
                byte[] b = new byte[n];
                f.Seek(da, SeekOrigin.Begin);
                int letti = 0;
                while (letti < n)
                {
                    int r = f.Read(b, letti, n - letti);
                    if (r <= 0)
                    {
                        break;
                    }
                    letti += r;
                }
                string testo = Encoding.UTF8.GetString(b, 0, letti);
                return testo.TrimStart('﻿');
            }
        }

        static string PrimaRiga(string testo)
        {
            int fine = testo.IndexOfAny(new char[] { '\r', '\n' });
            return (fine >= 0 ? testo.Substring(0, fine) : testo).Trim();
        }

        /// <summary>Le ultime righe di un testo, al massimo "caratteri" (la prima, forse tagliata a metà, si butta).</summary>
        public static string UltimeRighe(string testo, int quante, int caratteri)
        {
            string[] righe = testo.Replace("\r\n", "\n").Split('\n');
            int da = Math.Max(1, righe.Length - quante);
            if (righe.Length <= quante)
            {
                da = 0;
            }
            StringBuilder s = new StringBuilder();
            for (int i = da; i < righe.Length; i++)
            {
                s.Append(righe[i]).Append("\r\n");
            }
            string tutto = s.ToString().TrimEnd();
            return tutto.Length > caratteri ? tutto.Substring(tutto.Length - caratteri) : tutto;
        }

        /// <summary>Dall'inizio del registro: le righe che dicono che PC è (scheda video, driver, processore, memoria, Windows).</summary>
        static string RigheDelPC(string testa)
        {
            StringBuilder s = new StringBuilder();
            int quante = 0;
            foreach (string riga in testa.Replace("\r\n", "\n").Split('\n'))
            {
                // (01/12) "Windows" da solo prendeva anche le righe dei .pak (pakchunk5-Windows.pak): ora solo le righe del PC
                if (Regex.IsMatch(riga, @"(Adapter|\bGPU\b|Driver|\bcpu=|CPU Page|Memory|Physical|\bos=|OS Version|\bRHI\b|Feature Level|Shader Model|Monitor|Resolution)", RegexOptions.IgnoreCase)
                    && !Regex.IsMatch(riga, @"(Failed to load|does not exist|\.pak|LogPakFile|LogIoDispatcher|LogPluginManager|LogConfig|LogStreaming)", RegexOptions.IgnoreCase))
                {
                    s.Append(riga.TrimEnd()).Append("\r\n");
                    if (++quante >= 40)
                    {
                        break;
                    }
                }
            }
            return s.ToString().TrimEnd();
        }

        /// <summary>La cartella del crash di quella sessione (Saved\Crashes\UECC-Windows-...); se il nome non c'è, la più
        /// nuova scritta dopo l'apertura del registro. Vuoto se non c'è.</summary>
        static string CartellaDelCrash(string crashes, string guid, DateTime apertoIl)
        {
            if (!Directory.Exists(crashes))
            {
                return "";
            }
            DirectoryInfo migliore = null;
            foreach (DirectoryInfo d in new DirectoryInfo(crashes).GetDirectories())
            {
                if (guid.Length > 0 && d.Name.StartsWith(guid, StringComparison.OrdinalIgnoreCase))
                {
                    return d.FullName;
                }
                if (d.LastWriteTime >= apertoIl.AddMinutes(-1) && (migliore == null || d.LastWriteTime > migliore.LastWriteTime))
                {
                    migliore = d;
                }
            }
            return migliore != null ? migliore.FullName : "";
        }

        /// <summary>Le voci utili di CrashContext.runtime-xml (solo quelle dell'elenco).</summary>
        static Dictionary<string, object> LeggiCrash(string cartella)
        {
            Dictionary<string, object> d = new Dictionary<string, object>();
            try
            {
                string[] file = Directory.GetFiles(cartella, "*.runtime-xml");
                if (file.Length == 0)
                {
                    d["nota"] = "nella cartella del crash non c'è CrashContext.runtime-xml";
                    return d;
                }
                XmlDocument x = new XmlDocument();
                x.XmlResolver = null;
                x.Load(file[0]);
                foreach (string voce in VociCrash)
                {
                    XmlNodeList trovati = x.GetElementsByTagName(voce);
                    if (trovati.Count > 0)
                    {
                        string valore = Pulisci(trovati[0].InnerText.Trim());
                        d[voce] = valore.Length > 16 * 1024 ? valore.Substring(0, 16 * 1024) : valore;
                    }
                }
            }
            catch (Exception e)
            {
                d["nota"] = "CrashContext non letto: " + e.Message;
            }
            return d;
        }

        /// <summary>Toglie dal testo le email, il nome dell'utente di Windows nei percorsi e il nome del PC.</summary>
        public static string Pulisci(string testo)
        {
            if (string.IsNullOrEmpty(testo))
            {
                return testo ?? "";
            }
            string s = Regex.Replace(testo, @"[A-Za-z0-9._%+\-]+@[A-Za-z0-9.\-]+\.[A-Za-z]{2,}", "***@***");
            s = Regex.Replace(s, @"([\\/])(Users|Utenti)([\\/])[^\\/\r\n""']+", "$1$2$3***", RegexOptions.IgnoreCase);
            try
            {
                string pc = Environment.MachineName;
                if (pc.Length >= 3)
                {
                    s = Regex.Replace(s, Regex.Escape(pc), "PC", RegexOptions.IgnoreCase);
                }
            }
            catch (Exception)
            {
            }
            return s;
        }

        // ------------------------------------------------------------------------------------ preparare

        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Auto)]
        class StatoMemoria
        {
            public uint dwLength;
            public uint dwMemoryLoad;
            public ulong ullTotalPhys;
            public ulong ullAvailPhys;
            public ulong ullTotalPageFile;
            public ulong ullAvailPageFile;
            public ulong ullTotalVirtual;
            public ulong ullAvailVirtual;
            public ulong ullAvailExtendedVirtual;

            public StatoMemoria()
            {
                dwLength = (uint)Marshal.SizeOf(typeof(StatoMemoria));
            }
        }

        [DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
        [return: MarshalAs(UnmanagedType.Bool)]
        static extern bool GlobalMemoryStatusEx([In, Out] StatoMemoria buffer);

        static double MemoriaGB()
        {
            try
            {
                StatoMemoria m = new StatoMemoria();
                if (GlobalMemoryStatusEx(m))
                {
                    return Math.Round(m.ullTotalPhys / (1024.0 * 1024.0 * 1024.0), 1);
                }
            }
            catch (Exception)
            {
            }
            return 0;
        }

        /// <summary>La segnalazione pronta da mandare (la stessa che si mostra con "Guarda cosa si manda").</summary>
        public static Dictionary<string, object> Prepara(ChiusuraDelGioco c, string nota, string versioneGioco)
        {
            Dictionary<string, object> d = new Dictionary<string, object>();
            d["gioco"] = "Valdorso";
            d["tipo"] = c.Tipo;
            d["versione"] = versioneGioco ?? "";
            d["launcher"] = Info.Versione;
            d["quando"] = c.Quando.ToUniversalTime().ToString("yyyy-MM-ddTHH:mm:ssZ", CultureInfo.InvariantCulture);
            d["sessione"] = c.CrashGuid;
            string n = Pulisci((nota ?? "").Trim());
            d["nota"] = n.Length > 1000 ? n.Substring(0, 1000) : n;
            Dictionary<string, object> pc = new Dictionary<string, object>();
            pc["windows"] = Environment.OSVersion.VersionString;
            pc["64bit"] = Environment.Is64BitOperatingSystem;
            pc["processori"] = Environment.ProcessorCount;
            pc["memoria_gb"] = MemoriaGB();
            d["pc"] = pc;
            d["crash"] = c.Crash;
            d["inizio_registro"] = c.InizioRegistro;
            d["registro"] = c.CodaRegistro;
            return d;
        }

        /// <summary>Come la si fa vedere al giocatore prima di mandarla: in chiaro, una voce per riga.</summary>
        public static string InChiaro(Dictionary<string, object> d)
        {
            StringBuilder s = new StringBuilder();
            s.Append("Questo è tutto quello che si manda al server della valle.\r\n\r\n");
            foreach (KeyValuePair<string, object> v in d)
            {
                Dictionary<string, object> dentro = v.Value as Dictionary<string, object>;
                string testo = v.Value as string;
                if (dentro != null)
                {
                    s.Append(v.Key).Append(":\r\n");
                    foreach (KeyValuePair<string, object> w in dentro)
                    {
                        s.Append("    ").Append(w.Key).Append(": ").Append(Convert.ToString(w.Value, CultureInfo.InvariantCulture).Replace("\n", "\n        ")).Append("\r\n");
                    }
                }
                else if (testo != null && testo.IndexOf('\n') >= 0)
                {
                    s.Append("--- ").Append(v.Key).Append(" ---\r\n").Append(testo).Append("\r\n--- fine ").Append(v.Key).Append(" ---\r\n");
                }
                else
                {
                    s.Append(v.Key).Append(": ").Append(Convert.ToString(v.Value, CultureInfo.InvariantCulture)).Append("\r\n");
                }
            }
            return s.ToString();
        }

        // ------------------------------------------------------------------------------------ mandare

        /// <summary>"http://host:7780/segnalazione" dall'indirizzo della pagina dello stato. Vuoto se non c'è.</summary>
        public static string Indirizzo(string paginaStato)
        {
            string p = (paginaStato ?? "").Trim();
            if (p.Length == 0)
            {
                return "";
            }
            try
            {
                Uri u = new Uri(p);
                return u.GetLeftPart(UriPartial.Authority) + "/segnalazione";
            }
            catch (Exception)
            {
                return "";
            }
        }

        /// <summary>Esito di un invio: Fatto (con il numero), Rifiutata (il server non la vuole: inutile riprovare) o
        /// NonArrivata (server spento o rete: si tiene da parte).</summary>
        public enum Esito
        {
            Fatto,
            Rifiutata,
            NonArrivata
        }

        public static Esito Manda(string indirizzo, string json, out string risposta)
        {
            risposta = "";
            if (indirizzo.Length == 0)
            {
                risposta = "non so l'indirizzo del server";
                return Esito.NonArrivata;
            }
            try
            {
                byte[] corpo = new UTF8Encoding(false).GetBytes(json);
                HttpWebRequest r = (HttpWebRequest)WebRequest.Create(indirizzo);
                r.Method = "POST";
                r.ContentType = "application/json; charset=utf-8";
                r.UserAgent = Rete.Agente;
                r.Timeout = 15000;
                r.ReadWriteTimeout = 15000;
                r.ContentLength = corpo.Length;
                // il server di Unreal non sa che farsene di "Expect: 100-continue": il corpo va mandato subito
                r.ServicePoint.Expect100Continue = false;
                using (Stream fuori = r.GetRequestStream())
                {
                    fuori.Write(corpo, 0, corpo.Length);
                }
                using (HttpWebResponse h = (HttpWebResponse)r.GetResponse())
                using (StreamReader l = new StreamReader(h.GetResponseStream(), Encoding.UTF8))
                {
                    Dictionary<string, object> d = Json.Leggi(l.ReadToEnd());
                    risposta = Json.Testo(d, "numero", "");
                    return Esito.Fatto;
                }
            }
            catch (WebException e)
            {
                HttpWebResponse h = e.Response as HttpWebResponse;
                if (h == null)
                {
                    risposta = e.Message;
                    return Esito.NonArrivata;
                }
                int codice = (int)h.StatusCode;
                try
                {
                    using (StreamReader l = new StreamReader(h.GetResponseStream(), Encoding.UTF8))
                    {
                        risposta = Json.Testo(Json.Leggi(l.ReadToEnd()), "motivo", "");
                    }
                }
                catch (Exception)
                {
                }
                if (risposta.Length == 0)
                {
                    risposta = "il server risponde " + codice;
                }
                h.Close();
                // 404: il server è più vecchio e la pagina non c'è ancora; 429 e 5xx: più tardi. Si riprova.
                return (codice == 404 || codice == 429 || codice >= 500) ? Esito.NonArrivata : Esito.Rifiutata;
            }
            catch (Exception e)
            {
                risposta = e.Message;
                return Esito.NonArrivata;
            }
        }

        /// <summary>Tiene da parte una segnalazione che non è arrivata (al massimo 5: le più vecchie si buttano).</summary>
        public static void MettiDaParte(string json)
        {
            try
            {
                Directory.CreateDirectory(CartellaDaParte);
                string nome = "Segnalazione_" + DateTime.Now.ToString("yyyyMMdd_HHmmss", CultureInfo.InvariantCulture) + ".json";
                File.WriteAllText(Path.Combine(CartellaDaParte, nome), json, new UTF8Encoding(false));
                FileInfo[] tutte = new DirectoryInfo(CartellaDaParte).GetFiles("Segnalazione_*.json");
                Array.Sort(tutte, delegate(FileInfo a, FileInfo b) { return b.LastWriteTimeUtc.CompareTo(a.LastWriteTimeUtc); });
                for (int i = MassimoDaParte; i < tutte.Length; i++)
                {
                    tutte[i].Delete();
                }
            }
            catch (Exception e)
            {
                Registro.Scrivi("segnalazione non tenuta da parte: " + e.Message);
            }
        }

        public static string CartellaDaParteVisibile
        {
            get { return CartellaDaParte; }
        }

        /// <summary>Riprova a mandare quelle tenute da parte (in un filo a parte: aspetta la rete). Quante ne sono arrivate.</summary>
        public static int RiprovaQuelleDaParte(string indirizzo)
        {
            int arrivate = 0;
            try
            {
                if (indirizzo.Length == 0 || !Directory.Exists(CartellaDaParte))
                {
                    return 0;
                }
                foreach (FileInfo f in new DirectoryInfo(CartellaDaParte).GetFiles("Segnalazione_*.json"))
                {
                    if (DateTime.UtcNow - f.LastWriteTimeUtc > DaParteScade)
                    {
                        f.Delete();
                        continue;
                    }
                    string risposta;
                    Esito e = Manda(indirizzo, File.ReadAllText(f.FullName, Encoding.UTF8), out risposta);
                    if (e == Esito.NonArrivata)
                    {
                        Registro.Scrivi("segnalazione tenuta da parte, ancora non arrivata: " + risposta);
                        break;
                    }
                    Registro.Scrivi("segnalazione tenuta da parte " + (e == Esito.Fatto ? "arrivata: " : "rifiutata dal server: ") + risposta);
                    f.Delete();
                    if (e == Esito.Fatto)
                    {
                        arrivate++;
                    }
                }
            }
            catch (Exception e)
            {
                Registro.Scrivi("segnalazioni tenute da parte: " + e.Message);
            }
            return arrivate;
        }

        // ------------------------------------------------------------------------------------ già viste

        static bool GiaVista(string chiave)
        {
            try
            {
                if (File.Exists(FileViste))
                {
                    foreach (string riga in File.ReadAllLines(FileViste, Encoding.UTF8))
                    {
                        if (riga == chiave)
                        {
                            return true;
                        }
                    }
                }
            }
            catch (Exception)
            {
            }
            return false;
        }

        /// <summary>Questa chiusura non si propone più (si tengono le ultime 50).</summary>
        public static void SegnaVista(string chiave)
        {
            try
            {
                List<string> righe = new List<string>();
                if (File.Exists(FileViste))
                {
                    righe.AddRange(File.ReadAllLines(FileViste, Encoding.UTF8));
                }
                righe.Add(chiave.Replace("\r", " ").Replace("\n", " "));
                if (righe.Count > 50)
                {
                    righe.RemoveRange(0, righe.Count - 50);
                }
                File.WriteAllLines(FileViste, righe.ToArray(), new UTF8Encoding(false));
            }
            catch (Exception e)
            {
                Registro.Scrivi("segnalazioni viste non salvate: " + e.Message);
            }
        }
    }

    /// <summary>La finestrella "Valdorso si è chiuso da solo": nota del giocatore, Manda / Guarda cosa si manda / Non ora.</summary>
    public class FinestraSegnalazione : Form
    {
        static readonly Color Fondo = Color.FromArgb(21, 17, 13);
        static readonly Color Casella = Color.FromArgb(32, 26, 20);
        static readonly Color Oro = Color.FromArgb(212, 175, 55);
        static readonly Color Pergamena = Color.FromArgb(232, 217, 181);
        static readonly Color Secondario = Color.FromArgb(201, 185, 154);
        static readonly Color PulsanteSopra = Color.FromArgb(58, 44, 31);

        readonly TextBox nota;
        readonly Func<string, string> anteprima;

        /// <summary>Quello che il giocatore ha scritto.</summary>
        public string Nota
        {
            get { return nota.Text; }
        }

        /// <summary>anteprima: dalla nota, il testo in chiaro di quello che si manda.</summary>
        public FinestraSegnalazione(ChiusuraDelGioco c, float S, FontFamily titolo, FontFamily testo, Func<string, string> anteprima)
        {
            this.anteprima = anteprima;
            Text = "Valdorso";
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            MinimizeBox = false;
            ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent;
            BackColor = Fondo;
            ForeColor = Pergamena;
            ClientSize = new Size((int)(600 * S), (int)(430 * S));
            int m = (int)(24 * S);
            int larga = ClientSize.Width - 2 * m;

            Label t = new Label();
            t.Text = c.Tipo == "crash" ? "Valdorso si è chiuso da solo" : "Valdorso si è chiuso all'improvviso";
            t.Font = new Font(titolo, 17 * S, FontStyle.Regular, GraphicsUnit.Pixel);
            t.ForeColor = Oro;
            t.AutoSize = false;
            t.SetBounds(m, m, larga, (int)(30 * S));
            Controls.Add(t);

            Label spiega = new Label();
            spiega.Text = "È successo il " + c.Quando.ToString("dd/MM", CultureInfo.InvariantCulture) + " alle " + c.Quando.ToString("HH:mm", CultureInfo.InvariantCulture) +
                ". Se vuoi, mandiamo una segnalazione a chi fa il gioco: ci aiuta a trovare il guasto.\r\n\r\n" +
                "Dentro ci sono la versione, " + (c.Tipo == "crash" ? "l'errore e il punto dove il gioco si è fermato, " : "") +
                "le ultime righe del registro del gioco e che PC è (Windows, processore, memoria, scheda video). " +
                "Niente password, niente immagini, niente file tuoi.";
            spiega.Font = new Font(testo, 15 * S, FontStyle.Regular, GraphicsUnit.Pixel);
            spiega.ForeColor = Pergamena;
            spiega.AutoSize = false;
            spiega.SetBounds(m, m + (int)(40 * S), larga, (int)(150 * S));
            Controls.Add(spiega);

            Label chiedi = new Label();
            chiedi.Text = "Cosa stavi facendo? (se te lo ricordi; puoi anche lasciarlo vuoto)";
            chiedi.Font = new Font(testo, 14 * S, FontStyle.Italic, GraphicsUnit.Pixel);
            chiedi.ForeColor = Secondario;
            chiedi.AutoSize = false;
            chiedi.SetBounds(m, m + (int)(196 * S), larga, (int)(22 * S));
            Controls.Add(chiedi);

            nota = new TextBox();
            nota.Multiline = true;
            nota.MaxLength = 1000;
            nota.ScrollBars = ScrollBars.Vertical;
            nota.BackColor = Casella;
            nota.ForeColor = Pergamena;
            nota.BorderStyle = BorderStyle.FixedSingle;
            nota.Font = new Font(testo, 15 * S, FontStyle.Regular, GraphicsUnit.Pixel);
            nota.SetBounds(m, m + (int)(222 * S), larga, (int)(90 * S));
            Controls.Add(nota);

            int alto = (int)(38 * S);
            int y = ClientSize.Height - m - alto;
            Button manda = Pulsante("Manda", testo, S, true);
            manda.SetBounds(ClientSize.Width - m - (int)(130 * S), y, (int)(130 * S), alto);
            manda.DialogResult = DialogResult.OK;
            Controls.Add(manda);

            Button no = Pulsante("Non ora", testo, S, false);
            no.SetBounds(ClientSize.Width - m - (int)(250 * S), y, (int)(110 * S), alto);
            no.DialogResult = DialogResult.Cancel;
            Controls.Add(no);

            Button guarda = Pulsante("Guarda cosa si manda", testo, S, false);
            guarda.SetBounds(m, y, (int)(210 * S), alto);
            guarda.Click += delegate { MostraAnteprima(S, testo); };
            Controls.Add(guarda);

            AcceptButton = null; // Invio va a capo nella nota
            CancelButton = no;
        }

        static Button Pulsante(string scritta, FontFamily f, float S, bool principale)
        {
            Button b = new Button();
            b.Text = scritta;
            b.FlatStyle = FlatStyle.Flat;
            b.FlatAppearance.BorderColor = principale ? Oro : Secondario;
            b.FlatAppearance.MouseOverBackColor = PulsanteSopra;
            b.FlatAppearance.MouseDownBackColor = PulsanteSopra;
            b.BackColor = Fondo;
            b.ForeColor = principale ? Oro : Pergamena;
            b.Font = new Font(f, 15 * S, principale ? FontStyle.Bold : FontStyle.Regular, GraphicsUnit.Pixel);
            b.Cursor = Cursors.Hand;
            return b;
        }

        void MostraAnteprima(float S, FontFamily testo)
        {
            using (Form f = new Form())
            {
                f.Text = "Valdorso — cosa si manda";
                f.StartPosition = FormStartPosition.CenterParent;
                f.ClientSize = new Size((int)(760 * S), (int)(520 * S));
                f.BackColor = Fondo;
                f.ShowInTaskbar = false;
                f.MinimizeBox = false;
                TextBox t = new TextBox();
                t.Multiline = true;
                t.ReadOnly = true;
                t.WordWrap = false;
                t.ScrollBars = ScrollBars.Both;
                t.BackColor = Casella;
                t.ForeColor = Pergamena;
                t.Font = new Font(FontFamily.GenericMonospace, 12 * S, FontStyle.Regular, GraphicsUnit.Pixel);
                t.Dock = DockStyle.Fill;
                t.Text = anteprima(nota.Text);
                t.SelectionStart = 0;
                t.SelectionLength = 0;
                f.Controls.Add(t);
                f.ShowDialog(this);
            }
        }
    }
}
