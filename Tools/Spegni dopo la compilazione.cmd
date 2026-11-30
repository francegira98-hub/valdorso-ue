@echo off
rem Valdorso - Spegni il PC quando la compilazione di Unreal dai sorgenti e' finita (30/11/2026, scritto da Claude).
rem Guarda ogni minuto Saved\Claude\compila_sorgenti_esito.txt: quando c'e' FATTO o ERRORE, spegne il PC tra 2 minuti.
rem Per non spegnere: chiudi questa finestra prima. Se lo spegnimento e' gia' partito: Win+R, scrivi shutdown /a, Invio.
setlocal
set ESITO=V:\Valdorso\Saved\Claude\compila_sorgenti_esito.txt
title Valdorso - spengo il PC a compilazione finita
echo.
echo  VALDORSO - aspetto la fine della compilazione, poi spengo il PC.
echo  Per non spegnere: chiudi questa finestra.
:aspetta
findstr /b /c:"FATTO" /c:"ERRORE" "%ESITO%" >/dev/null 2>&1
if not errorlevel 1 goto spegni
echo  %time:~0,5%  compila ancora...
timeout /t 60 /nobreak >nul
goto aspetta
:spegni
echo.
echo  Compilazione finita. Spengo il PC tra 2 minuti (per fermarlo: Win+R, shutdown /a).
shutdown /s /t 120 /c "Valdorso: compilazione finita, il PC si spegne tra 2 minuti."
endlocal
