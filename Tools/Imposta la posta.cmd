@echo off
rem Valdorso - Imposta la posta (30/11/2026, Claude). Una volta sola: salva la password per le app di Gmail
rem (cifrata, la legge solo il tuo utente di Windows) e manda una lettera di prova a valdorsogame@gmail.com.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\imposta_posta.ps1"
