# Valdorso - Programma la copia notturna del server (29/11/2026, scritto da Claude; seconda versione).
# La prima versione (schtasks, 26/11) non ha fatto nessuna copia nelle notti del 27, 28 e 29/11: con schtasks, se alle
# 4:00 il PC dorme o e' spento, Windows salta la copia e basta. Questa versione chiede a Windows di:
#   - fare la copia ogni notte alle 4:00 e, se il PC alle 4:00 era spento, appena si riaccende (StartWhenAvailable);
#   - svegliare il PC per la copia se e' solo in sospensione (WakeToRun; serve che in Windows i "timer di
#     riattivazione" siano consentiti, di solito lo sono).
# Sostituisce l'attivita' di prima con lo stesso nome. Alla fine scrive lo stato in Saved\Claude\copie_programmate.txt
# (ultima volta che e' partita, esito, prossima volta), cosi' Claude lo legge senza foto.
# Con -Togli cancella l'attivita'; con -Stato scrive solo lo stato.
param([switch]$Togli, [switch]$Stato)

$nome = 'Valdorso - copia notturna del server'
$copia = 'V:\Valdorso\Tools\Copia del server.cmd'
$fileStato = 'V:\Valdorso\Saved\Claude\copie_programmate.txt'

function ScriviStato([string]$nota) {
    $righe = @(('Stato della copia notturna, ' + (Get-Date -Format 'dd/MM/yyyy HH:mm:ss')), $nota)
    try {
        $att = Get-ScheduledTask -TaskName $nome -ErrorAction Stop
        $info = Get-ScheduledTaskInfo -TaskName $nome -ErrorAction Stop
        $righe += ('Attivita'': ' + $att.TaskName + ' | stato: ' + $att.State)
        $righe += ('Ultima partenza: ' + $info.LastRunTime + ' | esito: ' + $info.LastTaskResult + ' (0 = bene; 267011 = mai partita)')
        $righe += ('Prossima partenza: ' + $info.NextRunTime)
        $righe += ('Partenze saltate: ' + $info.NumberOfMissedRuns)
        $righe += ('Parte appena possibile se saltata: ' + $att.Settings.StartWhenAvailable + ' | sveglia il PC: ' + $att.Settings.WakeToRun)
        $righe += ('Comando: ' + $att.Actions[0].Execute + ' ' + $att.Actions[0].Arguments)
    } catch {
        $righe += 'Attivita'' non trovata.'
    }
    try { $righe | Set-Content -LiteralPath $fileStato -Encoding UTF8 } catch { }
    foreach ($r in $righe) { Write-Host ('  ' + $r) }
}

if ($Stato) { ScriviStato 'Solo lettura dello stato.'; exit 0 }

if ($Togli) {
    try { Unregister-ScheduledTask -TaskName $nome -Confirm:$false -ErrorAction Stop; ScriviStato 'Attivita'' tolta.'; exit 0 }
    catch { ScriviStato ('ERRORE nel togliere: ' + $_); exit 1 }
}

try {
    $azione = New-ScheduledTaskAction -Execute $copia -Argument 'notte' -WorkingDirectory 'V:\Valdorso\Tools'
    $quando = New-ScheduledTaskTrigger -Daily -At '04:00'
    $regole = New-ScheduledTaskSettingsSet -StartWhenAvailable -WakeToRun -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Hours 1)
    Register-ScheduledTask -TaskName $nome -Action $azione -Trigger $quando -Settings $regole -Description 'Valdorso: zip di Saved\Server in V:\Copie\Valdorso (scritto da Claude).' -Force -ErrorAction Stop | Out-Null
    ScriviStato 'FATTO: attivita'' registrata (ogni notte alle 4:00, o appena il PC si riaccende).'
    exit 0
} catch {
    ScriviStato ('ERRORE: ' + $_)
    exit 1
}
