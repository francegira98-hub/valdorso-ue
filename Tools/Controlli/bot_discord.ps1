# Valdorso - Il bot di Discord (01/12/2026, scritto da Claude; v0.2.8, voce 5 "il bot di Discord con lo stato della valle").
# Non e' un programma di Discord da installare: usa un "webhook", cioe' un indirizzo segreto che Discord da' a un canale
# e che permette solo di scrivere in quel canale. Lo crea Fra e lo salva con "Imposta Discord.cmd" (cifrato da Windows:
# lo legge solo questo utente su questo PC; Claude non lo vede mai, e nel registro non si scrive).
# Cosa fa, ogni minuto:
# 1) LO STATO: tiene nel canale UN solo messaggio e lo corregge (non ne scrive uno nuovo ogni volta): la valle e' sveglia
#    o dorme, l'ora della valle, il tempo, la stagione, quanti coloni ci sono, la notizia dello staff. Legge
#    Saved\Server\StatoMondo.json, che il server riscrive ogni 10 secondi: se e' fermo da piu' di un minuto, la valle dorme.
#    Lo corregge quando cambia qualcosa (coloni, tempo, sveglia o no), e comunque ogni 10 minuti per l'ora.
# 2) IL DIARIO: una volta al giorno pubblica il diario della serata del giorno prima (Saved\Server\Diario, lo scrive il
#    server: ValdorsoDiario.h), solo se nella valle e' passato qualcuno. I giorni sono quelli UTC, come nei file.
# Registro: Saved\Claude\discord.log. Con -Una fa un giro solo e si chiude (per le prove).
# Niente lettere accentate scritte qui dentro: questo file e' in ASCII (PowerShell 5 lo leggerebbe male); i testi con gli
# accenti arrivano dai file del server, letti in UTF-8.
param([switch]$Una)

$base = 'V:\Valdorso\Saved\Server'
$cartella = Join-Path $base 'Discord'
$fileWebhook = Join-Path $cartella 'webhook.xml'
$fileMessaggio = Join-Path $cartella 'stato_messaggio.txt'
$filePubblicati = Join-Path $cartella 'diari_pubblicati.txt'
$fileStato = Join-Path $base 'StatoMondo.json'
$cartellaDiari = Join-Path $base 'Diario'
$registro = 'V:\Valdorso\Saved\Claude\discord.log'
$punto = ' ' + [char]0x00B7 + ' '
$eAccento = [string][char]0x00E8

function Scrivi([string]$testo) {
    $riga = (Get-Date -Format 'dd/MM/yyyy HH:mm:ss') + '  ' + $testo
    Write-Host ('  ' + $riga)
    try { Add-Content -LiteralPath $registro -Value $riga -Encoding UTF8 } catch { }
}

foreach ($c in @($cartella, (Split-Path -Parent $registro))) {
    if (-not (Test-Path -LiteralPath $c)) { New-Item -ItemType Directory -Path $c -Force | Out-Null }
}
# un bot solo alla volta (due scriverebbero due volte): il lucchetto e' un file tenuto aperto finche' questo e' acceso
try { $lucchetto = [System.IO.File]::Open('V:\Valdorso\Saved\Claude\discord.lock', 'OpenOrCreate', 'ReadWrite', 'None') } catch {
    Write-Host '  C''e'' gia'' un bot di Discord acceso. Chiudo questo.'
    Start-Sleep -Seconds 3
    exit 0
}
try { $host.UI.RawUI.WindowTitle = 'Valdorso - bot di Discord (non chiudere mentre il server e'' acceso)' } catch { }
try { [Net.ServicePointManager]::SecurityProtocol = [Net.ServicePointManager]::SecurityProtocol -bor [Net.SecurityProtocolType]::Tls12 } catch { }

