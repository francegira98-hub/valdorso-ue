@echo off
rem Valdorso - Il bot di Discord (01/12/2026, Claude): tiene nel canale lo stato della valle e pubblica il diario della serata.
rem Lo accendono da soli "Avvia server vero.cmd" e il guardiano; si puo' anche aprire a mano. Chiuderlo non rompe niente.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Controlli\bot_discord.ps1"
