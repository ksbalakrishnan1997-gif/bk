; Inno Setup script - builds BKPlayer_Setup.exe
; Put this file in the same folder as BKPlayer.exe, then open it in Inno Setup and press F9 (Compile).
[Setup]
; fixed AppId: installing again is an UPDATE of the same program (same folder, same settings), not a second install
AppId={{6E1B4C0A-5D7A-4B7E-9C1B-0B4C00000001}
UsePreviousAppDir=yes
UsePreviousTasks=yes
DisableProgramGroupPage=yes
DisableDirPage=auto
CloseApplications=yes
RestartApplications=no
AppName=BK Multimedia Player
AppVersion=1.0.1
AppPublisher=BK
DefaultDirName={autopf}\BK Multimedia Player
DefaultGroupName=BK Multimedia Player
OutputBaseFilename=BKPlayer_Setup
Compression=lzma
SolidCompression=yes
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayIcon={app}\BKPlayer.exe

[Files]
; BKPlayer.exe is the important part: it is always replaced with the new one
Source: "BKPlayer.exe"; DestDir: "{app}"; Flags: ignoreversion
; the tutorial as a web page (the same pages as Help > Show tutorial in the player); always replaced with the new one
Source: "BKPlayer_tutorial.html"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
Source: "nvdaControllerClient64.dll"; DestDir: "{app}"; Flags: onlyifdoesntexist skipifsourcedoesntexist
; shows the YouTube website inside the player (needs the Edge WebView2 runtime, part of Windows 11)
Source: "WebView2Loader.dll"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
; Microsoft's small WebView2 Runtime setup: run by the installer when the PC does not have the runtime (needs internet), and kept for the player
Source: "MicrosoftEdgeWebview2Setup.exe"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist
; the VLC video engine (libVLC + plugins) downloaded by MAKE_APP.bat.
; Files that are already in the installed vlc folder are left alone (an update does not copy the whole engine again)
Source: "vlc\*"; DestDir: "{app}\vlc"; Flags: onlyifdoesntexist recursesubdirs createallsubdirs skipifsourcedoesntexist

[Registry]
; "Play with BK Multimedia Player" in the Explorer menu (Applications key) for songs, videos and folders
Root: HKA; Subkey: "Software\Classes\Directory\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\Directory\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\Directory\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\Directory\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp3\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp3\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp3\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp3\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wav\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wav\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wav\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wav\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wma\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wma\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wma\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wma\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4a\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4a\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4a\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4a\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.aac\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.aac\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.aac\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.aac\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flac\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flac\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flac\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flac\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogg\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogg\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogg\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogg\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.opus\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.opus\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.opus\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.opus\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mid\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mid\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mid\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mid\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.midi\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.midi\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.midi\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.midi\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp4\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp4\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp4\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mp4\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4v\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4v\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4v\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m4v\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.avi\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.avi\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.avi\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.avi\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wmv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wmv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wmv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wmv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mkv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mkv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mkv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mkv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mov\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mov\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mov\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mov\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpg\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpg\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpg\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpg\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpeg\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpeg\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpeg\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpeg\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.3gp\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.3gp\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.3gp\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.3gp\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.webm\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.webm\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.webm\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.webm\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.flv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ts\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ts\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ts\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ts\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m2ts\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m2ts\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m2ts\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.m2ts\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mts\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mts\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mts\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mts\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.vob\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.vob\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.vob\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.vob\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ogv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.divx\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.divx\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.divx\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.divx\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.asf\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.asf\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.asf\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.asf\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rm\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rm\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rm\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rm\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rmvb\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rmvb\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rmvb\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.rmvb\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.f4v\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.f4v\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.f4v\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.f4v\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wtv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wtv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wtv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wtv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mxf\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mxf\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mxf\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mxf\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mka\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mka\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mka\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mka\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ape\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ape\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ape\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ape\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wv\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wv\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wv\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.wv\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ac3\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ac3\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ac3\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.ac3\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dts\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dts\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dts\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dts\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.tta\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.tta\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.tta\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.tta\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.amr\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.amr\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.amr\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.amr\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpc\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpc\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpc\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.mpc\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dsf\shell\BKPlayer"; ValueType: string; ValueName: ""; ValueData: "Play with BK Multimedia Player"; Flags: uninsdeletekey
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dsf\shell\BKPlayer"; ValueType: string; ValueName: "Icon"; ValueData: """{app}\BKPlayer.exe"",0"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dsf\shell\BKPlayer"; ValueType: string; ValueName: "MultiSelectModel"; ValueData: "Player"
Root: HKA; Subkey: "Software\Classes\SystemFileAssociations\.dsf\shell\BKPlayer\command"; ValueType: string; ValueName: ""; ValueData: """{app}\BKPlayer.exe"" ""%1"""

[Icons]
Name: "{group}\BK Multimedia Player"; Filename: "{app}\BKPlayer.exe"
Name: "{autodesktop}\BK Multimedia Player"; Filename: "{app}\BKPlayer.exe"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Run]
Filename: "{app}\MicrosoftEdgeWebview2Setup.exe"; Parameters: "/silent /install"; StatusMsg: "Installing the Microsoft Edge WebView2 Runtime (needed for YouTube) ..."; Check: WebView2Missing; Flags: waituntilterminated skipifdoesntexist
Filename: "{app}\BKPlayer.exe"; Description: "Start BK Multimedia Player"; Flags: nowait postinstall skipifsilent
; after a quiet update started by the player itself, open the player again
Filename: "{app}\BKPlayer.exe"; Flags: nowait runasoriginaluser skipifnotsilent

[UninstallDelete]
; removes tools left behind by an older version
Type: filesandordirs; Name: "{localappdata}\BKPlayer\tools"

[Code]
{ true when the Microsoft Edge WebView2 Runtime is not installed on this PC }
function WebView2Missing: Boolean;
var
  v: String;
  k: String;
begin
  k := 'SOFTWARE\Microsoft\EdgeUpdate\Clients\{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}';
  Result := True;
  if RegQueryStringValue(HKLM32, k, 'pv', v) and (v <> '') and (v <> '0.0.0.0') then Result := False;
  if Result and RegQueryStringValue(HKLM64, k, 'pv', v) and (v <> '') and (v <> '0.0.0.0') then Result := False;
  if Result and RegQueryStringValue(HKCU, k, 'pv', v) and (v <> '') and (v <> '0.0.0.0') then Result := False;
end;
