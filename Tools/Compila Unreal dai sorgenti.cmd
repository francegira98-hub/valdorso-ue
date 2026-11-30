@echo off
rem Valdorso - Compila Unreal 5.8 dai sorgenti (29/11/2026, scritto da Claude; v0.2.8, server dedicato vero).
rem Da lanciare DOPO "Scarica Unreal dai sorgenti.cmd" finito con FATTO. Ci vogliono ORE (anche 3-6): si puo' lasciare
rem andare di notte. Il PC resta usabile ma lento. Non tocca V:\UE_5.8 (Launcher) ne' V:\Valdorso.
rem Compila l'editor e gli attrezzi che servono per costruire il server. Registro: Saved\Claude\compila_sorgenti.log
setlocal
set SORGENTI=V:\UE_5.8_Sorgenti
set REGISTRO=V:\Valdorso\Saved\Claude\compila_sorgenti.log
set ESITO=V:\Valdorso\Saved\Claude\compila_sorgenti_esito.txt
title Valdorso - compilo Unreal dai sorgenti (non chiudere)
> "%ESITO%" echo INIZIATO %date% %time%
if not exist "%SORGENTI%\Engine\Build\BatchFiles\Build.bat" (
  >> "%ESITO%" echo ERRORE sorgenti non pronti
  echo  ERRORE: i sorgenti non sono pronti. Prima "Scarica Unreal dai sorgenti.cmd".
  goto fine
)
echo.
echo  VALDORSO - compilo Unreal dai sorgenti. Ci vogliono ore: non chiudere questa finestra.
echo  Il registro: %REGISTRO%
echo.
echo  1 di 2  ShaderCompileWorker
call "%SORGENTI%\Engine\Build\BatchFiles\Build.bat" ShaderCompileWorker Win64 Development -waitmutex > "%REGISTRO%" 2>&1
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE 1 ShaderCompileWorker
  echo  ERRORE al passo 1: dillo a Claude, il registro lo legge lui.
  goto fine
)
>> "%ESITO%" echo 1 ShaderCompileWorker fatto %date% %time%
echo  2 di 2  L'editor (la parte lunga)
call "%SORGENTI%\Engine\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development -waitmutex >> "%REGISTRO%" 2>&1
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE 2 UnrealEditor
  echo  ERRORE al passo 2: dillo a Claude, il registro lo legge lui.
  goto fine
)
>> "%ESITO%" echo FATTO %date% %time%
title Valdorso - Unreal dai sorgenti compilato: FATTO
echo.
echo  FATTO. Unreal dai sorgenti e' compilato. Dillo a Claude: il passo dopo e' "Costruisci il server.cmd".
:fine
endlocal
pause
