@echo off
rem Valdorso - Scarica Unreal 5.8 dai sorgenti (26/11/2026, scritto da Claude; v0.2.8, server dedicato vero).
rem Serve perche' con Unreal installato dal Launcher non si puo' costruire il server dedicato (senza editor).
rem Prima: l'account Epic di Fra collegato a GitHub e l'invito di EpicGames accettato (lo fa Fra, vedi il Piano).
rem Cosa fa: 1) scarica i sorgenti della versione 5.8 in V:\UE_5.8_Sorgenti (solo l'ultima versione, non la storia);
rem 2) Setup.bat scarica i file che servono al motore (decine di GB); 3) GenerateProjectFiles.bat prepara Visual Studio.
rem Non tocca V:\UE_5.8 (quello del Launcher) ne' V:\Valdorso. Si puo' rilanciare: salta quello che e' gia' fatto.
rem Se GitHub chiede di accedere, si apre la finestra di GitHub nel browser: l'accesso lo fa Fra (mai password a Claude).
setlocal
set SORGENTI=V:\UE_5.8_Sorgenti
set ESITO=V:\Valdorso\Saved\Claude\sorgenti_esito.txt
if not exist "V:\Valdorso\Saved\Claude" mkdir "V:\Valdorso\Saved\Claude"
title Valdorso - scarico Unreal dai sorgenti (non chiudere)
> "%ESITO%" echo INIZIATO %date% %time%
where git >/dev/null 2>&1
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE git non trovato
  echo  ERRORE: non trovo git. Dillo a Claude.
  goto fine
)
if exist "%SORGENTI%\Setup.bat" (
  echo  I sorgenti ci sono gia' in %SORGENTI%: salto lo scaricamento.
  >> "%ESITO%" echo 1 sorgenti gia' presenti
) else (
  echo.
  echo  1 di 3  Scarico i sorgenti di Unreal 5.8 da GitHub in %SORGENTI%
  echo         Ci vuole un po': sono alcuni GB.
  git clone --depth 1 --branch 5.8 https://github.com/EpicGames/UnrealEngine.git "%SORGENTI%"
  if errorlevel 1 (
    >> "%ESITO%" echo ERRORE 1 git clone
    echo.
    echo  ERRORE nello scaricamento. Se dice "not found" o "Repository not found": l'account Epic non e' ancora
    echo  collegato a GitHub o l'invito di EpicGames non e' stato accettato. Manda a Claude una foto di questa finestra.
    goto fine
  )
  >> "%ESITO%" echo 1 sorgenti scaricati %date% %time%
)
echo.
echo  2 di 3  Setup: scarico i file del motore (decine di GB, puo' durare a lungo).
echo         Se chiede di sovrascrivere dei file, rispondi s (si').
call "%SORGENTI%\Setup.bat"
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE 2 Setup.bat
  echo  ERRORE nel Setup. Manda a Claude una foto di questa finestra.
  goto fine
)
>> "%ESITO%" echo 2 setup fatto %date% %time%
echo.
echo  3 di 3  Preparo i file per Visual Studio.
call "%SORGENTI%\GenerateProjectFiles.bat"
if errorlevel 1 (
  >> "%ESITO%" echo ERRORE 3 GenerateProjectFiles.bat
  echo  ERRORE nel passo 3. Manda a Claude una foto di questa finestra.
  goto fine
)
>> "%ESITO%" echo FATTO %date% %time%
title Valdorso - Unreal dai sorgenti: FATTO
echo.
echo  FATTO. Unreal 5.8 dai sorgenti e' pronto in %SORGENTI%. Dillo a Claude: il passo dopo e' compilarlo.
:fine
endlocal
pause
