@echo off
rem Valdorso - Imposta Discord (01/12/2026, Claude). Una volta sola: salva l'indirizzo del webhook del canale
rem (cifrato, lo legge solo il tuo utente di Windows) e fa un giro di prova.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\imposta_discord.ps1"
