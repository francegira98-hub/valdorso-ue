@echo off
rem Valdorso - Avvia il SERVER VERO (dedicato, senza editor) sul PC, porta 7777 (30/11/2026, scritto da Claude).
rem Il server e' quello costruito da "Costruisci il server.cmd" in V:\PacchettiServer\WindowsServer.
rem -UserDir=V:/Valdorso: usa la STESSA cartella Saved\Server di sempre (account, personaggi, chiavi, stato del mondo),
rem cosi' le copie notturne e tutto il resto restano uguali. Il registro va in Saved\Logs\ServerVero.log.
rem Mai insieme a "Avvia server Valdorso.cmd" (quello con l'editor): userebbero lo stesso archivio.
set SERVER=V:\PacchettiServer\WindowsServer\ValdorsoServer.exe
if not exist "%SERVER%" (
  echo  ERRORE: il server vero non c'e'. Prima "Costruisci il server.cmd".
  pause
  exit /b 1
)
rem (30/11) con il server si accende anche il postino, che spedisce le email del server (se la posta e' impostata)
if exist "V:\Valdorso\Saved\Server\Posta\credenziali.xml" start "Valdorso - postino" /min "%~dp0Postino.cmd"
rem (01/12) e il bot di Discord, che tiene nel canale lo stato della valle (se Discord e' impostato)
if exist "V:\Valdorso\Saved\Server\Discord\webhook.xml" start "Valdorso - bot di Discord" /min "%~dp0Bot Discord.cmd"
start "Valdorso - server vero" "%SERVER%" /Game/Prove/L_Valle -log -port=7777 -UserDir="V:/Valdorso" -abslog="V:/Valdorso/Saved/Logs/ServerVero.log" -ExecCmds="net.SkipMissingLevelDisconnect 1"
