@echo off
rem Run from "x64 Native Tools Command Prompt for VS 2022"
rem The VLC engine (folder vlc) and WebView2Loader.dll (YouTube page) are downloaded too; BKPlayer.exe loads them at run time.
rem ---- check that every needed file is present before building
set MISSING=
for %%F in (bkplayer.c bkplayer.rc bkplayer.manifest get_vlc.ps1 get_webview2.ps1) do if not exist "%~dp0%%F" set MISSING=%MISSING% %%F
if defined MISSING (
  echo BUILD STOPPED - these files are missing from the folder:%MISSING%
  goto :err
)
cd /d "%~dp0"
if not exist vlc\libvlc.dll powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0get_vlc.ps1"
if not exist WebView2Loader.dll powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0get_webview2.ps1"
if not exist MicrosoftEdgeWebview2Setup.exe powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0get_webview2.ps1"
rc /nologo bkplayer.rc || goto :err
cl /nologo /O2 /W3 /Fe:BKPlayer.exe bkplayer.c bkplayer.res /link /SUBSYSTEM:WINDOWS || goto :err
echo Built BKPlayer.exe
goto :eof
:err
echo BUILD FAILED
