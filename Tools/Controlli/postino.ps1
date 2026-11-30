# Valdorso - Il postino (30/11/2026, scritto da Claude; v0.2.8, voce 2 "email e recupero della password").
# Il server non manda le email da solo: scrive ogni lettera come file .json in Saved\Server\Posta\InUscita.
# Questo postino guarda quella cartella ogni 10 secondi e le spedisce da valdorsogame@gmail.com (Gmail, SMTP con TLS),
# con la password per le app salvata da "Imposta la posta.cmd" (cifrata da Windows: la legge solo questo utente su
# questo PC; Claude non la vede mai). Una lettera spedita si cancella, una che non parte va in Errori con il motivo.
# Registro: Saved\Claude\postino.log. Con -Una spedisce quello che c'e' e si chiude (per le prove).
# Formato di una lettera: { "a": "indirizzo", "oggetto": "...", "testo": "..." }  (UTF-8)
param([switch]$Una)

$base = 'V:\Valdorso\Saved\Server\Posta'
$inUscita = Join-Path $base 'InUscita'
$inviate = Join-Path $base 'Inviate'
$errori = Join-Path $base 'Errori'
$fileCredenziali = Join-Path $base 'credenziali.xml'
$registro = 'V:\Valdorso\Saved\Claude\postino.log'
$mittente = 'valdorsogame@gmail.com'
$nomeMittente = 'Valdorso'

function Scrivi([string]$testo) {
    $riga = (Get-Date -Format 'dd/MM/yyyy HH:mm:ss') + '  ' + $testo
    Write-Host ('  ' + $riga)
    try { Add-Content -LiteralPath $registro -Value $riga -Encoding UTF8 } catch { }
}

foreach ($c in @($base, $inUscita, $inviate, $errori, (Split-Path -Parent $registro))) {
    if (-not (Test-Path -LiteralPath $c)) { New-Item -ItemType Directory -Path $c -Force | Out-Null }
}
# un postino solo alla volta (due postini potrebbero spedire due volte la stessa lettera): il lucchetto e' un file
# tenuto aperto in modo esclusivo finche' questo postino e' acceso (in Saved\Claude, non in Saved\Server: la copia del server non deve trovarlo bloccato)
try { $lucchetto = [System.IO.File]::Open('V:\Valdorso\Saved\Claude\postino.lock', 'OpenOrCreate', 'ReadWrite', 'None') } catch {
    Write-Host '  C''e'' gia'' un postino acceso: spedisce lui. Chiudo questo.'
    Start-Sleep -Seconds 3
    exit 0
}
try { $host.UI.RawUI.WindowTitle = 'Valdorso - postino (non chiudere mentre il server e'' acceso)' } catch { }

if (-not (Test-Path -LiteralPath $fileCredenziali)) {
    Scrivi 'ERRORE: manca la password per le app di Gmail. Prima "Tools\Imposta la posta.cmd".'
    if (-not $Una) { Read-Host 'Premi Invio per chiudere' | Out-Null }
    exit 1
}
try { $cred = Import-Clixml -LiteralPath $fileCredenziali } catch {
    Scrivi ('ERRORE: non riesco a leggere le credenziali (' + $_ + '). Rifai "Tools\Imposta la posta.cmd".')
    if (-not $Una) { Read-Host 'Premi Invio per chiudere' | Out-Null }
    exit 1
}

function Spedisci($file) {
    try {
        $l = Get-Content -LiteralPath $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json
        if (-not $l.a -or -not $l.oggetto -or -not $l.testo) { throw 'lettera incompleta (servono a, oggetto, testo)' }
        $msg = New-Object System.Net.Mail.MailMessage
        $msg.From = New-Object System.Net.Mail.MailAddress($mittente, $nomeMittente)
        $msg.To.Add([string]$l.a)
        $msg.Subject = [string]$l.oggetto
        $msg.Body = [string]$l.testo
        $msg.SubjectEncoding = [System.Text.Encoding]::UTF8
        $msg.BodyEncoding = [System.Text.Encoding]::UTF8
        $smtp = New-Object System.Net.Mail.SmtpClient('smtp.gmail.com', 587)
        $smtp.EnableSsl = $true
        $smtp.Timeout = 30000
        $smtp.Credentials = $cred.GetNetworkCredential()
        try { $smtp.Send($msg) } finally { $msg.Dispose(); $smtp.Dispose() }
        # (riservatezza) la lettera spedita si cancella: dentro ci sono l'indirizzo e il codice; resta solo la riga nel registro
        Remove-Item -LiteralPath $file.FullName -Force
        # nel registro solo il dominio dell'indirizzo, non l'indirizzo intero
        $dominio = ([string]$l.a).Split('@')[-1]
        Scrivi ('spedita ' + $file.Name + ' a ...@' + $dominio + ' : ' + $l.oggetto)
    } catch {
        $motivo = [string]$_
        Scrivi ('NON spedita ' + $file.Name + ': ' + $motivo)
        try {
            Move-Item -LiteralPath $file.FullName -Destination (Join-Path $errori $file.Name) -Force
            Set-Content -LiteralPath (Join-Path $errori ($file.BaseName + '.motivo.txt')) -Value $motivo -Encoding UTF8
        } catch { }
    }
}

Scrivi 'postino acceso'
while ($true) {
    $lettere = @(Get-ChildItem -LiteralPath $inUscita -Filter '*.json' -File -ErrorAction SilentlyContinue | Sort-Object LastWriteTime)
    foreach ($f in $lettere) {
        # una lettera appena scritta: si aspetta un attimo che il server abbia finito di scriverla
        if (((Get-Date) - $f.LastWriteTime).TotalSeconds -lt 2) { continue }
        Spedisci $f
    }
    if ($Una) { break }
    Start-Sleep -Seconds 10
}
