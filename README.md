# BK Multimedia Player (Windows) 1.0.4

BK Multimedia Player is a fast, lightweight music and video player for Windows, written in plain C using Win32 and Media Foundation. It is the Windows edition of the Android app BK Multimedia Player and is designed first for blind and low-vision users. Every feature works from the keyboard, the menus open with Alt like a normal menu bar, and messages are spoken through NVDA or Narrator.

## What is this project for?
To give screen-reader users one accessible player with powerful sound controls, subtitles, VLC-quality video tools and YouTube, without needing a mouse or a heavy program. It plays your songs and videos, lets you shape the sound, reads subtitles aloud, and keeps working the way you set it up.

## Features

**Playback**
- Plays music and video with playlists, add files or whole folders, shuffle, repeat all, and continue where you stopped
- Optional VLC video engine for MKV, FLV, TS, M2TS, VOB, OGV, DIVX, ASF, RM, RMVB, F4V, MXF and more
- Extra audio formats such as MKA, APE, WV, AC3, DTS, TTA, AMR, MPC and DSF
- Playback speed from 0.25x to 4x
- Aspect ratio, crop, zoom, deinterlace, rotate and flip
- A-B loop, chapters, frame by frame, snapshots, and switching between audio tracks
- Hardware decoding and always on top options
- Play a network stream from the clipboard
- "Play with BK Multimedia Player" in the Explorer menu for songs, videos and folders; files are sent to the player that is already running

**Sound Studio (Audio menu)**
- Equaliser with preamp, reverb, echo and surround echo
- Subwoofer, stereo options and special sound effects
- 5.1, 7.1 and 9.1 surround, speaker delay and sound mastering
- Audio delay earlier or later with J and K
- The same effects also apply to the sound of the YouTube window

**Subtitles (Subtitle menu)**
- Loads .srt, .vtt, .ass, .ssa, .sub and .smi files automatically when they share the video's name
- Reads subtitles built into MKV, WebM, MP4, M4V, MOV, 3GP and AVI videos
- Online subtitle search and download
- Subtitles can be read aloud by NVDA or Narrator, your choice
- Subtitle delay earlier or later with G and H

**YouTube (Video menu or Y key)**
- Shows the real YouTube website inside the player
- Your own controls: rewind 10 seconds, forward 10 seconds, play or pause, speed and quality (Auto, 144p to 2160p)
- Autoplay on or off, and the choice is remembered
- Suggested videos, search results and home page videos appear in the player's own list; Up and Down to move, Enter to play
- Show or hide the page's own control bar without losing your buttons
- Closing the window keeps YouTube playing in the background; press Y to bring it back

**Other**
- Backup all settings and restore them later from the File menu
- Menus: File, Audio, Video, Subtitle and Help
- The main screen also has Tutorial and Check updates buttons (the same as Help > Show tutorial and Help > Check for updates)
- F2 shows or hides the player controls while a video plays
- Special effects (X) include Forest ambience: the song sounds as if it plays among the trees
- Instruments (Audio menu, Ctrl+I): play a piano, tabla, violin, flute, drum set or mridangam with the computer keyboard. A S D F G H J K L ; are the white keys, W E T Y U O P the black keys, 1 to 6 choose the instrument, Z and X change the octave. On the tabla: A Dha, S Dhin, D Na, F Tin, G Tun, H Te, J Ge, K Ke. On the mridangam: A Tha, S Thi, D Nam, F Din, G Ta, H Thom, J Dheem, K Chapu. On the drum set: A kick, S snare, D closed hat, F open hat, G H J toms, K crash, L ride, ; side stick, W clap, E cowbell, T splash
- Recording: in the Instruments window, F9 records what you play, F8 plays it back and F7 saves it as a WAV file
- Studio recording (Audio menu, Ctrl+Shift+R): wear headphones, press F9, and your microphone (and the instruments) are recorded while the song plays. Then listen to the mix, set the song volume, your volume and the timing, and save the whole mix or only your recording as WAV. Up to 10 minutes per recording
- A page-by-page tutorial (22 pages: every menu, window and shortcut key). It opens full size when the program starts, until you tick "Don't show this tutorial at startup", and any time from Help > Show tutorial

## How to use
1. Install BK Multimedia Player with the installer, or run BKPlayer.exe.
2. Open the program. Press Alt to reach the menus: File, Audio, Video, Subtitle, Help.
3. From the File menu, add files or a folder to the song list.
4. Press Play (Alt+P) or Enter on a song. Use the Up and Down arrows for volume and Shift+Left or Shift+Right to jump 10 seconds.
5. Open the Audio menu to tune the sound, and the Subtitle menu for subtitles.
6. Press Y for YouTube, or use Video menu > YouTube.
7. Lost? Open Help > Show tutorial. Alt+N or Ctrl+Page Down is the next page, Alt+P or Ctrl+Page Up the previous page, Alt+G goes to any page, Alt+S or Esc skips it, Alt+D means don't show it at startup. Tab moves between the text, Previous page, Next page, Skip tutorial, the check box and the page list.

## Main keys
- F2: show or hide controls
- E: equaliser, R: reverb, C: echo, W: subwoofer, X: special effects, B: stereo options
- T: subtitles, O: online subtitles, G and H: subtitle delay
- Y: YouTube
- [ and ]: speed, = normal speed
- Q: aspect ratio, I: video adjustments
- U: A-B loop, period: frame by frame
- F3 and Shift+F3: next and previous audio track
- Shift+S: snapshot
- Page Down and Page Up: next and previous chapter (video screen)
- J and K: audio delay, V, L, A, D, Z, M: more sound pages

## Requirements
- 64-bit Windows 10 or 11
- Microsoft Edge WebView2 Runtime for the YouTube window (already part of Windows 11; the installer adds it if it is missing)
- Internet for YouTube, online subtitles and network streams
- Windows 11 Smart App Control may block an unsigned program; allow it or run it from the installer

## Build from source
Double-click MAKE_APP.bat. It downloads the C compiler, the VLC engine and WebView2, builds BKPlayer.exe and prepares the installer. Progress is written to install_log.txt, which opens in Notepad when finished. You can also build with build_mingw.bat, build_msvc.bat or the GitHub Actions workflow.

## Project files
bkplayer.c (source), bkplayer.rc, bkplayer.manifest, MAKE_APP.bat and MAKE_APP.ps1, get_vlc.ps1, get_webview2.ps1, BKPlayer_setup.iss (installer), README_VLC.txt (VLC details).
