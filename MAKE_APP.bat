@echo off
title Making BK Multimedia Player
rem Everything is written to install_log.txt, which opens in Notepad when done - easier to read with a screen reader
rem than the console window, and easy to copy and send on if something goes wrong.
set "LOG=%~dp0install_log.txt"
echo Setting up BK Multimedia Player. This can take a few minutes, please wait... > "%LOG%"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0MAKE_APP.ps1" >> "%LOG%" 2>&1
echo. >> "%LOG%"
if %ERRORLEVEL%==0 (
    echo DONE. You can close this and open BK Multimedia Player. >> "%LOG%"
) else (
    echo Something went wrong. Copy this whole file and send it to Claude. >> "%LOG%"
)
start "" notepad "%LOG%"
