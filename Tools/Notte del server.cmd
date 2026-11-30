@echo off
rem Valdorso - La notte del server (30/11/2026, scritto da Claude). Fa da solo, in ordine:
rem 1) aspetta che "Compila Unreal dai sorgenti.cmd" finisca (Saved\Claude\compila_sorgenti_esito.txt);
rem 2) se ha finito con FATTO lancia "Costruisci il server.cmd" (copia del progetto e server dedicato);
rem 3) alla fine, bene o male, spegne il PC tra 2 minuti.
rem Prima di lanciarlo: Unreal e Visual Studio CHIUSI. Per fermare tutto: chiudi questa finestra.
rem Se lo spegnimento e' gia' partito: Win+R, scrivi shutdown /a, Invio.
setlocal
set COMPILA=V:\Valdorso\Saved\Claude\compila_sorgenti_esito.txt
set NOTTE=V:\Valdorso\Saved\Claude\notte_server.txt
title Valdorso - la notte del server (non chiudere)
> "%NOTTE%" echo INIZIATO %date% %time%
echo.
echo  VALDORSO - aspetto la fine della compilazione, poi costruisco il server, poi spengo il PC.
echo  Unreal e Visual Studio devono essere chiusi. Per fermare tutto: chiudi questa finestra.
:aspetta
findstr /b /c:"FATTO" "%COMPILA%" >nul 2>&1
if not errorlevel 1 goto server
findstr /b /c:"ERRORE" "%COMPILA%" >nul 2>&1
if not errorlevel 1 goto errore
echo  %time:~0,5%  compila ancora...
timeout /t 60 /nobreak >nul
goto aspetta
:errore
>> "%NOTTE%" echo compilazione con ERRORE, server non costruito %date% %time%
echo  La compilazione ha dato errore: non costruisco il server. Domani lo guarda Claude.
goto spegni
:server
>> "%NOTTE%" echo compilazione FATTA, parto con il server %date% %time%
echo.
echo  Compilazione finita. Costruisco il server (ci vuole parecchio)...
call "%~dp0Costruisci il server.cmd" < nul
>> "%NOTTE%" echo server finito %date% %time% (l'esito vero e' in server_build_esito.txt)
:spegni
>> "%NOTTE%" echo spengo %date% %time%
echo.
echo  Finito. Spengo il PC tra 2 minuti (per fermarlo: Win+R, shutdown /a).
shutdown /s /t 120 /c "Valdorso: lavoro della notte finito, il PC si spegne tra 2 minuti."
endlocal