if (-not (Test-Path -LiteralPath $fileWebhook)) {
    Scrivi 'ERRORE: manca l''indirizzo del webhook. Prima "Tools\Imposta Discord.cmd".'
    if (-not $Una) { Read-Host 'Premi Invio per chiudere' | Out-Null }
    exit 1
}
try {
    $cred = Import-Clixml -LiteralPath $fileWebhook
    $webhook = $cred.GetNetworkCredential().Password
} catch {
    Scrivi ('ERRORE: non riesco a leggere il webhook (' + $_ + '). Rifai "Tools\Imposta Discord.cmd".')
    if (-not $Una) { Read-Host 'Premi Invio per chiudere' | Out-Null }
    exit 1
}
if ($webhook -notmatch '^https://(ptb\.|canary\.)?discord(app)?\.com/api/webhooks/\d+/[\w\-]+$') {
    Scrivi 'ERRORE: l''indirizzo salvato non e'' un webhook di Discord. Rifai "Tools\Imposta Discord.cmd".'
    if (-not $Una) { Read-Host 'Premi Invio per chiudere' | Out-Null }
    exit 1
}

# Manda a Discord. $metodo POST (messaggio nuovo: torna il suo numero) o PATCH (corregge il messaggio $id).
# Torna il numero del messaggio, oppure '' se non e' andata. L'indirizzo del webhook non si scrive mai nel registro.
function Manda([string]$metodo, [string]$id, [string]$contenuto) {
    if ($contenuto.Length -gt 1900) { $contenuto = $contenuto.Substring(0, 1900) }
    # allowed_mentions vuoto: nessun nome scritto nel diario puo' "chiamare" qualcuno o @everyone
    $corpo = @{ content = $contenuto; allowed_mentions = @{ parse = @() } } | ConvertTo-Json -Depth 4 -Compress
    $byte = [System.Text.Encoding]::UTF8.GetBytes($corpo)
    $dove = $webhook + '?wait=true'
    if ($metodo -eq 'PATCH') { $dove = $webhook + '/messages/' + $id }
    try {
        $r = Invoke-RestMethod -Uri $dove -Method $metodo -Body $byte -ContentType 'application/json; charset=utf-8' -TimeoutSec 20
        if ($r -and $r.id) { return [string]$r.id }
        return $id
    } catch {
        $codice = 0
        try { $codice = [int]$_.Exception.Response.StatusCode } catch { }
        $script:ultimoCodice = $codice
        Scrivi ('Discord non ha preso il messaggio (' + $metodo + ', codice ' + $codice + ')')
        return ''
    }
}

function OraLeggibile([double]$ora) {
    if ($ora -lt 0) { return '' }
    $minuti = [int][Math]::Floor(($ora % 24.0) * 60.0 + 0.001)
    if ($minuti -lt 0) { $minuti = 0 }
    if ($minuti -gt 1439) { $minuti = 1439 }
    return ('{0:00}:{1:00}' -f [int][Math]::Floor($minuti / 60), ($minuti % 60))
}

# Il testo dello stato e la sua "chiave" (quello che, se cambia, fa correggere subito il messaggio).
function LeggiStato() {
    $sveglia = $false
    $s = $null
    try {
        $f = Get-Item -LiteralPath $fileStato -ErrorAction Stop
        if (((Get-Date) - $f.LastWriteTime).TotalSeconds -lt 60) {
            $s = Get-Content -LiteralPath $fileStato -Raw -Encoding UTF8 | ConvertFrom-Json
            if ($s.gioco -eq 'Valdorso') { $sveglia = $true }
        }
    } catch { }
    if (-not $sveglia) {
        return @{ chiave = 'dorme'; testo = "**La valle dorme.**`nIl server non risponde: forse per stanotte ha chiuso. Quando si sveglia lo scrivo qui." }
    }
    if ($s.aperto -eq $false) {
        return @{ chiave = 'chiusa'; testo = ("**La valle " + $eAccento + " chiusa per lavori.**`nLo staff la sta sistemando: riapre presto.") }
    }
    $pezzi = @()
    $ora = OraLeggibile ([double]$s.ora)
    if ($ora) { $pezzi += ('sono le ' + $ora) }
    if ($s.tempo) { $pezzi += ([string]$s.tempo).ToLower() }
    if ($s.stagione) { $pezzi += [string]$s.stagione }
    $coloni = [int]$s.coloni
    if ($coloni -eq 1) { $gente = 'un colono nella valle' } elseif ($coloni -gt 1) { $gente = ('' + $coloni + ' coloni nella valle') } else { $gente = 'nessun colono in giro' }
    if ([int]$s.posti -gt 0) { $gente += (' (' + [int]$s.posti + ' posti)') }
    $testo = '**La valle ' + $eAccento + ' sveglia**' + $punto + 'v' + $s.versione + "`n" + ($pezzi -join $punto) + "`n" + $gente
    if ($s.notizia) { $testo += "`n> " + ([string]$s.notizia).Replace("`n", ' ') }
    return @{ chiave = ('sveglia|' + $coloni + '|' + $s.tempo + '|' + $s.versione + '|' + $s.notizia); testo = $testo }
}

