@echo off
REM ==========================================================
REM  Alpha D-VERX - installazione VST3 per Windows / VST3 installer for Windows
REM  Copia il plug-in in / Copies the plug-in to C:\Program Files\Common Files\VST3
REM ==========================================================

net session >nul 2>&1
if %errorLevel% neq 0 (
    echo Richiesti i permessi di amministratore: riavvio lo script...
    echo Administrator rights required: restarting the script...
    powershell -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
    exit /b
)

set "SRC=%~dp0Alpha D-VERX.vst3"
set "DST=%CommonProgramFiles%\VST3\Alpha D-VERX.vst3"

if not exist "%SRC%" (
    echo ERRORE: non trovo "Alpha D-VERX.vst3" accanto a questo script.
    echo ERROR: "Alpha D-VERX.vst3" not found next to this script.
    pause
    exit /b 1
)

if exist "%DST%" rmdir /s /q "%DST%"
xcopy "%SRC%" "%DST%\" /e /i /q /y >nul

if %errorLevel% equ 0 (
    echo.
    echo  Alpha D-VERX installato in / installed to:
    echo  %DST%
    echo.
    echo  FL Studio:       Options ^> Manage plugins ^> Find more plugins
    echo  DaVinci Resolve: riavvia Resolve, il plug-in compare in Fairlight FX / Audio FX
    echo                   restart Resolve, the plug-in appears in Fairlight FX / Audio FX
) else (
    echo Installazione non riuscita.
    echo Installation failed.
)
pause
