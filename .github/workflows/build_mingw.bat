@echo off
rem Needs MinGW-w64 (gcc, windres) on PATH, e.g. from MSYS2: pacman -S mingw-w64-x86_64-gcc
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
windres bkplayer.rc -O coff -o bkplayer_res.o || goto :err
gcc -O2 -Wall -mwindows -static -o BKPlayer.exe bkplayer.c bkplayer_res.o -lmfplay -lmfplat -lmfreadwrite -lmfuuid -lwinmm -lcomctl32 -lcomdlg32 -lshell32 -lole32 -loleaut32 -lwinhttp -lcrypt32 -luser32 -lgdi32 || goto :err
echo Built BKPlayer.exe
goto :eof
:err
echo BUILD FAILED
