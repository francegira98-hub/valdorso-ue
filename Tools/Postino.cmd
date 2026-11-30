@echo off
rem Valdorso - Il postino (30/11/2026, Claude): spedisce le email che il server scrive in Saved\Server\Posta\InUscita.
rem Lo accendono da soli "Avvia server vero.cmd" e il guardiano; si puo' anche aprire a mano. Chiuderlo non rompe niente:
rem le lettere aspettano in InUscita finche' non si riaccende.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\postino.ps1"
