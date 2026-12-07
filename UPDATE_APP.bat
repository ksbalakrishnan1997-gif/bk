@echo off
title Updating BK Multimedia Player
rem Rebuilds BKPlayer.exe only and puts it into the installed program. Nothing big is downloaded or copied again.
rem Everything is written to update_log.txt, which opens in Notepad when done - easier to read with a screen reader
rem than the console window, and easy to copy and send on if something goes wrong.
set "LOG=%~dp0update_log.txt"
echo Updating BK Multimedia Player. This can take a short while, please wait... > "%LOG%"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0MAKE_APP.ps1" -Update >> "%LOG%" 2>&1
echo. >> "%LOG%"
if %ERRORLEVEL%==0 (
    echo UPDATED. You can close this and open BK Multimedia Player. >> "%LOG%"
) else (
    echo Something went wrong. Copy this whole file and send it to Claude. >> "%LOG%"
)
start "" notepad "%LOG%"
