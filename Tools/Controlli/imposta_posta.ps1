# Valdorso - Imposta la posta (30/11/2026, scritto da Claude). Una volta sola.
# Chiede la "password per le app" di Gmail dell'account valdorsogame@gmail.com e la salva cifrata da Windows in
# Saved\Server\Posta\credenziali.xml: la puo' leggere solo questo utente di Windows su questo PC. Claude non la vede.
# Poi manda una lettera di prova a valdorsogame@gmail.com, per vedere che funziona.
$base = 'V:\Valdorso\Saved\Server\Posta'
$file = Join-Path $base 'credenziali.xml'
foreach ($c in @($base, (Join-Path $base 'InUscita'))) { if (-not (Test-Path -LiteralPath $c)) { New-Item -ItemType Directory -Path $c -Force | Out-Null } }
Write-Host ''
Write-Host '  VALDORSO - imposta la posta'
Write-Host '  La password da scrivere qui NON e'' quella normale di Gmail: e'' una "password per le app" di 16 lettere.'
Write-Host '  Si crea su myaccount.google.com -> Sicurezza -> Verifica in due passaggi -> Password per le app.'
Write-Host '  Scrivila qui (non si vede mentre la scrivi) e premi Invio. Non mandarla a nessuno, nemmeno a Claude.'
Write-Host ''
$sicura = Read-Host '  Password per le app' -AsSecureString
if ($sicura.Length -lt 8) { Write-Host '  Troppo corta: niente salvato.'; Read-Host '  Premi Invio' | Out-Null; exit 1 }
$cred = New-Object System.Management.Automation.PSCredential('valdorsogame@gmail.com', $sicura)
$cred | Export-Clixml -LiteralPath $file
Write-Host '  Salvata (cifrata da Windows).'
$prova = @{ a = 'valdorsogame@gmail.com'; oggetto = 'Valdorso: prova del postino'; testo = ("Se leggi questa lettera, il postino di Valdorso funziona.`n" + (Get-Date -Format 'dd/MM/yyyy HH:mm')) }
$nome = 'prova_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.json'
$prova | ConvertTo-Json | Set-Content -LiteralPath (Join-Path (Join-Path $base 'InUscita') $nome) -Encoding UTF8
Write-Host '  Lettera di prova scritta: la spedisco adesso...'
Start-Sleep -Seconds 3
& (Join-Path $PSScriptRoot 'postino.ps1') -Una
Write-Host ''
Write-Host '  Guarda la posta di valdorsogame@gmail.com: deve esserci "Valdorso: prova del postino".'
Read-Host '  Premi Invio per chiudere' | Out-Null
