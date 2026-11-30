@echo off
rem Valdorso - Costruisci il server dedicato (29/11/2026, scritto da Claude; v0.2.8, server dedicato vero).
rem Da lanciare DOPO "Compila Unreal dai sorgenti.cmd" finito con FATTO, con Unreal e Visual Studio chiusi.
rem 1) Copia il progetto da V:\Valdorso a V:\ValdorsoServer (solo i file del progetto: niente Binaries, Intermediate,
rem    Saved, DerivedDataCache, .git). La copia serve perche' Unreal dai sorgenti non deve mai toccare i file che Fra
rem    usa con l'editor del Launcher. La prima volta copia tutto (decine di GB), le volte dopo solo quello che e' cambiato.
rem 2) Costruisce il server dedicato (senza editor, senza grafica) in V:\PacchettiServer. La prima volta ci vuole molto.
rem Registro: Saved\Claude\server_build.log, esito in server_build_esito.txt.
setlocal
set SORGENTI=V:\UE_5.8_Sorgenti
set COPIA=V:\ValdorsoServer
set USCITA=V:\PacchettiServer
set REGISTRO=V:\Valdorso\Saved\Claude\server_build.log
set ESITO=V:\Valdorso\Saved\Claude\server_build_esito.txt
title Valdorso - costruisco il server (non chiudere)
> "%ESITO%" echo INIZIATO %date% %time%
rem (30/11) il registro vecchio si cancella, se no la finestra dell'avanzamento leggerebbe il "FATTO" della volta prima.
if exist "%REGISTRO%" del "%REGISTRO%"
rem (30/11) si apre da sola la finestra con fasi, barra e "quanto manca". Si puo' chiudere: guarda soltanto.
start "Valdorso - avanzamento del server" "%~dp0Avanzamento del server.cmd"
if not exist "%SORGENTI%\Engine\Binaries\Win64\UnrealEditor.exe" (
  >> "%ESITO%" echo ERRORE Unreal dai sorgenti non compilato
  echo  ERRORE: prima "Compila Unreal dai sorgenti.cmd".
  goto fine
)
echo.
echo  1 di 2  Copio il progetto in %COPIA% (la prima volta ci vuole un po')
echo         Non premere Ctrl+C e non cliccare dentro questa finestra: fermerebbe la copia.
rem (30/11) i pacchetti delle versioni pubblicate (Build\Aggiornamento, circa 90 GB) e i file del sito e del launcher
rem non servono al server: non si copiano, e se sono gia' nella copia si tolgono (SOLO dentro %COPIA%).
if exist "%COPIA%\Build\Aggiornamento" rd /s /q "%COPIA%\Build\Aggiornamento"
if exist "%COPIA%\Build\Altervista" rd /s /q "%COPIA%\Build\Altervista"
if exist "%COPIA%\Build\Launcher" rd /s /q "%COPIA%\Build\Launcher"
rem (01/12) anche le cartelle Intermediate e Binaries DENTRO i plugin non si copiano: le fa l'Unreal del Launcher, e
rem il motore dai sorgenti si trovava mescolati i file dei due Unreal (errori "gia' definito" il 01/12). Quelle finite
rem nella copia prima di questa correzione si tolgono una volta sola (SOLO dentro %COPIA%): le rifa' il motore dai sorgenti.
set XPLUGIN=
for /d %%P in ("V:\Valdorso\Plugins\*") do call set XPLUGIN=%%XPLUGIN%% "%%P\Intermediate" "%%P\Binaries"
if not exist "V:\Valdorso\Saved\Claude\server_plugin_puliti.txt" (
  for /d %%P in ("%COPIA%\Plugins\*") do (
    if exist "%%P\Intermediate" rd /s /q "%%P\Intermediate"
    if exist "%%P\Binaries" rd /s /q "%%P\Binaries"
  )
  > "V:\Valdorso\Saved\Claude\server_plugin_puliti.txt" echo plugin della copia puliti %date% %time%
)
robocopy "V:\Valdorso" "%COPIA%" /MIR /XD %XPLUGIN% "V:\Valdorso\Binaries" "V:\Valdorso\Intermediate" "V:\Valdorso\Saved" "V:\Valdorso\DerivedDataCache" "V:\Valdorso\.git" "V:\Valdorso\.vs" "V:\Valdorso\Build\Aggiornamento" "V:\Valdorso\Build\Altervista" "V:\Valdorso\Build\Launcher" /R:2 /W:2 /NP /NFL /NDL /NJH > "V:\Valdorso\Saved\Claude\server_copia.log"
rem (30/11) robocopy interrotto con Ctrl+C esce con un codice negativo, che "if errorlevel 8" non vede: il 30/11 lo
rem script era andato avanti con una copia di 10 secondi. Ora si controllano il codice (buono solo da 0 a 7) e le cartelle.
set RC=%ERRORLEVEL%
set COPIA_OK=1
if %RC% LSS 0 set COPIA_OK=0
if %RC% GEQ 8 set COPIA_OK=0
if not exist "%COPIA%\Content" set COPIA_OK=0
if not exist "%COPIA%\Source\Valdorso" set COPIA_OK=0
if not exist "%COPIA%\Config\DefaultEngine.ini" set COPIA_OK=0
if "%COPIA_OK%"=="0" (
  >> "%ESITO%" echo ERRORE 1 copia del progetto incompleta, codice %RC%
  echo  ERRORE nella copia: dillo a Claude, il registro lo legge lui.
  goto fine
)
>> "%ESITO%" echo 1 copia fatta %date% %time%
echo  2 di 2  Costruisco il server (compilo, cuocio la valle, faccio le scatole)
call "%SORGENTI%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%COPIA%\Valdorso.uproject" -noP4 -platform=Win64 -server -serverplatform=Win64 -noclient -serverconfig=Development -build -cook -map=/Game/Prove/L_Valle -stage -pak -compressed -archive -archivedirectory="%USCITA%" -utf8output -unattended > "%REGISTRO%" 2>&1
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE 2 costruzione del server
  title Valdorso - server con ERRORE
  echo  ERRORE: dillo a Claude, il registro lo legge lui.
  goto fine
)
>> "%ESITO%" echo FATTO %date% %time%
title Valdorso - server costruito: FATTO
echo.
echo  FATTO. Il server dedicato e' in %USCITA%. Dillo a Claude.
:fine
endlocal
pause
