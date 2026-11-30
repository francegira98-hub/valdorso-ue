@echo off
rem Valdorso - Programma la copia notturna del server (seconda versione, 29/11/2026, scritto da Claude). Una volta sola.
rem Ogni notte alle 4:00 Windows lancia "Copia del server.cmd"; se a quell'ora il PC era spento, la fa appena si
rem riaccende. Con la parola togli la cancella; con la parola stato scrive solo lo stato per Claude.
rem Il lavoro lo fa Tools\Controlli\programma_copie.ps1 (lo stato va in Saved\Claude\copie_programmate.txt).
title Valdorso - copia notturna del server
set MODO=
if /i "%~1"=="togli" set MODO=-Togli
if /i "%~1"=="stato" set MODO=-Stato
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\programma_copie.ps1" %MODO%
echo.
if errorlevel 1 (echo  ERRORE: dillo a Claude, lo stato lo legge lui.) else (echo  FATTO.)
pause
