@echo off
REM ==========================================================
REM  Alpha D-VERX - installazione VST3 per Windows
REM  Copia il plug-in in C:\Program Files\Common Files\VST3
REM ==========================================================

net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Richiesti i permessi di amministratore: riavvio lo script...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "SRC=%~dp0Alpha D-VERX.vst3"
set "DST=%CommonProgramFiles%\VST3\Alpha D-VERX.vst3"

if not exist "%SRC%" (
    echo ERRORE: non trovo "Alpha D-VERX.vst3" accanto a questo script.
    pause
    exit /b 1
)

if exist "%DST%" rmdir /s /q "%DST%"
xcopy "%SRC%" "%DST%\" /e /i /q /y >nul

if %errorLevel% equ 0 (
    echo.
    echo  Alpha D-VERX installato in:
    echo  %DST%
    echo.
    echo  FL Studio:       Options ^> Manage plugins ^> Find more plugins
    echo  DaVinci Resolve: riavvia Resolve, il plug-in compare in Fairlight FX / Audio FX
) else (
    echo Installazione non riuscita.
)
pause