# Il diario di un giorno (data UTC 'yyyy-MM-dd') dal file che il server ha scritto quel giorno. $null se non c'e' o era vuoto.
function LeggiDiario([string]$giorno) {
    $file = Join-Path $cartellaDiari ('Diario_' + $giorno + '.json')
    if (-not (Test-Path -LiteralPath $file)) { return $null }
    try {
        $d = Get-Content -LiteralPath $file -Raw -Encoding UTF8 | ConvertFrom-Json
        if ($d.gioco -ne 'Valdorso' -or -not $d.oggi -or $d.oggi.giorno -ne $giorno) { return $null }
        if ([int]$d.oggi.coloni -le 0 -or -not $d.oggi.righe) { return $null }
        $righe = @($d.oggi.righe | ForEach-Object { '- ' + [string]$_ })
        $data = [datetime]::ParseExact($giorno, 'yyyy-MM-dd', [Globalization.CultureInfo]::InvariantCulture).ToString('dd/MM/yyyy')
        return ('**Il diario della valle' + $punto + $data + "**`n" + ($righe -join "`n"))
    } catch { return $null }
}

$idStato = ''
if (Test-Path -LiteralPath $fileMessaggio) { try { $idStato = (Get-Content -LiteralPath $fileMessaggio -Raw).Trim() } catch { } }
$ultimaChiave = ''
$ultimaCorrezione = [datetime]::MinValue
$script:ultimoCodice = 0

Scrivi 'bot di Discord acceso'
while ($true) {
    # 1) lo stato
    $stato = LeggiStato
    $passati = ((Get-Date) - $ultimaCorrezione).TotalMinutes
    if ($stato.chiave -ne $ultimaChiave -or ($stato.chiave -like 'sveglia*' -and $passati -ge 10)) {
        $fatto = ''
        if ($idStato) {
            $fatto = Manda 'PATCH' $idStato $stato.testo
            # 404: il messaggio e' stato cancellato dal canale: se ne scrive uno nuovo
            if (-not $fatto -and $script:ultimoCodice -eq 404) { $idStato = '' }
        }
        if (-not $idStato) {
            $fatto = Manda 'POST' '' $stato.testo
            if ($fatto) {
                $idStato = $fatto
                try { Set-Content -LiteralPath $fileMessaggio -Value $idStato -Encoding ASCII } catch { }
            }
        }
        if ($fatto) {
            if ($stato.chiave -ne $ultimaChiave) { Scrivi ('stato: ' + ($stato.chiave -split '\|')[0]) }
            $ultimaChiave = $stato.chiave
            $ultimaCorrezione = Get-Date
        }
    }
    # 2) il diario di ieri (giorni UTC), una volta sola
    $ieri = (Get-Date).ToUniversalTime().AddDays(-1).ToString('yyyy-MM-dd')
    $pubblicati = @()
    if (Test-Path -LiteralPath $filePubblicati) { try { $pubblicati = @(Get-Content -LiteralPath $filePubblicati) } catch { } }
    if ($pubblicati -notcontains $ieri) {
        $diario = LeggiDiario $ieri
        $segna = $true
        if ($diario) {
            if (Manda 'POST' '' $diario) { Scrivi ('diario del ' + $ieri + ' pubblicato') } else { $segna = $false }
        }
        # anche un giorno senza diario si segna: non si guarda piu'
        if ($segna) { try { Add-Content -LiteralPath $filePubblicati -Value $ieri -Encoding ASCII } catch { } }
    }
    if ($Una) { break }
    Start-Sleep -Seconds 60
}
