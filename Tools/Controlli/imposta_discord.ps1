# Valdorso - Imposta Discord (01/12/2026, scritto da Claude). Una volta sola (o quando cambi canale).
# Chiede l'indirizzo del webhook del canale di Discord e lo salva cifrato da Windows in
# Saved\Server\Discord\webhook.xml: lo puo' leggere solo questo utente di Windows su questo PC. Claude non lo vede.
# Poi fa un giro di prova: nel canale deve comparire il messaggio con lo stato della valle.
$base = 'V:\Valdorso\Saved\Server\Discord'
$file = Join-Path $base 'webhook.xml'
if (-not (Test-Path -LiteralPath $base)) { New-Item -ItemType Directory -Path $base -Force | Out-Null }
Write-Host ''
Write-Host '  VALDORSO - imposta Discord'
Write-Host '  Serve l''indirizzo del "webhook" di un canale del tuo server Discord. Si crea cosi'':'
Write-Host '  Discord -> il tuo server -> tasto destro sul canale -> Modifica canale -> Integrazioni -> Webhook'
Write-Host '  -> Nuovo webhook -> dagli il nome "Valdorso" -> Copia URL webhook.'
Write-Host '  Incollalo qui (tasto destro del mouse; non si vede mentre lo incolli) e premi Invio.'
Write-Host '  E'' un segreto: chi lo ha puo'' scrivere in quel canale. Non mandarlo a nessuno, nemmeno a Claude.'
Write-Host ''
$sicuro = Read-Host '  Indirizzo del webhook' -AsSecureString
$cred = New-Object System.Management.Automation.PSCredential('webhook', $sicuro)
$chiaro = $cred.GetNetworkCredential().Password.Trim()
if ($chiaro -notmatch '^https://(ptb\.|canary\.)?discord(app)?\.com/api/webhooks/\d+/[\w\-]+$') {
    Write-Host '  Non sembra un webhook di Discord (deve cominciare con https://discord.com/api/webhooks/): niente salvato.'
    Read-Host '  Premi Invio' | Out-Null
    exit 1
}
$pulito = New-Object System.Management.Automation.PSCredential('webhook', (ConvertTo-SecureString $chiaro -AsPlainText -Force))
$pulito | Export-Clixml -LiteralPath $file
$chiaro = $null
# si ricomincia con un messaggio di stato nuovo (il canale puo' essere cambiato)
Remove-Item -LiteralPath (Join-Path $base 'stato_messaggio.txt') -Force -ErrorAction SilentlyContinue
Write-Host '  Salvato (cifrato da Windows). Faccio un giro di prova...'
& (Join-Path $PSScriptRoot 'bot_discord.ps1') -Una
Write-Host ''
Write-Host '  Guarda il canale: deve esserci il messaggio con lo stato della valle ("La valle dorme" se il server e'' spento).'
Read-Host '  Premi Invio per chiudere' | Out-Null
