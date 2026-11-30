@echo off
rem Valdorso - Avanzamento della costruzione del server (30/11/2026, scritto da Claude). Guarda soltanto: si puo' aprire e
rem chiudere quando si vuole, anche a costruzione gia' partita. Legge V:\Valdorso\Saved\Claude\server_build.log e dice
rem la fase, i numeri e quanto manca (calcolato dalla velocita' vista finora).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\avanzamento_pacchetto.ps1" -Registro "V:\Valdorso\Saved\Claude\server_build.log" -Esito "V:\Valdorso\Saved\Claude\server_build_esito.txt" -Titolo "server" -FileTempi "V:\Valdorso\Saved\Claude\server_fasi.txt"
