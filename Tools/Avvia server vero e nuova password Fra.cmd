@echo off
rem Valdorso - Avvia il SERVER VERO e da' una password temporanea all'account Fra (30/11/2026, Claude).
rem Come "Avvia server e nuova password Fra.cmd", ma con il server vero. Prima chiudi il server se e' acceso.
rem Nella finestra del server compare la riga "Password temporanea per Fra: ...". La legge SOLO Fra (mai a Claude).
rem Si entra con quella; il gioco chiede subito di sceglierne una nuova. Se la riga e' sparita in alto:
rem apri V:\Valdorso\Saved\Logs\ServerVero.log con il Blocco note e cerca "Password temporanea".
rem Da usare solo quando serve: ogni volta che lo apri, la password di Fra cambia.
set SERVER=V:\PacchettiServer\WindowsServer\ValdorsoServer.exe
if not exist "%SERVER%" (
  echo  ERRORE: il server vero non c'e'. Prima "Costruisci il server.cmd".
  pause
  exit /b 1
)
start "Valdorso - server vero" "%SERVER%" /Game/Prove/L_Valle -log -port=7777 -UserDir="V:/Valdorso" -abslog="V:/Valdorso/Saved/Logs/ServerVero.log" -ExecCmds="net.SkipMissingLevelDisconnect 1, Valdorso.Account.ReimpostaPassword Fra"
