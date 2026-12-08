@echo off
rem Valdorso - Compila l'editor del gioco SENZA aprire Visual Studio. Scritto da Claude l'08/12/2026.
rem Fa la stessa cosa del "Build" di Visual Studio: usa lo strumento di Unreal (Build.bat) e il compilatore
rem gia' installato. Serve quando Visual Studio chiede di convertire i progetti o non si apre.
rem Prima chiudere Unreal. Il registro va in V:\Valdorso\Saved\Claude\compila.log, l'esito in compila_esito.txt.
setlocal
set UE=V:\UE_5.8
set PROGETTO=V:\Valdorso\Valdorso.uproject
set REGISTRO=V:\Valdorso\Saved\Claude\compila.log
set ESITO=V:\Valdorso\Saved\Claude\compila_esito.txt
if not exist "V:\Valdorso\Saved\Claude" mkdir "V:\Valdorso\Saved\Claude"
title Valdorso - compilo (non chiudere)
tasklist /FI "IMAGENAME eq UnrealEditor.exe" 2>nul | find /I "UnrealEditor.exe" >nul
if not errorlevel 1 (
  echo.
  echo  Unreal e' aperto: chiudilo e rilancia questo file.
  echo.
  pause
  exit /b 1
)
echo INIZIATO %date% %time%> "%ESITO%"
echo.
echo  VALDORSO - compilo l'editor. Non chiudere questa finestra.
echo  Il registro: %REGISTRO%
echo.
call "%UE%\Engine\Build\BatchFiles\Build.bat" ValdorsoEditor Win64 Development -Project="%PROGETTO%" -WaitMutex > "%REGISTRO%" 2>&1
set CODICE=%ERRORLEVEL%
if "%CODICE%"=="0" (
  >> "%ESITO%" echo FATTO %date% %time% codice 0
  echo.
  echo  COMPILAZIONE RIUSCITA. Ora puoi lanciare Test Valdorso.cmd.
) else (
  >> "%ESITO%" echo ERRORE %date% %time% codice %CODICE%
  echo.
  echo  ERRORE %CODICE%: manda uno screenshot a Claude ^(il registro lo legge lui dal PC^).
  echo.
  findstr /C:"error " /C:"Error:" "%REGISTRO%"
)
echo.
pause
exit /b %CODICE%
