/*
 * BK Multimedia Player - Windows edition, plain C (Win32 + Media Foundation)
 * Tutorial: a big page-by-page guide (22 pages, every menu and shortcut key). It opens full size when the program starts (until "Don't show this tutorial at startup" is ticked), and from Help > Show tutorial.
 * Version 1.0.4: RECORDING. Instruments window: record what you play (F9 record, F8 play back, F7 save as WAV). New Studio recording window (Audio menu, Ctrl+Shift+R): record your microphone and the instruments while a song plays, listen to the mix, save the mix or only your recording.
 * Version 1.0.3: Instruments window (piano, tabla, violin, flute, drum set, mridangam; Audio menu, Ctrl+I). Version 1.0.2: new Forest ambience special effect, new tutorial. Version 1.0.1: license screen removed for the first public release; automatic update check (Help > Check for updates) using GitHub releases.
 * Version 0.2 - playback engine changed from MCI to Media Foundation (MFPlay),
 * the same engine Windows Media Player / Movies & TV use. It plays MP3, WAV,
 * WMA, M4A/AAC, MP4 (H.264), WMV, AVI and more, depending on the Windows codecs.
 *
 * Version 1.3: VLC ENGINE. The real VLC playback engine (libVLC: FFmpeg codecs, 400+ plugins) is downloaded by MAKE_APP.bat into the
 * Version 1.4: YouTube is back as the real YouTube website inside the player (WebView2), like the Android app.  Video menu > YouTube, or the Y key.
 *   vlc folder and plays all video (MKV, HEVC, AV1, FLV, TS, VOB, ...).  New VLC video tools in the Video menu: playback speed
 *   ([ ] =), aspect ratio (Q), crop, zoom, deinterlace, rotate/flip, brightness/contrast/saturation/hue/gamma (I), snapshot
 *   (Shift+S), frame by frame (.), A-B loop (U), chapters (PgUp/PgDn), subtitle tracks and delay (G/H), audio delay (J/K),
 *   continue where you stopped, hardware decoding, always on top, network stream from the clipboard.
 *   Video engine can be switched to the Windows engine (then the Sound Studio effects also work on video sound).
 * Version 1.3: FIX: the Video menu showed nothing (it was emptied when it opened).  All YouTube options removed (window, Y key, yt-dlp).
 * Version 1.0: VIDEO SCREEN FIX: the Open files button (and every other control) no longer stays on the video.
 *   NEW Sound Studio pages: ECHO (delay, feedback, echo level, original level, surround spread = ping-pong
 *   left/right, with presets) and SUBWOOFER (deep bass: crossover, level, punch). Keys: C echo, W subwoofer, X special effects, B stereo options,
 *   V virtualizer 3D, L bass boost, A amplifier, D speaker delay, Z surround 5.1/7.1/9.1, M sound mastering, Y YouTube.
 * Version 0.9: subtitles are read with NVDA (first choice) or Windows Narrator (second choice).
 *   NVDA is spoken to directly (NVDA controller client DLL, or an accessible alert when the DLL is absent).
 * Version 0.8: ONLINE SUBTITLES (key O / Subtitles window): search and download from OpenSubtitles.com,
 *   language list, API key + optional account, like the Android app.
 * Version 0.7: SUBTITLE READER (key T / Subtitles button): show on screen, read aloud, screen reader,
 *   speech rate, pitch, volume - the same settings as the Android app.
 * Version 0.6: reverb rebuilt to be the same as VLC's Spatializer (Freeverb, VLC constants and defaults).
 * Version 0.5: SOUND STUDIO window (button / key E or R): combo box with Equaliser and Reverb.
 *   Reverb has Room size, Room width, Wet, Dry and Damp like VLC / the Android app.
 * Version 0.4: 10-band EQUALISER (same bands, presets and preamp as the Android app).
 *   Sound is now decoded by our own engine so the equaliser works on every file.
 *   Key: E or the Equaliser button opens it.
 * Version 0.3: for VIDEO the main screen shows only the video. All the
 * controls come up as a menu with the Application key (or Shift+F10 / right
 * click). For AUDIO the full screen with all buttons is shown.
 *
 * Keys:
 *   Application key / Shift+F10 / right click   controls menu
 *   Space              pause / resume            S      stop
 *   F                  full screen (video)       Esc    leave full screen
 *   Left / Right       back / forward 5 seconds
 *   Shift+Left/Right   10 seconds
 *   Alt+Left/Right     1 minute
 *   Ctrl+Left/Right    5 minutes
 *   Up / Down          volume +5 / -5
 *   N / P              next / previous           Ctrl+O open files
 *   E equaliser   R reverb   C echo   W subwoofer   X special effects   B stereo   V 3D   L bass   A amplifier   D speaker delay   Z surround   M mastering   T subtitles   O online subtitles
 */

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <propidl.h>
#include <math.h>
#include <mmsystem.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <mfplay.h>
#include <oleauto.h>
#include <winhttp.h>
#include <wincrypt.h>
#include <sapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>

#ifdef _MSC_VER
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "winhttp.lib")
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

#define APP_NAME   L"BK Multimedia Player"
#define APP_VERSION L"1.0.4"            /* raise this (and AppVersion in BKPlayer_setup.iss) for a new release */
#ifndef CHILDID_SELF
#define CHILDID_SELF 0
#endif

#define WM_MF_EVENT (WM_APP + 1)
#define WM_ENGINE_END (WM_APP + 2)

enum {
    IDC_OPEN = 101, IDC_FOLDER, IDC_REMOVE, IDC_CLEAR, IDC_SHUFFLE, IDC_REPEAT,
    IDC_LIST, IDC_PREV, IDC_PLAY, IDC_STOP, IDC_NEXT,
    IDC_POSLBL, IDC_POS, IDC_TIME, IDC_VOLLBL, IDC_VOL, IDC_VOLTXT,
    IDC_STATUS, IDC_VIDEO,
    ID_VOLUP, ID_VOLDN, ID_FWD, ID_BACK,
    ID_FULL, ID_SHOWCTRL, ID_SHOWPLAY, ID_BACKUP, ID_RESTORE, ID_SHUF, ID_REP, ID_EXIT, ID_MENU, IDC_EQ, ID_EQ, ID_RV,
    IDC_SUB, ID_SUB, ID_SUBSHOW, ID_SUBREAD, IDC_SUBTEXT, ID_ONLINE, ID_CODECS,
    ID_ECHO, ID_SUBW, ID_SHELL, ID_FX, ID_STEREO, ID_GP0, ID_GP1, ID_GP2, ID_GP3, ID_GP4, ID_GP5, ID_YT, ID_TUTORIAL, ID_CONTACT, ID_UPDATE, ID_INSTR, ID_RECSTUDIO
};

enum { ST_STOP = 0, ST_PLAY = 1, ST_PAUSE = 2 };

/* ---------------------------------------------------------------- state */
static HINSTANCE gInst;
static HWND hMain, hOpen, hFolder, hRemove, hClear, hShuffle, hRepeat, hList;
static HWND hTutBtn, hUpdBtn;                  /* the Tutorial and Check updates buttons of the main screen */
static HWND hPrev, hPlay, hStop, hNext, hEqBtn, hSubBtn, hSubText, hPosLbl, hPos, hTime;
static HFONT gSubFont;
static int gSubShow = 1;       /* show subtitles on the video screen */
static int gCueN;              /* number of subtitle lines loaded */
static HWND hVolLbl, hVol, hVolTxt, hStatus, hVideo;
static HFONT gFont;
static HACCEL gAccel;

static wchar_t **gPl;          /* playlist paths */
static int gN, gCap, gCur = -1;
static IMFPMediaPlayer *gPlayer;   /* NULL when nothing is loaded */
static int gHasVideo;
static int gState = ST_STOP;
static int gVol = 80;          /* 0..100 */
static int gSeeking;
static DWORD gLen;             /* length in ms (0 until known) */
static DWORD gLastShown = 0xFFFFFFFF;
static int gVideoUi;           /* 1 = only the video is shown (controls hidden) */
static int gShowControls;      /* user asked to keep the controls on screen */
static int gAudioCtl = 1;      /* 1 = player controls (Play, Pause, Stop, Repeat...) are shown in audio mode */
static int gFull;              /* full screen */
static WINDOWPLACEMENT gSavePl;
static LONG gSaveStyle;

static void UpdateMode(void);
static void SubClear(void);
static void ShowOnline(void);
static void ShowYoutube(void);
static void YtPauseForPlayer(void);
static void ShowCodecs(void);
static int  ShellIsOn(void);
static void ShellRegister(int on);
static int  SubWant(void);
static void SubAutoLoad(const wchar_t *video);
static void SubTick(DWORD pos, int playing);
static void ToggleFull(void);
static HMENU gMenuBar;
static void ShowMenu(void);
static int  SpeakViaReader(const wchar_t *text);
static int  gVlc;                      /* 1 = the VLC engine (libVLC) is playing */
static int  gSubDelay;                 /* subtitle delay in ms (+ = later) */
static int  gCueShown;
static void VlcApplyVolume(void);
static void VlcApplyEq(void);
static void VlcMenuRefresh(HMENU hm);
static void VlcCommand(int id);
static void PlayIndex(int i);
static void StopMedia(void);
static void SeekTo(DWORD ms);
static void OnTrackEnd(void);
static void AddFile(const wchar_t *path);
static unsigned SubHash(const wchar_t *s);
static void IniPath(wchar_t *out, size_t n);
static void IniInt(const wchar_t *sec, const wchar_t *key, int v, const wchar_t *ini);
static BOOL CALLBACK SetFontProc(HWND h, LPARAM lp);

/* position type "100 nanosecond units" is the null GUID */
static const GUID kPos100ns = { 0, 0, 0, { 0, 0, 0, 0, 0, 0, 0, 0 } };

/* -------------------------------------------------------------- helpers */
static void Fmt(wchar_t *dst, size_t n, const wchar_t *f, ...)
{
    va_list a;
    va_start(a, f);
    _vsnwprintf(dst, n, f, a);
    va_end(a);
    dst[n - 1] = 0;
}

static const wchar_t *FileName(const wchar_t *p)
{
    const wchar_t *s;
    s = wcsrchr(p, L'\\');
    return s ? s + 1 : p;
}

static void FmtTime(DWORD ms, wchar_t *out, size_t n)
{
    DWORD s = ms / 1000, h = s / 3600, m = (s / 60) % 60, sec = s % 60;
    if (h) Fmt(out, n, L"%lu:%02lu:%02lu", h, m, sec);
    else   Fmt(out, n, L"%lu:%02lu", m, sec);
}

static void ShowTime(DWORD pos)
{
    wchar_t a[32], b[32], t[80];
    if (pos / 1000 == gLastShown) return;
    gLastShown = pos / 1000;
    FmtTime(pos, a, 32);
    FmtTime(gLen, b, 32);
    Fmt(t, 80, L"%ls / %ls", a, b);
    SetWindowTextW(hTime, t);
}

static void SetStatus(const wchar_t *s)
{
    SetWindowTextW(hStatus, s);
}

static void HrText(HRESULT hr, wchar_t *out, size_t n)
{
    DWORD r = FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
                             NULL, (DWORD)hr, 0, out, (DWORD)n, NULL);
    if (!r) {
        HMODULE h = LoadLibraryExW(L"mfplat.dll", NULL, LOAD_LIBRARY_AS_DATAFILE);
        if (h) {
            r = FormatMessageW(FORMAT_MESSAGE_FROM_HMODULE | FORMAT_MESSAGE_IGNORE_INSERTS,
                               h, (DWORD)hr, 0, out, (DWORD)n, NULL);
            FreeLibrary(h);
        }
    }
    if (!r) out[0] = 0;
    {
        size_t l = wcslen(out);
        while (l && (out[l - 1] == L'\r' || out[l - 1] == L'\n' || out[l - 1] == L' ')) out[--l] = 0;
        Fmt(out + l, n - l, L" (code 0x%08lX)", (unsigned long)hr);
    }
}

static const wchar_t *kMediaExt[] = {
    L".mp3", L".wav", L".wma", L".m4a", L".aac", L".flac", L".ogg", L".opus",
    L".mid", L".midi", L".mp4", L".m4v", L".avi", L".wmv", L".mkv", L".mov",
    L".mpg", L".mpeg", L".3gp", L".webm", L".flv", L".ts", L".m2ts", L".mts", L".vob", L".ogv", L".divx", L".asf",
    L".rm", L".rmvb", L".f4v", L".wtv", L".mxf", L".mka", L".ape", L".wv", L".ac3", L".dts", L".tta", L".amr", L".mpc", L".dsf"
};
#define N_MEDIA_EXT ((int)(sizeof(kMediaExt) / sizeof(kMediaExt[0])))

static int HasMediaExt(const wchar_t *p)
{
    const wchar_t **ex = kMediaExt;
    const wchar_t *d = wcsrchr(p, L'.');
    size_t i;
    if (!d) return 0;
    for (i = 0; i < (size_t)N_MEDIA_EXT; i++)
        if (_wcsicmp(d, ex[i]) == 0) return 1;
    return 0;
}

/* ---------------------------------------------- Media Foundation helpers */
static DWORD GetPosMs(void)
{
    PROPVARIANT pv;
    DWORD ms = 0;
    if (!gPlayer) return 0;
    PropVariantInit(&pv);
    if (SUCCEEDED(gPlayer->lpVtbl->GetPosition(gPlayer, &kPos100ns, &pv)))
        ms = (DWORD)((ULONGLONG)pv.hVal.QuadPart / 10000);
    PropVariantClear(&pv);
    return ms;
}

static DWORD GetLenMs(void)
{
    PROPVARIANT pv;
    DWORD ms = 0;
    if (!gPlayer) return 0;
    PropVariantInit(&pv);
    if (SUCCEEDED(gPlayer->lpVtbl->GetDuration(gPlayer, &kPos100ns, &pv)))
        ms = (DWORD)((ULONGLONG)pv.hVal.QuadPart / 10000);
    PropVariantClear(&pv);
    return ms;
}

static void SetPosMs(DWORD ms)
{
    PROPVARIANT pv;
    if (!gPlayer) return;
    PropVariantInit(&pv);
    pv.vt = VT_I8;
    pv.hVal.QuadPart = (LONGLONG)ms * 10000;
    gPlayer->lpVtbl->SetPosition(gPlayer, &kPos100ns, &pv);
}

/* the callback object MFPlay calls with events (may be any thread, so the
   event is copied and posted to the window) */
typedef struct { int type; HRESULT hr; IMFPMediaPlayer *pl; } MfMsg;

static HRESULT STDMETHODCALLTYPE Cb_QI(IMFPMediaPlayerCallback *This, REFIID riid, void **ppv)
{
    /* IUnknown and IMFPMediaPlayerCallback both map to this object */
    static const GUID iidUnknown = { 0x00000000, 0x0000, 0x0000, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    static const GUID iidCb = { 0x766C8FFB, 0x5FDB, 0x4fea, { 0xA2, 0x8D, 0xB9, 0x12, 0x99, 0x6F, 0x51, 0xBD } };
    if (memcmp(riid, &iidUnknown, sizeof(GUID)) == 0 || memcmp(riid, &iidCb, sizeof(GUID)) == 0) {
        *ppv = This;
        return S_OK;
    }
    *ppv = NULL;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE Cb_AddRef(IMFPMediaPlayerCallback *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE Cb_Release(IMFPMediaPlayerCallback *This) { (void)This; return 1; }
static void STDMETHODCALLTYPE Cb_OnEvent(IMFPMediaPlayerCallback *This, MFP_EVENT_HEADER *hdr)
{
    MfMsg *m;
    (void)This;
    m = (MfMsg *)malloc(sizeof(MfMsg));
    if (!m) return;
    m->type = (int)hdr->eEventType;
    m->hr = hdr->hrEvent;
    m->pl = hdr->pMediaPlayer;
    if (!PostMessageW(hMain, WM_MF_EVENT, 0, (LPARAM)m)) free(m);
}

static IMFPMediaPlayerCallbackVtbl gCbVtbl = { Cb_QI, Cb_AddRef, Cb_Release, Cb_OnEvent };
static IMFPMediaPlayerCallback gCb = { &gCbVtbl };

/* ===================================================== EQUALISER (10 bands) */
#define EQ_BANDS      10
#define EQ_PRESETS_N  36
#define EQ_STRENGTH   2.0     /* same as the Android app: 1.0 = exactly the slider, 2.0 = twice as strong */
#define ENG_RATE      48000
#define BK_PI         3.14159265358979323846

static const double kEqHz[EQ_BANDS] = { 60, 170, 310, 600, 1000, 3000, 6000, 12000, 14000, 16000 };
static const wchar_t *kEqName[EQ_BANDS] = {
    L"60 Hz", L"170 Hz", L"310 Hz", L"600 Hz", L"1 kHz", L"3 kHz", L"6 kHz", L"12 kHz", L"14 kHz", L"16 kHz"
};

typedef struct { double b0, b1, b2, a1, a2; } Biquad;

static int    gEqOn = 1;
static int    gEqPreset = 1;                 /* 0 = custom, 1..36 = preset number */
static double gEqGain[EQ_BANDS];             /* dB, -20 .. +20 */
static double gEqPre;                        /* preamp dB */
static Biquad gBq[EQ_BANDS];
static int    gBqOn[EQ_BANDS];
static double gBqSt[2][EQ_BANDS][4];         /* x1 x2 y1 y2 per channel per band */
static double gPreLin = 1.0;
static CRITICAL_SECTION gCs;

/* Build the ten peaking filters (VLC style, one octave wide). */
static void EqBuild(Biquad *nb, int *on, double *preLin)
{
    int k;
    for (k = 0; k < EQ_BANDS; k++) {
        double g = gEqGain[k];
        memset(&nb[k], 0, sizeof(Biquad));
        on[k] = 0;
        if (!gEqOn || fabs(g) < 0.01) continue;
        {
            double A  = pow(10.0, g * EQ_STRENGTH / 40.0);
            double w0 = 2.0 * BK_PI * kEqHz[k] / ENG_RATE;
            double s = sin(w0), c = cos(w0);
            double alpha = s * sinh(log(2.0) / 2.0 * w0 / s);
            double b0 = 1.0 + alpha * A, b1 = -2.0 * c, b2 = 1.0 - alpha * A;
            double a0 = 1.0 + alpha / A, a1 = -2.0 * c, a2 = 1.0 - alpha / A;
            nb[k].b0 = b0 / a0; nb[k].b1 = b1 / a0; nb[k].b2 = b2 / a0;
            nb[k].a1 = a1 / a0; nb[k].a2 = a2 / a0;
            on[k] = 1;
        }
    }
    *preLin = gEqOn ? pow(10.0, gEqPre / 20.0) : 1.0;
}

static void EqRebuild(void)
{
    Biquad nb[EQ_BANDS];
    int on[EQ_BANDS];
    double pre;
    EqBuild(nb, on, &pre);
    EnterCriticalSection(&gCs);
    memcpy(gBq, nb, sizeof(gBq));
    memcpy(gBqOn, on, sizeof(gBqOn));
    gPreLin = pre;
    LeaveCriticalSection(&gCs);
    VlcApplyEq();
}

/* one stereo frame through preamp + all active bands */
static void EqProcess(double *l, double *r)
{
    int ch, k;
    double v[2];
    v[0] = *l * gPreLin;
    v[1] = *r * gPreLin;
    for (ch = 0; ch < 2; ch++) {
        double x = v[ch];
        for (k = 0; k < EQ_BANDS; k++) {
            double *st, y;
            if (!gBqOn[k]) continue;
            st = gBqSt[ch][k];
            y = gBq[k].b0 * x + gBq[k].b1 * st[0] + gBq[k].b2 * st[1]
                - gBq[k].a1 * st[2] - gBq[k].a2 * st[3];
            st[1] = st[0]; st[0] = x;
            st[3] = st[2]; st[2] = y;
            x = y;
        }
        v[ch] = x;
    }
    *l = v[0];
    *r = v[1];
}

/* gentle limiter so big boosts do not crackle */
static double EqSoft(double x)
{
    double a = fabs(x), y;
    if (a <= 0.8) return x;
    y = 0.8 + 0.2 * tanh((a - 0.8) / 0.2);
    return x < 0 ? -y : y;
}

static short EqToPcm(double x)
{
    int v = (int)(x * 32767.0);
    if (v > 32767) v = 32767;
    if (v < -32767) v = -32767;
    return (short)v;
}

static const wchar_t *kPresetName[EQ_PRESETS_N] = {
    L"Flat", L"Bass Boost", L"Bass Reducer", L"Treble Boost", L"Vocal", L"Rock", L"Pop", L"Jazz", L"Classical", L"Dance", L"Hip Hop", L"Electronic", L"Acoustic", L"Loudness", L"Late Night", L"Small Speakers", L"Classical Studio", L"Club", L"Dance Floor", L"Full Bass", L"Full Bass & Treble", L"Full Treble", L"Headphones", L"Large Hall", L"Live", L"Party", L"Pop Bright", L"Reggae", L"Rock Punch", L"Ska", L"Soft", L"Soft Rock", L"Techno", L"BK: Rich Heavy Crystal", L"BK: Deep Bass Crystal", L"BK: Heavy Concert"
};
/* band gains in tenths of a dB (same table as the Android app) */
static const short kPresetLevel[EQ_PRESETS_N][EQ_BANDS] = {
    {0,0,0,0,0,0,0,0,0,0},
    {60,41,24,7,0,0,0,0,0,0},
    {-50,-31,-14,0,0,0,0,0,0,0},
    {0,0,0,3,10,32,52,66,68,70},
    {-20,-1,16,33,40,28,8,-6,-8,-10},
    {40,21,4,-10,-10,22,36,46,48,50},
    {9,34,37,22,0,-10,2,16,18,20},
    {20,14,8,-20,-20,6,22,36,38,40},
    {40,30,14,-20,-20,12,26,36,38,40},
    {50,17,0,-5,-20,-30,-12,0,0,0},
    {50,30,18,-10,-10,-2,8,26,28,30},
    {40,6,-6,-9,20,10,28,46,48,50},
    {30,16,13,20,20,30,24,14,12,10},
    {41,6,-3,-10,-10,12,32,46,48,50},
    {-30,-1,16,30,30,8,-12,-26,-28,-30},
    {60,31,14,-3,-10,-4,12,26,28,30},
    {0,0,0,0,0,0,-71,-71,-71,-96},
    {0,0,80,56,56,56,32,0,0,0},
    {96,72,24,0,0,-56,-72,-72,0,0},
    {-80,96,96,56,16,-40,-80,-104,-112,-112},
    {72,56,0,-72,-48,16,80,112,120,120},
    {-96,-96,-96,-96,-40,24,112,160,160,168},
    {48,112,56,-32,-24,16,48,96,128,144},
    {104,104,56,56,0,-48,-48,-48,0,0},
    {-48,0,40,56,56,56,40,24,24,24},
    {72,72,0,0,0,0,0,0,72,72},
    {-16,48,72,80,56,0,-24,-24,-16,-16},
    {0,0,-8,-56,0,64,64,0,0,0},
    {80,48,-56,-80,-32,40,88,112,112,112},
    {-24,-48,-40,0,40,56,88,96,112,96},
    {48,16,0,-24,0,40,80,96,112,120},
    {40,40,24,0,-40,-56,-32,0,24,88},
    {80,56,0,-56,-48,0,80,96,96,88},
    {90,80,20,-30,-10,30,50,60,60,50},
    {130,100,30,-40,-20,20,40,50,50,40},
    {100,70,10,-20,0,30,60,70,70,60},
};
static const short kPresetPre[EQ_PRESETS_N] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,120,60,50,50,40,30,40,50,70,60,50,80,50,60,50,70,50,60,70,60};

/* ====================================================================== REVERB
 * Same reverb as VLC's "Spatializer" (public-domain Freeverb "revmodel"):
 *   8 parallel damped comb filters + 4 series all-pass filters per channel,
 *   input scaled by SPAT_AMP 0.3, fixed gain 0.015, scaleroom 0.28 + offset 0.7,
 *   scaledamp 0.4, scalewet 3, scaledry 2, stereo spread 23, delay lengths as in VLC.
 * Sliders: Room size 0-110 (= 0.00-1.10), Room width, Wet, Dry, Damp 0-100 (= 0.00-1.00).
 * VLC defaults: size 0.85, width 1.0, wet 0.4, dry 0.5, damp 0.5. */
#define RV_COMBS   8
#define RV_ALLPS   4
#define RV_SPREAD  23
#define RV_AMP     0.3f           /* VLC SPAT_AMP */
#define RV_GAIN    0.015f         /* Freeverb fixedgain */

typedef struct { float *buf; int len, pos; float store; } RvComb;
typedef struct { float *buf; int len, pos; } RvAllp;

static const int kCombTune[RV_COMBS] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
static const int kAllpTune[RV_ALLPS] = { 556, 441, 341, 225 };

static int gRvOn = 0, gRvSize = 85, gRvWidth = 100, gRvWet = 40, gRvDry = 50, gRvDamp = 50;
static float gRvCombMem[2][RV_COMBS][1700];
static float gRvAllpMem[2][RV_ALLPS][600];
static RvComb gRvComb[2][RV_COMBS];
static RvAllp gRvAllp[2][RV_ALLPS];
static int   gRvAct;
static float gRvRoom = 0.98f, gRvDamp1 = 0.2f, gRvDamp2 = 0.8f, gRvWet1 = 1.2f, gRvWet2 = 0.0f, gRvDryG = 1.0f;

static void RvInit(void)           /* attach the delay lines (once) */
{
    int ch, i;
    for (ch = 0; ch < 2; ch++) {
        for (i = 0; i < RV_COMBS; i++) {
            gRvComb[ch][i].buf = gRvCombMem[ch][i];
            gRvComb[ch][i].len = kCombTune[i] + ch * RV_SPREAD;
        }
        for (i = 0; i < RV_ALLPS; i++) {
            gRvAllp[ch][i].buf = gRvAllpMem[ch][i];
            gRvAllp[ch][i].len = kAllpTune[i] + ch * RV_SPREAD;
        }
    }
}

static void RvClear(void)          /* silence the tail (caller holds gCs or the engine is idle) */
{
    int ch, i;
    for (ch = 0; ch < 2; ch++) {
        for (i = 0; i < RV_COMBS; i++) {
            memset(gRvCombMem[ch][i], 0, sizeof(gRvCombMem[ch][i]));
            gRvComb[ch][i].pos = 0;
            gRvComb[ch][i].store = 0;
        }
        for (i = 0; i < RV_ALLPS; i++) {
            memset(gRvAllpMem[ch][i], 0, sizeof(gRvAllpMem[ch][i]));
            gRvAllp[ch][i].pos = 0;
        }
    }
}

static int RvClamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

static void RvRebuild(void)        /* VLC / Freeverb parameter scaling */
{
    float room, damp, wet, dry, width, wet1, wet2;
    gRvSize  = RvClamp(gRvSize, 0, 110);
    gRvWidth = RvClamp(gRvWidth, 0, 100);
    gRvWet   = RvClamp(gRvWet, 0, 100);
    gRvDry   = RvClamp(gRvDry, 0, 100);
    gRvDamp  = RvClamp(gRvDamp, 0, 100);

    room  = (gRvSize / 100.0f) * 0.28f + 0.7f;        /* setroomsize */
    if (room > 0.995f) room = 0.995f;                 /* keep the tail from growing for ever */
    damp  = (gRvDamp / 100.0f) * 0.4f;                /* setdamp  */
    wet   = (gRvWet / 100.0f) * 3.0f;                 /* setwet   */
    dry   = (gRvDry / 100.0f) * 2.0f;                 /* setdry   */
    width = gRvWidth / 100.0f;
    wet1  = wet * (width / 2.0f + 0.5f);
    wet2  = wet * ((1.0f - width) / 2.0f);

    EnterCriticalSection(&gCs);
    gRvRoom = room;
    gRvDamp1 = damp;
    gRvDamp2 = 1.0f - damp;
    gRvWet1 = wet1;
    gRvWet2 = wet2;
    gRvDryG = dry;
    gRvAct = gRvOn;
    LeaveCriticalSection(&gCs);
}

static float RvUnd(float x) { return (x > -1e-20f && x < 1e-20f) ? 0.0f : x; }

static void RvProcess(double *l, double *r)
{
    int i, j;
    float inL, inR, input, outL = 0.0f, outR = 0.0f;
    if (!gRvAct) return;
    inL = (float)*l * RV_AMP;                        /* VLC: in = in * SPAT_AMP */
    inR = (float)*r * RV_AMP;
    input = (inL + inR) * RV_GAIN;
    for (i = 0; i < RV_COMBS; i++) {
        RvComb *c = &gRvComb[0][i];
        float o = c->buf[c->pos];
        c->store = RvUnd(o * gRvDamp2 + c->store * gRvDamp1);
        c->buf[c->pos] = input + c->store * gRvRoom;
        if (++c->pos >= c->len) c->pos = 0;
        outL += o;
        c = &gRvComb[1][i];
        o = c->buf[c->pos];
        c->store = RvUnd(o * gRvDamp2 + c->store * gRvDamp1);
        c->buf[c->pos] = input + c->store * gRvRoom;
        if (++c->pos >= c->len) c->pos = 0;
        outR += o;
    }
    for (j = 0; j < RV_ALLPS; j++) {
        RvAllp *a = &gRvAllp[0][j];
        float b = a->buf[a->pos];
        a->buf[a->pos] = outL + b * 0.5f;
        outL = -outL + b;
        if (++a->pos >= a->len) a->pos = 0;
        a = &gRvAllp[1][j];
        b = a->buf[a->pos];
        a->buf[a->pos] = outR + b * 0.5f;
        outR = -outR + b;
        if (++a->pos >= a->len) a->pos = 0;
    }
    *l = outL * gRvWet1 + outR * gRvWet2 + inL * gRvDryG;
    *r = outR * gRvWet1 + outL * gRvWet2 + inR * gRvDryG;
}

/* ====================================================================== ECHO (stereo / surround ping-pong)
 * A delay line per channel with feedback.  "Surround spread" 0 = a plain stereo echo (left repeats on the
 * left, right on the right); 100 = full ping-pong (the echo jumps left, right, left ... around the listener).
 * Delay 10-1000 ms, Feedback 0-90 %, Echo level (wet) 0-100, Original level (dry) 0-100. */
#define EC_MAX 48128                           /* more than 1000 ms at 48 kHz */

static int   gEcOn = 0, gEcDelay = 300, gEcFb = 40, gEcWet = 40, gEcDry = 100, gEcSpread = 60;
static float gEcBuf[2][EC_MAX];
static int   gEcPos, gEcAct, gEcLen = 14400;
static float gEcFbG = 0.4f, gEcWetG = 0.4f, gEcDryG = 1.0f, gEcSp = 0.6f;

static void EcClear(void)          /* silence the echo tail (caller holds gCs or the engine is idle) */
{
    memset(gEcBuf, 0, sizeof(gEcBuf));
    gEcPos = 0;
}

static void EcRebuild(void)
{
    gEcDelay  = RvClamp(gEcDelay, 10, 1000);
    gEcFb     = RvClamp(gEcFb, 0, 90);
    gEcWet    = RvClamp(gEcWet, 0, 100);
    gEcDry    = RvClamp(gEcDry, 0, 100);
    gEcSpread = RvClamp(gEcSpread, 0, 100);
    EnterCriticalSection(&gCs);
    gEcLen  = gEcDelay * (ENG_RATE / 1000);
    if (gEcLen >= EC_MAX) gEcLen = EC_MAX - 1;
    gEcFbG  = gEcFb / 100.0f;
    gEcWetG = gEcWet / 100.0f;
    gEcDryG = gEcDry / 100.0f;
    gEcSp   = gEcSpread / 100.0f;
    gEcAct  = gEcOn;
    LeaveCriticalSection(&gCs);
}

static void EcProcess(double *l, double *r)
{
    float inL, inR, dL, dR, wl, wr, pl, pr;
    int rp;
    if (!gEcAct) return;
    inL = (float)*l;
    inR = (float)*r;
    rp = gEcPos - gEcLen;
    if (rp < 0) rp += EC_MAX;
    dL = gEcBuf[0][rp];
    dR = gEcBuf[1][rp];
    wl = inL + gEcFbG * dL;                    /* plain stereo echo */
    wr = inR + gEcFbG * dR;
    pl = inL + gEcFbG * dR;                    /* surround ping-pong: every repeat crosses to the other speaker, */
    pr = inR + gEcFbG * dL;                    /* and both speakers get the same amount (left and right balanced) */
    gEcBuf[0][gEcPos] = RvUnd(wl + (pl - wl) * gEcSp);
    gEcBuf[1][gEcPos] = RvUnd(wr + (pr - wr) * gEcSp);
    if (++gEcPos >= EC_MAX) gEcPos = 0;
    *l = inL * gEcDryG + dL * gEcWetG;
    *r = inR * gEcDryG + dR * gEcWetG;
}

/* ====================================================================== SUBWOOFER
 * Adds deep bass: the bass of both channels is taken (2nd order low-pass, no phase cancelling), optionally
 * "punched" with soft saturation so it is also heard on small speakers and headphones, and mixed back in.
 * Crossover 40-200 Hz (the highest bass frequency that is added), Level 0-100, Punch 0-100. */
typedef struct { float b0, b1, b2, a1, a2, z1, z2; } SwBq;

static int   gSwOn = 0, gSwFreq = 80, gSwLevel = 50, gSwPunch = 30;
static SwBq  gSwF;
static float gSwGain = 1.5f, gSwPk = 0.3f;
static int   gSwAct;

static void SwClear(void)
{
    gSwF.z1 = gSwF.z2 = 0.0f;
}

static void SwRebuild(void)
{
    double w0, cw, al, a0;
    float b0, b1, a1, a2;
    gSwFreq  = RvClamp(gSwFreq, 40, 200);
    gSwLevel = RvClamp(gSwLevel, 0, 100);
    gSwPunch = RvClamp(gSwPunch, 0, 100);
    w0 = 2.0 * BK_PI * gSwFreq / ENG_RATE;
    cw = cos(w0);
    al = sin(w0) / (2.0 * 0.5);              /* Q 0.5: smooth, never cancels the original */
    a0 = 1.0 + al;
    b0 = (float)(((1.0 - cw) / 2.0) / a0);
    b1 = (float)((1.0 - cw) / a0);
    a1 = (float)((-2.0 * cw) / a0);
    a2 = (float)((1.0 - al) / a0);
    EnterCriticalSection(&gCs);
    gSwF.b0 = b0; gSwF.b1 = b1; gSwF.b2 = b0;
    gSwF.a1 = a1; gSwF.a2 = a2;
    gSwGain = gSwLevel / 100.0f * 3.0f;
    gSwPk = gSwPunch / 100.0f;
    gSwAct = gSwOn;
    LeaveCriticalSection(&gCs);
}

static float SwRun(SwBq *f, float x)
{
    float y = f->b0 * x + f->z1;
    f->z1 = RvUnd(f->b1 * x - f->a1 * y + f->z2);
    f->z2 = RvUnd(f->b0 * x - f->a2 * y);
    return y;
}

static void SwProcess(double *l, double *r)
{
    float m, b, sat;
    if (!gSwAct) return;
    m = (float)((*l + *r) * 0.5);
    b = SwRun(&gSwF, m);
    sat = tanhf(2.5f * b) / 2.5f;
    b += gSwPk * (sat - b);
    b *= gSwGain;
    *l += b;
    *r += b;
}

/* ====================================================================== SPECIAL EFFECTS
 * One effect at a time: Chorus, Flanger, Vibrato, Tremolo, 8D rotating sound, Telephone, Old radio,
 * Underwater, Robot voice, Forest ambience.  Amount 0-100 (depth / how much of the effect is heard), Speed 1-20.
 * Forest ambience: the song plays among the trees. A few soft echoes bounce back from the trunks (stereo, 37 to 163 ms),
 * the leaves take away the harsh high sounds, and a slow breeze moves the echoes. Amount = how deep in the forest,
 * Speed = how fast the breeze moves. */
#define FX_N   10
#define FX_BUF 16384                            /* 341 ms at 48 kHz: the forest echoes are up to 165 ms long */
typedef struct { float b0, b1, b2, a1, a2, z1, z2; } FxBq;

static int    gFxOn = 0, gFxType = 0, gFxAmount = 70, gFxSpeed = 6;
static float  gFxBuf[2][FX_BUF];
static int    gFxPos, gFxAct, gFxKind;
static double gFxPh, gFxCarPh;
static FxBq   gFxF[2][2];                       /* [channel][stage] */
static float  gFxA = 0.7f, gFxHz = 1.5f;
static float  gFxLp[2];                         /* forest: the leaves (a low pass on the echoes) */

static void FxClear(void)
{
    memset(gFxBuf, 0, sizeof(gFxBuf));
    {
        int c, st;
        for (c = 0; c < 2; c++)
            for (st = 0; st < 2; st++) gFxF[c][st].z1 = gFxF[c][st].z2 = 0.0f;
    }
    gFxPos = 0;
    gFxPh = gFxCarPh = 0.0;
    gFxLp[0] = gFxLp[1] = 0.0f;
}

static void FxSetCoef(int stage, int hp, double fc)    /* caller holds gCs */
{
    double w0 = 2.0 * BK_PI * fc / ENG_RATE, cw = cos(w0);
    double al = sin(w0) / (2.0 * 0.70710678), a0 = 1.0 + al;
    float b0, b1, a1, a2;
    int c;
    if (hp) { b0 = (float)(((1.0 + cw) / 2.0) / a0); b1 = (float)(-(1.0 + cw) / a0); }
    else    { b0 = (float)(((1.0 - cw) / 2.0) / a0); b1 = (float)((1.0 - cw) / a0); }
    a1 = (float)((-2.0 * cw) / a0);
    a2 = (float)((1.0 - al) / a0);
    for (c = 0; c < 2; c++) {
        gFxF[c][stage].b0 = b0; gFxF[c][stage].b1 = b1; gFxF[c][stage].b2 = b0;
        gFxF[c][stage].a1 = a1; gFxF[c][stage].a2 = a2;
    }
}

static void FxRebuild(void)
{
    gFxType   = RvClamp(gFxType, 0, FX_N - 1);
    gFxAmount = RvClamp(gFxAmount, 0, 100);
    gFxSpeed  = RvClamp(gFxSpeed, 1, 20);
    EnterCriticalSection(&gCs);
    gFxA  = gFxAmount / 100.0f;
    gFxHz = gFxSpeed * 0.25f;
    if (gFxType == 5)      { FxSetCoef(0, 1, 300.0);  FxSetCoef(1, 0, 3400.0); }   /* telephone */
    else if (gFxType == 6) { FxSetCoef(0, 1, 500.0);  FxSetCoef(1, 0, 2500.0); }   /* old radio */
    else if (gFxType == 7) { FxSetCoef(0, 0, 600.0);  FxSetCoef(1, 0, 600.0); }    /* underwater */
    gFxKind = gFxType;
    gFxAct = gFxOn;
    LeaveCriticalSection(&gCs);
}

static void FxClear2(void)                      /* switching effect while playing: start with a clean delay line */
{
    EnterCriticalSection(&gCs);
    FxClear();
    LeaveCriticalSection(&gCs);
}

static float FxTap(int ch, float d)             /* the signal d samples ago, with interpolation */
{
    float rp = (float)gFxPos - d, fr;
    int i0, i1;
    if (rp < 0.0f) rp += (float)FX_BUF;
    i0 = (int)rp;
    fr = rp - (float)i0;
    if (i0 >= FX_BUF) i0 -= FX_BUF;
    i1 = i0 + 1;
    if (i1 >= FX_BUF) i1 = 0;
    return gFxBuf[ch][i0] * (1.0f - fr) + gFxBuf[ch][i1] * fr;
}

static float FxRunBq(FxBq *f, float x)
{
    float y = f->b0 * x + f->z1;
    f->z1 = RvUnd(f->b1 * x - f->a1 * y + f->z2);
    f->z2 = RvUnd(f->b0 * x - f->a2 * y);
    return y;
}

static void FxProcess(double *l, double *r)
{
    float in[2], out[2], wr[2], a = gFxA, lfo, lfo2, ms = (float)ENG_RATE / 1000.0f;
    int ch;
    if (!gFxAct) return;
    in[0] = (float)*l;
    in[1] = (float)*r;
    lfo  = (float)sin(gFxPh);
    lfo2 = (float)cos(gFxPh);                   /* a quarter turn later: used for the right side */
    gFxPh += 2.0 * BK_PI * (gFxKind == 4 ? gFxHz * 0.2f : gFxKind == 9 ? gFxHz * 0.12f : gFxHz) / ENG_RATE;   /* 8D turns slowly, the forest breeze even slower */
    if (gFxPh > 2.0 * BK_PI) gFxPh -= 2.0 * BK_PI;
    for (ch = 0; ch < 2; ch++) { out[ch] = in[ch]; wr[ch] = in[ch]; }

    switch (gFxKind) {
    case 0:                                     /* chorus */
        for (ch = 0; ch < 2; ch++)
            out[ch] = 0.65f * in[ch] + 0.65f * FxTap(ch, (16.0f + 7.0f * a * (ch ? lfo2 : lfo)) * ms);
        break;
    case 1:                                     /* flanger */
        for (ch = 0; ch < 2; ch++) {
            float del = FxTap(ch, (3.0f + 2.6f * (ch ? lfo2 : lfo)) * ms);
            out[ch] = 0.7f * (in[ch] + del);
            wr[ch] = in[ch] + 0.7f * a * del;
        }
        break;
    case 2:                                     /* vibrato */
        for (ch = 0; ch < 2; ch++)
            out[ch] = FxTap(ch, (6.0f + 5.0f * a * (ch ? lfo2 : lfo)) * ms);
        break;
    case 3: {                                   /* tremolo */
        float g = 1.0f - a * 0.5f * (1.0f + lfo);
        out[0] = in[0] * g;
        out[1] = in[1] * g;
        break;
    }
    case 4: {                                   /* 8D: the sound walks around your head */
        float ang = (lfo * a + 1.0f) * 0.78539816f;
        out[0] = in[0] * (float)cos(ang) * 1.41421356f;
        out[1] = in[1] * (float)sin(ang) * 1.41421356f;
        break;
    }
    case 5:                                     /* telephone */
    case 6:                                     /* old radio */
        for (ch = 0; ch < 2; ch++) {
            float f = FxRunBq(&gFxF[ch][1], FxRunBq(&gFxF[ch][0], in[ch]));
            if (gFxKind == 6) f = tanhf(2.5f * f) * 0.6f;
            out[ch] = in[ch] * (1.0f - a) + f * a;
        }
        break;
    case 7:                                     /* underwater */
        for (ch = 0; ch < 2; ch++) {
            float v = FxTap(ch, (4.0f + 3.0f * (ch ? lfo2 : lfo)) * ms);
            float f = FxRunBq(&gFxF[ch][1], FxRunBq(&gFxF[ch][0], v));
            out[ch] = in[ch] * (1.0f - a) + f * a * 1.6f;
        }
        break;
    case 8: {                                   /* robot voice (ring modulation) */
        float c;
        gFxCarPh += 2.0 * BK_PI * (40.0 + gFxSpeed * 12.0) / ENG_RATE;
        if (gFxCarPh > 2.0 * BK_PI) gFxCarPh -= 2.0 * BK_PI;
        c = (float)sin(gFxCarPh);
        for (ch = 0; ch < 2; ch++)
            out[ch] = in[ch] * (1.0f - a) + in[ch] * c * a * 1.4f;
        break;
    }
    case 9:                                     /* forest ambience: soft echoes from the trees, leaves, a slow breeze */
        for (ch = 0; ch < 2; ch++) {
            static const float tl[2][4] = { { 37.0f, 71.0f, 113.0f, 163.0f }, { 43.0f, 79.0f, 127.0f, 151.0f } };
            static const float tg[4] = { 0.30f, 0.24f, 0.18f, 0.12f };
            float e = 0.0f;
            int k;
            for (k = 0; k < 4; k++)
                e += tg[k] * FxTap(ch, (tl[ch][k] + 1.2f * (((k + ch) & 1) ? lfo2 : lfo)) * ms);
            gFxLp[ch] = RvUnd(gFxLp[ch] + 0.28f * (e - gFxLp[ch]));       /* about 2.5 kHz: leaves soak up the highs */
            out[ch] = in[ch] * (1.0f - 0.2f * a) + gFxLp[ch] * a * 1.25f;
            wr[ch] = in[ch] + gFxLp[ch] * 0.35f * a;                      /* feedback: the echoes fade away slowly */
        }
        break;
    }
    for (ch = 0; ch < 2; ch++) gFxBuf[ch][gFxPos] = RvUnd(wr[ch]);
    if (++gFxPos >= FX_BUF) gFxPos = 0;
    *l = out[0];
    *r = out[1];
}

/* ====================================================================== STEREO OPTIONS
 * Channels: normal, mono, swap left/right, left only, right only, karaoke (reduces the voice in the centre).
 * Stereo width 0-200 (100 normal, 0 mono, 200 extra wide), Balance (0-200, 100 = centre),
 * Headphone crossfeed 0-100 (a little of each side reaches the other ear, more natural on headphones). */
#define SX_MODES 6
static int   gSxOn = 0, gSxMode = 0, gSxWidth = 100, gSxBal = 100, gSxCross = 0;
static float gSxW = 1.0f, gSxGl = 1.0f, gSxGr = 1.0f, gSxC = 0.0f, gSxLpL, gSxLpR;
static int   gSxAct, gSxM;

static void SxClear(void)
{
    gSxLpL = gSxLpR = 0.0f;
}

static void SxRebuild(void)
{
    float bal;
    gSxMode  = RvClamp(gSxMode, 0, SX_MODES - 1);
    gSxWidth = RvClamp(gSxWidth, 0, 200);
    gSxBal   = RvClamp(gSxBal, 0, 200);
    gSxCross = RvClamp(gSxCross, 0, 100);
    bal = (gSxBal - 100) / 100.0f;
    EnterCriticalSection(&gCs);
    gSxM  = gSxMode;
    gSxW  = gSxWidth / 100.0f;
    gSxGl = bal > 0.0f ? 1.0f - bal : 1.0f;
    gSxGr = bal < 0.0f ? 1.0f + bal : 1.0f;
    gSxC  = gSxCross / 100.0f;
    gSxAct = gSxOn;
    LeaveCriticalSection(&gCs);
}

static void SxProcess(double *l, double *r)
{
    float a, b, m, s, t;
    if (!gSxAct) return;
    a = (float)*l;
    b = (float)*r;
    switch (gSxM) {
    case 1: m = (a + b) * 0.5f; a = b = m; break;                       /* mono */
    case 2: t = a; a = b; b = t; break;                                 /* swap */
    case 3: b = a; break;                                               /* left only */
    case 4: a = b; break;                                               /* right only */
    case 5: m = (a + b) * 0.5f; s = (a - b) * 0.5f;                     /* karaoke */
            a = 0.15f * m + s; b = 0.15f * m - s; break;
    default: break;
    }
    if (gSxW != 1.0f) {
        m = (a + b) * 0.5f;
        s = (a - b) * 0.5f * gSxW;
        a = m + s;
        b = m - s;
    }
    if (gSxC > 0.0f) {
        float na, nb;
        gSxLpL += 0.087f * (a - gSxLpL);
        gSxLpR += 0.087f * (b - gSxLpR);
        na = (a + gSxC * 0.5f * gSxLpR) / (1.0f + 0.5f * gSxC);
        nb = (b + gSxC * 0.5f * gSxLpL) / (1.0f + 0.5f * gSxC);
        a = na;
        b = nb;
    }
    *l = a * gSxGl;
    *r = b * gSxGr;
}

/* ====================================================================== MORE SOUND EFFECTS
 * Virtualizer 3D, Bass boost, Amplifier and Speaker delay (left-to-right delay with automatic side swapping). */
typedef struct { float b0, b1, b2, a1, a2, z1, z2; } MxBq;

static float MxRun(MxBq *f, float x)
{
    float y = f->b0 * x + f->z1;
    f->z1 = RvUnd(f->b1 * x - f->a1 * y + f->z2);
    f->z2 = RvUnd(f->b2 * x - f->a2 * y);
    return y;
}

/* ---- Virtualizer 3D: widens the sound around you but keeps the bass in the centre (so it never "goes inside") */
static int   gVtOn = 0, gVtStr = 60;
static float gVtK = 0.6f, gVtLp = 0.0f;
static int   gVtAct;

static void VtDefaults(void) { gVtStr = 60; }
static void VtClear(void) { gVtLp = 0.0f; }

static void VtRebuild(void)
{
    gVtStr = RvClamp(gVtStr, 0, 100);
    EnterCriticalSection(&gCs);
    gVtK = gVtStr / 100.0f;
    gVtAct = gVtOn;
    LeaveCriticalSection(&gCs);
}

static void VtProcess(double *l, double *r)
{
    float m, s, hp;
    if (!gVtAct) return;
    m = (float)((*l + *r) * 0.5);
    s = (float)((*l - *r) * 0.5);
    gVtLp += 0.0327f * (s - gVtLp);             /* side signal below ~250 Hz stays untouched */
    hp = s - gVtLp;
    s += hp * gVtK * 2.0f;
    *l = m + s;                                 /* the centre (voice, bass) is not changed */
    *r = m - s;
}

/* ---- Bass boost: a low shelf, the same on both channels */
static int   gBbOn = 0, gBbLevel = 50, gBbFreq = 100;
static MxBq  gBbF[2];
static int   gBbAct;

static void BbDefaults(void) { gBbLevel = 50; gBbFreq = 100; }
static void BbClear(void) { gBbF[0].z1 = gBbF[0].z2 = gBbF[1].z1 = gBbF[1].z2 = 0.0f; }

static void BbRebuild(void)
{
    double A, w0, cs, sn, al, sq, a0, db;
    float b0, b1, b2, a1, a2;
    gBbLevel = RvClamp(gBbLevel, 0, 100);
    gBbFreq  = RvClamp(gBbFreq, 40, 200);
    db = gBbLevel * 0.15;                       /* up to +15 dB */
    A = pow(10.0, db / 40.0);
    w0 = 2.0 * BK_PI * gBbFreq / ENG_RATE;
    cs = cos(w0);
    sn = sin(w0);
    al = sn / (2.0 * 0.70710678);
    sq = 2.0 * sqrt(A) * al;
    a0 = (A + 1.0) + (A - 1.0) * cs + sq;
    b0 = (float)(A * ((A + 1.0) - (A - 1.0) * cs + sq) / a0);
    b1 = (float)(2.0 * A * ((A - 1.0) - (A + 1.0) * cs) / a0);
    b2 = (float)(A * ((A + 1.0) - (A - 1.0) * cs - sq) / a0);
    a1 = (float)(-2.0 * ((A - 1.0) + (A + 1.0) * cs) / a0);
    a2 = (float)(((A + 1.0) + (A - 1.0) * cs - sq) / a0);
    EnterCriticalSection(&gCs);
    gBbF[0].b0 = gBbF[1].b0 = b0;
    gBbF[0].b1 = gBbF[1].b1 = b1;
    gBbF[0].b2 = gBbF[1].b2 = b2;
    gBbF[0].a1 = gBbF[1].a1 = a1;
    gBbF[0].a2 = gBbF[1].a2 = a2;
    gBbAct = gBbOn;
    LeaveCriticalSection(&gCs);
}

static void BbProcess(double *l, double *r)
{
    if (!gBbAct) return;
    *l = MxRun(&gBbF[0], (float)*l);
    *r = MxRun(&gBbF[1], (float)*r);
}

/* ---- Amplifier: clean gain with a soft limiter, so loud parts do not crackle */
static int   gAmOn = 0, gAmGain = 6, gAmLim = 1;
static float gAmG = 2.0f;
static int   gAmAct, gAmL = 1;

static void AmDefaults(void) { gAmGain = 6; gAmLim = 1; }

static void AmRebuild(void)
{
    gAmGain = RvClamp(gAmGain, 0, 20);
    EnterCriticalSection(&gCs);
    gAmG = (float)pow(10.0, gAmGain / 20.0);
    gAmL = gAmLim ? 1 : 0;
    gAmAct = gAmOn;
    LeaveCriticalSection(&gCs);
}

static float AmSoft(float x)                    /* untouched up to 0.6, then rounds off smoothly towards 1.0 */
{
    float ax = x < 0.0f ? -x : x, y;
    if (ax <= 0.6f) return x;
    y = 0.6f + 0.4f * tanhf((ax - 0.6f) / 0.4f);
    return x < 0.0f ? -y : y;
}

static void AmProcess(double *l, double *r)
{
    float a, b;
    if (!gAmAct) return;
    a = (float)*l * gAmG;
    b = (float)*r * gAmG;
    if (gAmL) { a = AmSoft(a); b = AmSoft(b); }
    *l = a;
    *r = b;
}

/* ---- Speaker delay: the right speaker plays later than the left one (left to right); with "swap" the delayed
 * side changes by itself every interval (crossfaded over 50 ms, so there is no gap or click). */
#define SD_BUF 24576                             /* more than 500 ms at 48 kHz */
static int   gSdOn = 0, gSdDelay = 40, gSdAuto = 0, gSdEvery = 2000;
static float gSdBuf[2][SD_BUF];
static int   gSdPos, gSdLen, gSdAct, gSdSide, gSdCnt, gSdEveryS = 96000;
static float gSdMix;

static void SdDefaults(void) { gSdDelay = 40; gSdAuto = 0; gSdEvery = 2000; }

static void SdClear(void)
{
    memset(gSdBuf, 0, sizeof(gSdBuf));
    gSdPos = 0;
    gSdCnt = 0;
    gSdSide = 0;
    gSdMix = 0.0f;
}

static void SdRebuild(void)
{
    gSdDelay = RvClamp(gSdDelay, 0, 500);
    gSdEvery = RvClamp(gSdEvery, 100, 10000);
    EnterCriticalSection(&gCs);
    gSdLen = gSdDelay * (ENG_RATE / 1000);
    if (gSdLen >= SD_BUF) gSdLen = SD_BUF - 1;
    gSdEveryS = gSdEvery * (ENG_RATE / 1000);
    gSdAct = gSdOn;
    LeaveCriticalSection(&gCs);
}

static void SdProcess(double *l, double *r)
{
    float inL, inR, dL, dR, aL, aR, bL, bR, target;
    int rp;
    if (!gSdAct) return;
    inL = (float)*l;
    inR = (float)*r;
    gSdBuf[0][gSdPos] = inL;
    gSdBuf[1][gSdPos] = inR;
    rp = gSdPos - gSdLen;
    if (rp < 0) rp += SD_BUF;
    dL = gSdBuf[0][rp];
    dR = gSdBuf[1][rp];
    if (++gSdPos >= SD_BUF) gSdPos = 0;
    if (gSdAuto) {
        if (++gSdCnt >= gSdEveryS) { gSdCnt = 0; gSdSide ^= 1; }
    } else {
        gSdSide = 0;
    }
    target = gSdSide ? 1.0f : 0.0f;
    if (gSdMix < target) { gSdMix += 1.0f / (0.05f * ENG_RATE); if (gSdMix > target) gSdMix = target; }
    else if (gSdMix > target) { gSdMix -= 1.0f / (0.05f * ENG_RATE); if (gSdMix < target) gSdMix = target; }
    aL = inL; aR = dR;                           /* left first, right later */
    bL = dL;  bR = inR;                          /* right first, left later */
    *l = aL * (1.0f - gSdMix) + bL * gSdMix;
    *r = aR * (1.0f - gSdMix) + bR * gSdMix;
}

/* ---- shelving filter (RBJ): high = 0 low shelf, 1 high shelf; written to both channels (caller holds gCs) */
static void MxShelfSet(MxBq *f2, int high, double fc, double db)
{
    double A = pow(10.0, db / 40.0), w0 = 2.0 * BK_PI * fc / ENG_RATE, cs = cos(w0);
    double al = sin(w0) / (2.0 * 0.70710678), sq = 2.0 * sqrt(A) * al;
    double b0, b1, b2, a0, a1, a2;
    int c;
    if (!high) {
        b0 = A * ((A + 1.0) - (A - 1.0) * cs + sq);
        b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cs);
        b2 = A * ((A + 1.0) - (A - 1.0) * cs - sq);
        a0 = (A + 1.0) + (A - 1.0) * cs + sq;
        a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cs);
        a2 = (A + 1.0) + (A - 1.0) * cs - sq;
    } else {
        b0 = A * ((A + 1.0) + (A - 1.0) * cs + sq);
        b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cs);
        b2 = A * ((A + 1.0) + (A - 1.0) * cs - sq);
        a0 = (A + 1.0) - (A - 1.0) * cs + sq;
        a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cs);
        a2 = (A + 1.0) - (A - 1.0) * cs - sq;
    }
    for (c = 0; c < 2; c++) {
        f2[c].b0 = (float)(b0 / a0); f2[c].b1 = (float)(b1 / a0); f2[c].b2 = (float)(b2 / a0);
        f2[c].a1 = (float)(a1 / a0); f2[c].a2 = (float)(a2 / a0);
    }
}

/* ---- Surround 5.1 / 7.1 / 9.1 (atmosphere): the stereo sound is spread over virtual speakers around you and
 * mixed down for two ears (small time and tone differences for each direction), so it works on headphones and
 * on normal speakers.  5.1 = front left/right, centre, two surrounds, bass.  7.1 adds two rear speakers.
 * 9.1 adds two front wide and two height speakers.  Atmosphere adds a room feel from delayed copies. */
#define SR_MAXSPK 11
#define SR_DLY    2048                            /* power of two, more than 40 ms */
static int   gSrOn = 0, gSrMode = 0, gSrAmount = 60, gSrAtmos = 50, gSrCentre = 70, gSrBass = 50;
static float gSrDly[2][SR_DLY];
static float gSrHist[SR_MAXSPK][64];
static float gSrLp[SR_MAXSPK][2];
static float gSrG[SR_MAXSPK][2], gSrAlN[SR_MAXSPK], gSrAlF[SR_MAXSPK];
static int   gSrFar[SR_MAXSPK], gSrD[SR_MAXSPK];
static int   gSrPos, gSrHp, gSrN = 5, gSrAct;
static float gSrA = 0.9f, gSrAmb = 0.5f, gSrC = 0.7f, gSrB = 0.75f, gSrNorm = 0.8f;
static float gSrLfe, gSrHpL, gSrHpR;
/* azimuth in degrees (0 front, + right) of: L, R, C, SL, SR, BL, BR, WL, WR, HL, HR */
static const float kSrAz[3][SR_MAXSPK] = {
    { -30, 30, 0, -110, 110,    0,   0,    0,  0,   0,  0 },
    { -30, 30, 0,  -90,  90, -150, 150,    0,  0,   0,  0 },
    { -30, 30, 0,  -90,  90, -150, 150,  -60, 60, -30, 30 }
};
static const int kSrCount[3] = { 5, 7, 11 };
static const float kSrNormTab[3] = { 0.74f, 0.66f, 0.58f };

static void SrDefaults(void) { gSrMode = 0; gSrAmount = 60; gSrAtmos = 50; gSrCentre = 70; gSrBass = 50; }

static void SrClear(void)
{
    memset(gSrDly, 0, sizeof(gSrDly));
    memset(gSrHist, 0, sizeof(gSrHist));
    memset(gSrLp, 0, sizeof(gSrLp));
    gSrPos = gSrHp = 0;
    gSrLfe = gSrHpL = gSrHpR = 0.0f;
}

static void SrRebuild(void)
{
    int k, n;
    gSrMode   = RvClamp(gSrMode, 0, 2);
    gSrAmount = RvClamp(gSrAmount, 0, 100);
    gSrAtmos  = RvClamp(gSrAtmos, 0, 100);
    gSrCentre = RvClamp(gSrCentre, 0, 100);
    gSrBass   = RvClamp(gSrBass, 0, 100);
    n = kSrCount[gSrMode];
    EnterCriticalSection(&gCs);
    for (k = 0; k < n; k++) {
        double th = kSrAz[gSrMode][k] * BK_PI / 180.0, sn = sin(th), cs = cos(th);
        double an = cs < 0.0 ? 1.0 - 0.4 * (-cs) : 1.0;          /* sounds from behind are a little darker */
        gSrG[k][0] = (float)sqrt(0.5 * (1.0 - sn));
        gSrG[k][1] = (float)sqrt(0.5 * (1.0 + sn));
        gSrFar[k] = sn > 0.01 ? 0 : (sn < -0.01 ? 1 : -1);        /* which ear is on the far side */
        gSrD[k] = (int)(33.0 * fabs(sn) + 0.5);                   /* about 0.7 ms at the side */
        gSrAlN[k] = (float)an;
        gSrAlF[k] = (float)(an * (1.0 - 0.7 * fabs(sn)));        /* head shadow */
    }
    gSrN = n;
    gSrA = gSrAmount / 100.0f * 1.5f;
    gSrAmb = gSrAtmos / 100.0f;
    gSrC = gSrCentre / 100.0f;
    gSrB = gSrBass / 100.0f * 1.5f;
    gSrNorm = kSrNormTab[gSrMode];
    gSrAct = gSrOn;
    LeaveCriticalSection(&gCs);
}

static float SrTap(int ch, int n)
{
    return gSrDly[ch][(gSrPos - n) & (SR_DLY - 1)];
}

static void SrProcess(double *l, double *r)
{
    float inL = (float)*l, inR = (float)*r, m, s, c, a = gSrA, amb = gSrAmb;
    float sp[SR_MAXSPK], ear[2], hl, hr, lf;
    int k, e, n = gSrN;
    if (!gSrAct) return;
    gSrDly[0][gSrPos] = inL;
    gSrDly[1][gSrPos] = inR;
    m = (inL + inR) * 0.5f;
    s = (inL - inR) * 0.5f;
    c = m * gSrC;
    sp[0] = inL - 0.35f * c;
    sp[1] = inR - 0.35f * c;
    sp[2] = c;
    sp[3] = a * (s + amb * 0.5f * SrTap(0, 864));                 /* surrounds: side signal + room, 18 ms */
    sp[4] = a * (-s + amb * 0.5f * SrTap(1, 864));
    if (n >= 7) {
        sp[5] = a * 0.7f * (0.5f * s + amb * SrTap(0, 1440));     /* rear: 30 ms */
        sp[6] = a * 0.7f * (-0.5f * s + amb * SrTap(1, 1440));
    }
    if (n >= 11) {
        sp[7] = a * 0.5f * (s + amb * SrTap(0, 480));             /* front wide: 10 ms */
        sp[8] = a * 0.5f * (-s + amb * SrTap(1, 480));
        hl = 0.3f * s + amb * SrTap(0, 1680);                     /* height: bright, 35 ms */
        hr = -0.3f * s + amb * SrTap(1, 1680);
        gSrHpL += 0.23f * (hl - gSrHpL);
        gSrHpR += 0.23f * (hr - gSrHpR);
        sp[9]  = a * 0.6f * (hl - gSrHpL);
        sp[10] = a * 0.6f * (hr - gSrHpR);
    }
    ear[0] = ear[1] = 0.0f;
    for (k = 0; k < n; k++) {
        gSrHist[k][gSrHp & 63] = sp[k];
        for (e = 0; e < 2; e++) {
            float v = (gSrFar[k] == e) ? gSrHist[k][(gSrHp - gSrD[k]) & 63] : sp[k];
            float al = (gSrFar[k] == e) ? gSrAlF[k] : gSrAlN[k];
            if (al < 0.999f) { gSrLp[k][e] += al * (v - gSrLp[k][e]); v = gSrLp[k][e]; }
            ear[e] += v * gSrG[k][e];
        }
    }
    gSrHp++;
    gSrLfe += 0.0155f * (m - gSrLfe);                             /* bass channel, below ~120 Hz */
    lf = gSrLfe * gSrB * 0.7f;
    gSrPos = (gSrPos + 1) & (SR_DLY - 1);
    *l = (ear[0] + lf) * gSrNorm;
    *r = (ear[1] + lf) * gSrNorm;
}

/* ---- Sound mastering: warmth (bass), clarity (treble), compression and loudness with a safe limiter */
static int   gMsOn = 0, gMsStyle = 1, gMsComp = 40, gMsWarm = 25, gMsClar = 25, gMsLoud = 20;
static MxBq  gMsLo[2], gMsHi[2];
static float gMsEnv, gMsRatio = 1.0f, gMsMk = 1.0f, gMsOut = 1.0f;
static int   gMsAct;
static const int kMsPre[5][4] = { {0,0,0,0}, {40,25,25,20}, {35,70,10,20}, {35,10,70,20}, {70,40,40,60} };

static void MsDefaults(void)
{
    gMsStyle = 1;
    gMsComp = kMsPre[1][0]; gMsWarm = kMsPre[1][1]; gMsClar = kMsPre[1][2]; gMsLoud = kMsPre[1][3];
}

static void MsClear(void)
{
    int c;
    for (c = 0; c < 2; c++) gMsLo[c].z1 = gMsLo[c].z2 = gMsHi[c].z1 = gMsHi[c].z2 = 0.0f;
    gMsEnv = 0.0f;
}

static void MsRebuild(void)
{
    gMsComp = RvClamp(gMsComp, 0, 100);
    gMsWarm = RvClamp(gMsWarm, 0, 100);
    gMsClar = RvClamp(gMsClar, 0, 100);
    gMsLoud = RvClamp(gMsLoud, 0, 100);
    EnterCriticalSection(&gCs);
    MxShelfSet(gMsLo, 0, 120.0, gMsWarm * 0.06);              /* up to +6 dB */
    MxShelfSet(gMsHi, 1, 6000.0, gMsClar * 0.06);
    gMsRatio = 1.0f + gMsComp * 0.06f;                          /* 1:1 to 7:1 */
    gMsMk = (float)pow(0.2 / 0.12, 1.0 - 1.0 / gMsRatio);      /* make-up: evens out the volume, quiet parts come up a little */
    gMsOut = (float)pow(10.0, gMsLoud * 0.06 / 20.0);           /* up to +6 dB */
    gMsAct = gMsOn;
    LeaveCriticalSection(&gCs);
}

static void MsProcess(double *l, double *r)
{
    float a, b, lvl, g = 1.0f;
    if (!gMsAct) return;
    a = MxRun(&gMsHi[0], MxRun(&gMsLo[0], (float)*l));
    b = MxRun(&gMsHi[1], MxRun(&gMsLo[1], (float)*r));
    if (gMsRatio > 1.001f) {
        lvl = fabsf(a) > fabsf(b) ? fabsf(a) : fabsf(b);
        gMsEnv += (lvl > gMsEnv ? 0.002f : 0.00015f) * (lvl - gMsEnv);   /* about 10 ms attack, 140 ms release */
        if (gMsEnv > 0.12f) g = powf(gMsEnv / 0.12f, 1.0f / gMsRatio - 1.0f);
        g *= gMsMk;
    }
    g *= gMsOut;
    *l = AmSoft(a * g);
    *r = AmSoft(b * g);
}

static void GpClearAll(void)
{
    VtClear();
    BbClear();
    SdClear();
    SrClear();
    MsClear();
}

static void GpRebuildAll(void)
{
    VtRebuild();
    BbRebuild();
    AmRebuild();
    SdRebuild();
    SrRebuild();
    MsRebuild();
}

/* ====================================== AUDIO ENGINE (Source Reader + waveOut) */
#define NBUF       5
#define BUF_FRAMES 2400                       /* 50 ms per buffer */

static IMFSourceReader *gRd;
static HWAVEOUT gWo;
static WAVEHDR gHdr[NBUF];
static short *gPcm[NBUF];
static int gQueued[NBUF];
static HANDLE gEvt, gThread;
static volatile LONG gQuit, gEOS, gEndPosted, gEnginePaused;
static volatile LONGLONG gBase;               /* media time (ms) at the last seek */
static DWORD gEngLen;                         /* ms */
static float *gFifo;
static size_t gFifoCap, gFifoLen, gFifoPos;   /* in floats */
static volatile float gEngGain = 0.64f;
static LONG gGen;
static int gEng;                              /* 1 = our audio engine is playing */
static int gWaitVideo;                        /* audio waits for the picture to be ready */
static DWORD gWaitStart;

static void FifoAppend(const float *d, size_t n)
{
    if (gFifoPos && gFifoPos == gFifoLen) gFifoPos = gFifoLen = 0;
    if (gFifoLen + n > gFifoCap) {
        if (gFifoPos) {
            memmove(gFifo, gFifo + gFifoPos, (gFifoLen - gFifoPos) * sizeof(float));
            gFifoLen -= gFifoPos;
            gFifoPos = 0;
        }
        if (gFifoLen + n > gFifoCap) {
            size_t nc = (gFifoLen + n) * 2;
            float *np = (float *)realloc(gFifo, nc * sizeof(float));
            if (!np) return;
            gFifo = np;
            gFifoCap = nc;
        }
    }
    memcpy(gFifo + gFifoLen, d, n * sizeof(float));
    gFifoLen += n;
}

/* decode one chunk into the FIFO (caller holds gCs) */
static void ReadMore(void)
{
    IMFSample *s = NULL;
    DWORD fl = 0;
    LONGLONG ts = 0;
    HRESULT hr = gRd->lpVtbl->ReadSample(gRd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &fl, &ts, &s);
    if (FAILED(hr)) { gEOS = 1; return; }
    if (fl & MF_SOURCE_READERF_ENDOFSTREAM) gEOS = 1;
    if (s) {
        IMFMediaBuffer *b = NULL;
        if (SUCCEEDED(s->lpVtbl->ConvertToContiguousBuffer(s, &b)) && b) {
            BYTE *d = NULL;
            DWORD len = 0;
            if (SUCCEEDED(b->lpVtbl->Lock(b, &d, NULL, &len)) && d) {
                FifoAppend((const float *)d, (size_t)(len / sizeof(float)) & ~(size_t)1);
                b->lpVtbl->Unlock(b);
            }
            b->lpVtbl->Release(b);
        }
        s->lpVtbl->Release(s);
    }
}

/* fill and queue one buffer (caller holds gCs); 0 = nothing to play */
static int FillOne(int i)
{
    const size_t need = (size_t)BUF_FRAMES * 2;
    size_t avail, take, k;
    float *src;
    short *dst = gPcm[i];
    int guard = 0;

    while (gFifoLen - gFifoPos < need && !gEOS && guard++ < 400) ReadMore();
    avail = gFifoLen - gFifoPos;
    take = avail < need ? avail : need;
    take &= ~(size_t)1;
    if (!take) return 0;
    src = gFifo + gFifoPos;
    for (k = 0; k < take; k += 2) {
        double l = src[k], r = src[k + 1];
        EqProcess(&l, &r);
        FxProcess(&l, &r);
        EcProcess(&l, &r);
        RvProcess(&l, &r);
        SwProcess(&l, &r);
        BbProcess(&l, &r);
        VtProcess(&l, &r);
        SdProcess(&l, &r);
        SrProcess(&l, &r);
        SxProcess(&l, &r);
        MsProcess(&l, &r);
        AmProcess(&l, &r);
        dst[k]     = EqToPcm(EqSoft(l) * gEngGain);
        dst[k + 1] = EqToPcm(EqSoft(r) * gEngGain);
    }
    gFifoPos += take;

    memset(&gHdr[i], 0, sizeof(WAVEHDR));
    gHdr[i].lpData = (LPSTR)dst;
    gHdr[i].dwBufferLength = (DWORD)(take * sizeof(short));
    if (waveOutPrepareHeader(gWo, &gHdr[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) return 0;
    if (waveOutWrite(gWo, &gHdr[i], sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
        waveOutUnprepareHeader(gWo, &gHdr[i], sizeof(WAVEHDR));
        return 0;
    }
    gQueued[i] = 1;
    return 1;
}

static DWORD WINAPI AudioThread(LPVOID p)
{
    (void)p;
    for (;;) {
        int i, anyQueued = 0;
        WaitForSingleObject(gEvt, 20);
        if (gQuit) break;
        EnterCriticalSection(&gCs);
        for (i = 0; i < NBUF; i++)
            if (gQueued[i] && (gHdr[i].dwFlags & WHDR_DONE)) {
                waveOutUnprepareHeader(gWo, &gHdr[i], sizeof(WAVEHDR));
                gQueued[i] = 0;
            }
        for (i = 0; i < NBUF; i++)
            if (!gQueued[i]) {
                if (!FillOne(i)) break;
            }
        for (i = 0; i < NBUF; i++) if (gQueued[i]) anyQueued = 1;
        if (gEOS && !anyQueued && gFifoPos >= gFifoLen && !gEndPosted) {
            gEndPosted = 1;
            PostMessageW(hMain, WM_ENGINE_END, (WPARAM)gGen, 0);
        }
        LeaveCriticalSection(&gCs);
    }
    return 0;
}

static void EngineClose(void)
{
    int i;
    if (gThread) {
        gQuit = 1;
        SetEvent(gEvt);
        WaitForSingleObject(gThread, 3000);
        CloseHandle(gThread);
        gThread = NULL;
    }
    if (gWo) {
        waveOutReset(gWo);
        for (i = 0; i < NBUF; i++)
            if (gQueued[i]) { waveOutUnprepareHeader(gWo, &gHdr[i], sizeof(WAVEHDR)); gQueued[i] = 0; }
        waveOutClose(gWo);
        gWo = NULL;
    }
    for (i = 0; i < NBUF; i++) { free(gPcm[i]); gPcm[i] = NULL; gQueued[i] = 0; }
    if (gRd) { gRd->lpVtbl->Release(gRd); gRd = NULL; }
    if (gEvt) { CloseHandle(gEvt); gEvt = NULL; }
    gFifoPos = gFifoLen = 0;
    gEng = 0;
    gWaitVideo = 0;
    gEngLen = 0;
}

/* returns 1 when the file's sound is now handled by the engine (paused, ready) */
static int EngineOpen(const wchar_t *path, int *hasVideo)
{
    IMFMediaType *mt = NULL, *vt = NULL;
    PROPVARIANT pv;
    WAVEFORMATEX wf;
    HRESULT hr;
    int i;

    *hasVideo = 0;
    gRd = NULL;
    hr = MFCreateSourceReaderFromURL(path, NULL, &gRd);
    if (FAILED(hr) || !gRd) { gRd = NULL; return 0; }

    if (SUCCEEDED(gRd->lpVtbl->GetNativeMediaType(gRd, MF_SOURCE_READER_FIRST_VIDEO_STREAM, 0, &vt)) && vt) {
        *hasVideo = 1;
        vt->lpVtbl->Release(vt);
    }
    gRd->lpVtbl->SetStreamSelection(gRd, MF_SOURCE_READER_ALL_STREAMS, FALSE);
    if (FAILED(gRd->lpVtbl->SetStreamSelection(gRd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE))) goto fail;

    if (FAILED(MFCreateMediaType(&mt)) || !mt) goto fail;
    mt->lpVtbl->SetGUID(mt, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
    mt->lpVtbl->SetGUID(mt, &MF_MT_SUBTYPE, &MFAudioFormat_Float);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_NUM_CHANNELS, 2);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_SAMPLES_PER_SECOND, ENG_RATE);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_BITS_PER_SAMPLE, 32);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_BLOCK_ALIGNMENT, 8);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_AVG_BYTES_PER_SECOND, ENG_RATE * 8);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    hr = gRd->lpVtbl->SetCurrentMediaType(gRd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, mt);
    mt->lpVtbl->Release(mt);
    mt = NULL;
    if (FAILED(hr)) goto fail;

    gEngLen = 0;
    PropVariantInit(&pv);
    if (SUCCEEDED(gRd->lpVtbl->GetPresentationAttribute(gRd, MF_SOURCE_READER_MEDIASOURCE, &MF_PD_DURATION, &pv)))
        gEngLen = (DWORD)((ULONGLONG)pv.hVal.QuadPart / 10000);
    PropVariantClear(&pv);

    gEvt = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!gEvt) goto fail;
    memset(&wf, 0, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = ENG_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = ENG_RATE * 4;
    if (waveOutOpen(&gWo, WAVE_MAPPER, &wf, (DWORD_PTR)gEvt, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        gWo = NULL;
        goto fail;
    }
    waveOutPause(gWo);
    gEnginePaused = 1;
    for (i = 0; i < NBUF; i++) {
        gPcm[i] = (short *)malloc((size_t)BUF_FRAMES * 2 * sizeof(short));
        gQueued[i] = 0;
        if (!gPcm[i]) goto fail;
    }
    gFifoPos = gFifoLen = 0;
    gEOS = 0; gEndPosted = 0; gQuit = 0; gBase = 0;
    memset(gBqSt, 0, sizeof(gBqSt));
    RvClear();
    EcClear();
    SwClear();
    FxClear();
    SxClear();
    GpClearAll();
    gGen++;
    EqRebuild();
    RvRebuild();
    EcRebuild();
    SwRebuild();
    FxRebuild();
    SxRebuild();
    GpRebuildAll();
    gThread = CreateThread(NULL, 0, AudioThread, NULL, 0, NULL);
    if (!gThread) goto fail;
    return 1;

fail:
    if (mt) mt->lpVtbl->Release(mt);
    EngineClose();
    return 0;
}

static void EnginePause(void)
{
    if (!gWo) return;
    waveOutPause(gWo);
    gEnginePaused = 1;
}

static void EngineResume(void)
{
    if (!gWo) return;
    waveOutRestart(gWo);
    gEnginePaused = 0;
}

static void EngineSeek(DWORD ms)
{
    int i;
    PROPVARIANT pv;
    if (!gRd || !gWo) return;
    EnterCriticalSection(&gCs);
    waveOutReset(gWo);
    for (i = 0; i < NBUF; i++)
        if (gQueued[i]) { waveOutUnprepareHeader(gWo, &gHdr[i], sizeof(WAVEHDR)); gQueued[i] = 0; }
    PropVariantInit(&pv);
    pv.vt = VT_I8;
    pv.hVal.QuadPart = (LONGLONG)ms * 10000;
    gRd->lpVtbl->SetCurrentPosition(gRd, &kPos100ns, &pv);
    gFifoPos = gFifoLen = 0;
    RvClear();
    EcClear();
    SwClear();
    FxClear();
    SxClear();
    GpClearAll();
    gEOS = 0;
    gEndPosted = 0;
    gBase = ms;
    if (gEnginePaused) waveOutPause(gWo);
    LeaveCriticalSection(&gCs);
    SetEvent(gEvt);
}

static DWORD EnginePos(void)
{
    MMTIME t;
    LONGLONG ms;
    if (!gWo) return 0;
    memset(&t, 0, sizeof(t));
    t.wType = TIME_SAMPLES;
    ms = gBase;
    if (waveOutGetPosition(gWo, &t, sizeof(t)) == MMSYSERR_NOERROR && t.wType == TIME_SAMPLES)
        ms += (LONGLONG)t.u.sample * 1000 / ENG_RATE;
    if (gEngLen && ms > (LONGLONG)gEngLen) ms = gEngLen;
    return (DWORD)ms;
}

/* ------------------------------------------------------- UI refreshing */
static void UpdateUi(void)
{
    wchar_t s[700], t[800];
    if (gCur < 0 || gCur >= gN) {
        SetStatus(L"No file loaded. Use Open files, Add folder, or drop files here.");
        SetWindowTextW(hMain, APP_NAME);
        SetWindowTextW(hPlay, L"&Play");
        return;
    }
    {
        const wchar_t *what = gState == ST_PLAY ? L"Playing" :
                              gState == ST_PAUSE ? L"Paused" : L"Stopped";
        Fmt(s, 700, L"%ls %d of %d: %ls%ls", what, gCur + 1, gN, FileName(gPl[gCur]),
            gVlc ? L" (VLC engine)" : (gPlayer && !gEng) ? L" (equaliser not available for this file)" : L"");
        SetStatus(s);
        Fmt(t, 800, L"%ls - %ls", FileName(gPl[gCur]), APP_NAME);
        SetWindowTextW(hMain, t);
        SetWindowTextW(hPlay, gState == ST_PLAY ? L"&Pause" : L"&Play");
    }
}

static void ApplyVolume(void)
{
    wchar_t t[16];
    gEngGain = (float)((gVol / 100.0) * (gVol / 100.0));
    if (gPlayer && !gEng) gPlayer->lpVtbl->SetVolume(gPlayer, gVol / 100.0);
    if (gVlc) VlcApplyVolume();
    Fmt(t, 16, L"%d%%", gVol);
    SetWindowTextW(hVolTxt, t);
    SendMessageW(hVol, TBM_SETPOS, TRUE, gVol);
}

static void ChangeVol(int d)
{
    gVol += d;
    if (gVol < 0) gVol = 0;
    if (gVol > 100) gVol = 100;
    ApplyVolume();
}

static void ApplyVideo(void)
{
    if (gPlayer && gHasVideo) gPlayer->lpVtbl->UpdateVideo(gPlayer);
}

/* ====================================================================== VLC ENGINE (libVLC)
 * The real VLC playback engine (the same one VLC media player uses: FFmpeg codecs, 400+ plugins) is loaded at run time from
 * the "vlc" folder next to BKPlayer.exe (MAKE_APP.bat / get_vlc.ps1 downloads it while the player is built).  If it is not
 * there, the player works as before with the Windows engine.  Everything below only runs while a video plays with VLC. */
enum { IDM_SPEED = 900, IDM_ASPECT = 910, IDM_CROP = 920, IDM_ZOOM = 930, IDM_DEINT = 940, IDM_ROT = 950, IDM_SPU = 960, IDM_ATRK = 1000,
       IDM_ADJ = 1030, IDM_SNAP, IDM_FRAME, IDM_ABLOOP, IDM_CHNEXT, IDM_CHPREV, IDM_AUDEARLY, IDM_AUDLATE, IDM_SUBEARLY, IDM_SUBLATE,
       IDM_ENG0, IDM_ENG1, IDM_HWDEC, IDM_RESUME, IDM_ONTOP, IDM_NETCLIP, IDM_ASPNEXT, IDM_VFX, IDM_ANEXT, IDM_APREV, IDM_LAST = 1100 };

typedef struct VTrack { int id; char *name; struct VTrack *next; } VTrack;

static struct {
    HMODULE dll;
    void *(*inst_new)(int, const char *const *);
    void  (*inst_release)(void *);
    void *(*media_new_path)(void *, const char *);
    void *(*media_new_loc)(void *, const char *);
    void  (*media_add_option)(void *, const char *);
    void  (*media_release)(void *);
    void *(*mp_new)(void *);
    void  (*mp_release)(void *);
    void  (*mp_set_hwnd)(void *, void *);
    int   (*mp_play)(void *);
    void  (*mp_set_pause)(void *, int);
    void  (*mp_stop)(void *);
    long long (*mp_get_time)(void *);
    void  (*mp_set_time)(void *, long long);
    long long (*mp_get_length)(void *);
    int   (*mp_get_state)(void *);
    unsigned (*mp_has_vout)(void *);
    int   (*mp_set_rate)(void *, float);
    void  (*mp_next_frame)(void *);
    void  (*mp_next_chapter)(void *);
    void  (*mp_prev_chapter)(void *);
    int   (*mp_set_eq)(void *, void *);
    void *(*eq_new)(void);
    void  (*eq_release)(void *);
    int   (*eq_preamp)(void *, float);
    int   (*eq_amp)(void *, float, unsigned);
    int   (*a_volume)(void *, int);
    int   (*a_delay)(void *, long long);
    void  (*v_aspect)(void *, const char *);
    void  (*v_scale)(void *, float);
    void  (*v_crop)(void *, const char *);
    void  (*v_deint)(void *, const char *);
    int   (*v_adj_int)(void *, unsigned, int);
    int   (*v_adj_float)(void *, unsigned, float);
    int   (*v_snapshot)(void *, unsigned, const char *, unsigned, unsigned);
    int   (*v_spu_delay)(void *, long long);
    int   (*v_get_spu)(void *);
    int   (*v_set_spu)(void *, int);
    VTrack *(*v_spu_desc)(void *);
    void  (*track_release)(VTrack *);
    void  (*v_mouse)(void *, unsigned);
    void  (*v_key)(void *, unsigned);
    VTrack *(*a_desc)(void *);                                               /* libvlc_audio_get_track_description */
    int   (*a_get_track)(void *);                                            /* libvlc_audio_get_track */
    int   (*a_set_track)(void *, int);                                       /* libvlc_audio_set_track */
    void  (*a_cb)(void *, void *, void *, void *, void *, void *, void *);   /* libvlc_audio_set_callbacks */
    void  (*a_fmt)(void *, const char *, unsigned, unsigned);                /* libvlc_audio_set_format */
    long long (*clk_delay)(long long);                                       /* libvlc_delay (optional) */
} V;

#define VL(f, n) (*(FARPROC *)&V.f = GetProcAddress(V.dll, n))

static void *gVlcInst, *gVlcMp;
static int gVideoEngine;             /* 0 = VLC engine for video, 1 = Windows engine */
static int gHwdec = 1, gResume = 1, gOnTop;
static int gVlcEnd, gVlcSeen, gNoVlc;
static DWORD gVlcT0;
static int gAspIdx, gCropIdx, gZoomIdx, gDeintIdx, gRotIdx;
static int gVAdjOn, gVBri = 100, gVCon = 100, gVSat = 100, gVHue = 0, gVGam = 100;   /* percent, hue in degrees */
static int gVRate = 100;             /* playback speed in percent */
static int gAudDelay;                /* ms; gSubDelay (ms) is declared at the top */
static long gAbA = -1, gAbB = -1;    /* A-B loop, ms */
static wchar_t gVlcDir[MAX_PATH];

/* ---- video sound through the BK sound effects.
 * libVLC decodes the sound and hands it to us (memory audio output); it goes through the same effects as music
 * (equaliser, reverb, echo, surround, bass boost ...) and is played with waveOut, timed by libVLC's own clock. */
static int gVAudio = 1;                  /* 1 = video sound of the VLC engine uses the Audio menu effects */
static int gVfx;                         /* 1 = the video that is open right now is routed through the effects */
static int gVfxOff;                      /* 1 = the effects path failed for this video: VLC plays its own sound */
static volatile LONG gVCalls;            /* sound blocks received from VLC (0 for a few seconds = it does not work) */
static HWAVEOUT gVWo;
static WAVEHDR gVHdr[NBUF];
static short gVPcm[NBUF][BUF_FRAMES * 2];
static int gVQ[NBUF];
static HANDLE gVEvt;
static volatile LONG gVStop, gVPaused;
static LONGLONG gVWritten;               /* frames given to waveOut since the last flush */

static void VfxReap(void)                /* caller holds gCs */
{
    int i;
    for (i = 0; i < NBUF; i++)
        if (gVQ[i] && (gVHdr[i].dwFlags & WHDR_DONE)) {
            waveOutUnprepareHeader(gVWo, &gVHdr[i], sizeof(WAVEHDR));
            gVQ[i] = 0;
        }
}

static void VfxPlay(void *d, const void *samples, unsigned count, long long pts)
{
    const short *src = (const short *)samples;
    DWORD t0 = GetTickCount();
    (void)d;
    InterlockedIncrement(&gVCalls);
    while (count && gVWo && !gVStop) {
        int i, slot = -1;
        unsigned n, k;
        short *dst;

        EnterCriticalSection(&gCs);
        if (!gVWo) { LeaveCriticalSection(&gCs); return; }
        VfxReap();
        for (i = 0; i < NBUF; i++) if (!gVQ[i]) { slot = i; break; }
        if (slot < 0) {
            LeaveCriticalSection(&gCs);
            if (GetTickCount() - t0 > 3000) return;
            WaitForSingleObject(gVEvt, 20);
            continue;
        }
        n = count > BUF_FRAMES ? BUF_FRAMES : count;
        dst = gVPcm[slot];
        for (k = 0; k < n; k++) {
            double l = src[2 * k] / 32768.0, r = src[2 * k + 1] / 32768.0;
            EqProcess(&l, &r);
            FxProcess(&l, &r);
            EcProcess(&l, &r);
            RvProcess(&l, &r);
            SwProcess(&l, &r);
            BbProcess(&l, &r);
            VtProcess(&l, &r);
            SdProcess(&l, &r);
            SrProcess(&l, &r);
            SxProcess(&l, &r);
            MsProcess(&l, &r);
            AmProcess(&l, &r);
            dst[2 * k]     = EqToPcm(EqSoft(l) * gEngGain);
            dst[2 * k + 1] = EqToPcm(EqSoft(r) * gEngGain);
        }
        memset(&gVHdr[slot], 0, sizeof(WAVEHDR));
        gVHdr[slot].lpData = (LPSTR)dst;
        gVHdr[slot].dwBufferLength = (DWORD)(n * 2 * sizeof(short));
        if (waveOutPrepareHeader(gVWo, &gVHdr[slot], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
            if (waveOutWrite(gVWo, &gVHdr[slot], sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                gVQ[slot] = 1;
                gVWritten += n;
            } else waveOutUnprepareHeader(gVWo, &gVHdr[slot], sizeof(WAVEHDR));
        }
        LeaveCriticalSection(&gCs);
        src += 2 * n;
        count -= n;
        pts += (long long)n * 1000000LL / ENG_RATE;
    }
}

static void VfxPause(void *d, long long pts)
{
    (void)d; (void)pts;
    gVPaused = 1;
    if (gVWo) waveOutPause(gVWo);
}

static void VfxResume(void *d, long long pts)
{
    (void)d; (void)pts;
    gVPaused = 0;
    if (gVWo) waveOutRestart(gVWo);
}

static void VfxFlush(void *d, long long pts)
{
    int i;
    (void)d; (void)pts;
    if (!gVWo) return;
    EnterCriticalSection(&gCs);
    waveOutReset(gVWo);
    for (i = 0; i < NBUF; i++)
        if (gVQ[i]) { waveOutUnprepareHeader(gVWo, &gVHdr[i], sizeof(WAVEHDR)); gVQ[i] = 0; }
    gVWritten = 0;
    RvClear(); EcClear(); SwClear(); FxClear(); SxClear(); GpClearAll();
    if (gVPaused) waveOutPause(gVWo);
    LeaveCriticalSection(&gCs);
}

static void VfxDrain(void *d)
{
    int tries;
    (void)d;
    for (tries = 0; tries < 200 && gVWo && !gVStop; tries++) {
        int any = 0, i;
        EnterCriticalSection(&gCs);
        VfxReap();
        for (i = 0; i < NBUF; i++) if (gVQ[i]) any = 1;
        LeaveCriticalSection(&gCs);
        if (!any) break;
        Sleep(10);
    }
}

static void VfxClose(void)
{
    int i;
    if (gVWo) {
        waveOutReset(gVWo);
        for (i = 0; i < NBUF; i++)
            if (gVQ[i]) { waveOutUnprepareHeader(gVWo, &gVHdr[i], sizeof(WAVEHDR)); gVQ[i] = 0; }
        waveOutClose(gVWo);
        gVWo = NULL;
    }
    if (gVEvt) { CloseHandle(gVEvt); gVEvt = NULL; }
    gVfx = 0;
}

/* called before the VLC player starts; 0 = not possible, VLC then plays its own sound */
static int VfxOpen(void *mp)
{
    WAVEFORMATEX wf;
    if (!gVAudio || !V.a_cb || !V.a_fmt) return 0;
    gVEvt = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!gVEvt) return 0;
    memset(&wf, 0, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = ENG_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = ENG_RATE * 4;
    if (waveOutOpen(&gVWo, WAVE_MAPPER, &wf, (DWORD_PTR)gVEvt, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        gVWo = NULL;
        VfxClose();
        return 0;
    }
    memset(gVQ, 0, sizeof(gVQ));
    gVWritten = 0; gVStop = 0; gVPaused = 0; gVCalls = 0;
    memset(gBqSt, 0, sizeof(gBqSt));
    RvClear(); EcClear(); SwClear(); FxClear(); SxClear(); GpClearAll();
    gVfx = 1;                            /* from here VLC's own equaliser and volume stay out of the way */
    EqRebuild(); RvRebuild(); EcRebuild(); SwRebuild(); FxRebuild(); SxRebuild(); GpRebuildAll();
    V.a_cb(mp, (void *)VfxPlay, (void *)VfxPause, (void *)VfxResume, (void *)VfxFlush, (void *)VfxDrain, NULL);
    V.a_fmt(mp, "S16N", ENG_RATE, 2);       /* 16-bit stereo: the format libVLC documents for this */
    return 1;
}

static const wchar_t *kVidExt[] = {
    L".mp4", L".m4v", L".avi", L".wmv", L".mkv", L".mov", L".mpg", L".mpeg", L".3gp", L".webm", L".flv", L".ts",
    L".m2ts", L".mts", L".vob", L".ogv", L".divx", L".asf", L".rm", L".rmvb", L".f4v", L".wtv", L".mxf"
};
static const wchar_t *kVlcAud[] = { L".mka", L".ape", L".wv", L".ac3", L".dts", L".tta", L".amr", L".mpc", L".dsf" };

static int ExtIn(const wchar_t *p, const wchar_t **l, int n)
{
    const wchar_t *d = wcsrchr(p, L'.');
    int i;
    if (!d) return 0;
    for (i = 0; i < n; i++) if (_wcsicmp(d, l[i]) == 0) return 1;
    return 0;
}
#define IS_VID(p) ExtIn((p), kVidExt, (int)(sizeof(kVidExt) / sizeof(kVidExt[0])))
#define IS_VAUD(p) ExtIn((p), kVlcAud, (int)(sizeof(kVlcAud) / sizeof(kVlcAud[0])))

static int VIsUrl(const wchar_t *p)
{
    const wchar_t *c = wcsstr(p, L"://");
    return c && (c - p) < 12;
}

static char *VUtf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s;
    if (n <= 0) return NULL;
    s = (char *)malloc((size_t)n);
    if (!s) return NULL;
    WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

static void VTell(const wchar_t *t)
{
    SetStatus(t);
    SpeakViaReader(t);
}

static int VlcLoad(void)
{
    static int tried;
    wchar_t dirs[4][MAX_PATH], p[MAX_PATH + 40], x[MAX_PATH];
    int i;
    if (V.dll) return 1;
    if (tried) return 0;
    tried = 1;
    memset(dirs, 0, sizeof(dirs));
    if (GetModuleFileNameW(NULL, x, MAX_PATH)) {
        wchar_t *s = wcsrchr(x, L'\\');
        if (s) *s = 0;
        Fmt(dirs[0], MAX_PATH, L"%ls\\vlc", x);
        Fmt(dirs[1], MAX_PATH, L"%ls", x);
    }
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, x))) Fmt(dirs[2], MAX_PATH, L"%ls\\BKPlayer\\vlc", x);
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAM_FILES, NULL, 0, x))) Fmt(dirs[3], MAX_PATH, L"%ls\\VideoLAN\\VLC", x);
    for (i = 0; i < 4; i++) {
        if (!dirs[i][0]) continue;
        Fmt(p, MAX_PATH + 40, L"%ls\\libvlc.dll", dirs[i]);
        if (GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) continue;
        SetDllDirectoryW(dirs[i]);
        V.dll = LoadLibraryExW(p, NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!V.dll) continue;
        VL(inst_new, "libvlc_new");               VL(inst_release, "libvlc_release");
        VL(media_new_path, "libvlc_media_new_path"); VL(media_new_loc, "libvlc_media_new_location");
        VL(media_add_option, "libvlc_media_add_option"); VL(media_release, "libvlc_media_release");
        VL(mp_new, "libvlc_media_player_new_from_media"); VL(mp_release, "libvlc_media_player_release");
        VL(mp_set_hwnd, "libvlc_media_player_set_hwnd"); VL(mp_play, "libvlc_media_player_play");
        VL(mp_set_pause, "libvlc_media_player_set_pause"); VL(mp_stop, "libvlc_media_player_stop");
        VL(mp_get_time, "libvlc_media_player_get_time"); VL(mp_set_time, "libvlc_media_player_set_time");
        VL(mp_get_length, "libvlc_media_player_get_length"); VL(mp_get_state, "libvlc_media_player_get_state");
        VL(mp_has_vout, "libvlc_media_player_has_vout"); VL(mp_set_rate, "libvlc_media_player_set_rate");
        VL(mp_next_frame, "libvlc_media_player_next_frame");
        VL(mp_next_chapter, "libvlc_media_player_next_chapter"); VL(mp_prev_chapter, "libvlc_media_player_previous_chapter");
        VL(mp_set_eq, "libvlc_media_player_set_equalizer"); VL(eq_new, "libvlc_audio_equalizer_new");
        VL(eq_release, "libvlc_audio_equalizer_release"); VL(eq_preamp, "libvlc_audio_equalizer_set_preamp");
        VL(eq_amp, "libvlc_audio_equalizer_set_amp_at_index");
        VL(a_volume, "libvlc_audio_set_volume"); VL(a_delay, "libvlc_audio_set_delay");
        VL(v_aspect, "libvlc_video_set_aspect_ratio"); VL(v_scale, "libvlc_video_set_scale");
        VL(v_crop, "libvlc_video_set_crop_geometry"); VL(v_deint, "libvlc_video_set_deinterlace");
        VL(v_adj_int, "libvlc_video_set_adjust_int"); VL(v_adj_float, "libvlc_video_set_adjust_float");
        VL(v_snapshot, "libvlc_video_take_snapshot"); VL(v_spu_delay, "libvlc_video_set_spu_delay");
        VL(v_get_spu, "libvlc_video_get_spu"); VL(v_set_spu, "libvlc_video_set_spu");
        VL(v_spu_desc, "libvlc_video_get_spu_description"); VL(track_release, "libvlc_track_description_list_release");
        VL(v_mouse, "libvlc_video_set_mouse_input"); VL(v_key, "libvlc_video_set_key_input");
        VL(a_desc, "libvlc_audio_get_track_description"); VL(a_get_track, "libvlc_audio_get_track"); VL(a_set_track, "libvlc_audio_set_track");
        VL(a_cb, "libvlc_audio_set_callbacks"); VL(a_fmt, "libvlc_audio_set_format"); VL(clk_delay, "libvlc_delay");
        if (V.inst_new && V.media_new_path && V.media_new_loc && V.mp_new && V.mp_set_hwnd && V.mp_play &&
            V.mp_get_time && V.mp_set_time && V.mp_get_length && V.mp_get_state && V.a_volume) {
            Fmt(gVlcDir, MAX_PATH, L"%ls", dirs[i]);
            Fmt(x, MAX_PATH, L"%ls\\plugins", dirs[i]);
            SetEnvironmentVariableW(L"VLC_PLUGIN_PATH", x);
            _wputenv(L"VLC_PLUGIN_PATH=");          /* the plugins folder next to libvlccore.dll is found by itself */
            return 1;
        }
        FreeLibrary(V.dll);
        memset(&V, 0, sizeof(V));
    }
    return 0;
}

static int VlcEnsure(void)
{
    const char *a[8];
    int n = 0;
    if (gVlcInst) return 1;
    if (!VlcLoad()) return 0;
    a[n++] = "--no-video-title-show";
    a[n++] = "--no-snapshot-preview";
    a[n++] = "--no-sub-autodetect-file";      /* external .srt files are shown (and read aloud) by BK Player itself */
    a[n++] = "--no-stats";
    a[n++] = "--quiet";
    a[n++] = gHwdec ? "--avcodec-hw=any" : "--avcodec-hw=none";
    gVlcInst = V.inst_new(n, a);
    return gVlcInst != NULL;
}

static int VlcWanted(const wchar_t *path)
{
    if (gVideoEngine != 0 || !VlcLoad()) return 0;
    return VIsUrl(path) || IS_VID(path) || IS_VAUD(path);
}

/* ---- resume where the video was stopped */
static long ResumeGet(const wchar_t *p)
{
    wchar_t ini[MAX_PATH + 40], key[24];
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return 0;
    Fmt(key, 24, L"f%08X", SubHash(p));
    return (long)GetPrivateProfileIntW(L"resume", key, 0, ini);
}

static void ResumeSave(const wchar_t *p, long ms)
{
    wchar_t ini[MAX_PATH + 40], key[24];
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    Fmt(key, 24, L"f%08X", SubHash(p));
    if (ms <= 0) WritePrivateProfileStringW(L"resume", key, NULL, ini);
    else IniInt(L"resume", key, (int)ms, ini);
}

/* ---- settings that are kept between runs */
static void VlcLoadSettings(void)
{
    wchar_t ini[MAX_PATH + 40];
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    gHwdec = (int)GetPrivateProfileIntW(L"video", L"hwdec", 1, ini) ? 1 : 0;
    gResume = (int)GetPrivateProfileIntW(L"video", L"resume", 1, ini) ? 1 : 0;
}

static void VlcSaveSettings(void)
{
    wchar_t ini[MAX_PATH + 40];
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    IniInt(L"video", L"hwdec", gHwdec, ini);
    IniInt(L"video", L"resume", gResume, ini);
}

/* ---- push the settings into the running player */
static void VlcApplyVolume(void) { if (gVlcMp) V.a_volume(gVlcMp, gVfx ? 100 : gVol); }   /* with the effects the volume is applied by our own gain */

static void VlcApplyEq(void)
{
    void *eq;
    int k;
    if (!gVlcMp || !V.eq_new || !V.mp_set_eq) return;
    if (gVfx || !gEqOn) { V.mp_set_eq(gVlcMp, NULL); return; }
    eq = V.eq_new();
    if (!eq) return;
    {
        double pre = gEqPre;
        if (pre < -20) pre = -20;
        if (pre > 20) pre = 20;
        V.eq_preamp(eq, (float)pre);
    }
    for (k = 0; k < EQ_BANDS; k++) {
        double g = gEqGain[k] * EQ_STRENGTH;
        if (g < -20) g = -20;
        if (g > 20) g = 20;
        V.eq_amp(eq, (float)g, (unsigned)k);
    }
    V.mp_set_eq(gVlcMp, eq);
    V.eq_release(eq);
}

static const char *kAspV[9]  = { NULL, "16:9", "4:3", "1:1", "16:10", "221:100", "235:100", "239:100", "5:4" };
static const wchar_t *kAspName[9] = { L"Default", L"16:9", L"4:3", L"1:1 (square)", L"16:10", L"2.21:1", L"2.35:1", L"2.39:1", L"5:4" };
static const wchar_t *kCropName[9] = { L"None", L"16:9", L"4:3", L"1:1 (square)", L"16:10", L"2.21:1", L"2.35:1", L"2.39:1", L"5:4" };
static const float kZoomV[5] = { 0.0f, 0.25f, 0.5f, 1.0f, 2.0f };
static const wchar_t *kZoomName[5] = { L"Fit to window", L"Quarter size (25%)", L"Half size (50%)", L"Original size (100%)", L"Double size (200%)" };
static const char *kDeintV[10] = { NULL, "yadif", "yadif2x", "blend", "bob", "linear", "mean", "discard", "x", "phosphor" };
static const wchar_t *kDeintName[10] = { L"Off", L"Yadif", L"Yadif, double rate", L"Blend", L"Bob", L"Linear", L"Mean", L"Discard", L"X", L"Phosphor" };
static const char *kRotV[8] = { NULL, "90", "180", "270", "hflip", "vflip", "transpose", "antitranspose" };
static const wchar_t *kRotName[8] = { L"None", L"Rotate 90 degrees clockwise", L"Rotate 180 degrees", L"Rotate 270 degrees (90 anticlockwise)",
                                      L"Flip horizontally", L"Flip vertically", L"Transpose", L"Anti-transpose" };
static const float kSpeedV[9] = { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 2.0f, 3.0f, 4.0f };
static const wchar_t *kSpeedName[9] = { L"0.25x", L"0.5x", L"0.75x", L"Normal (1x)", L"1.25x", L"1.5x", L"2x", L"3x", L"4x" };

static void VlcApplyAspect(void) { if (gVlcMp) V.v_aspect(gVlcMp, kAspV[gAspIdx]); }
static void VlcApplyCrop(void)   { if (gVlcMp) V.v_crop(gVlcMp, gCropIdx ? kAspV[gCropIdx] : NULL); }
static void VlcApplyZoom(void)   { if (gVlcMp) V.v_scale(gVlcMp, kZoomV[gZoomIdx]); }
static void VlcApplyDeint(void)  { if (gVlcMp) V.v_deint(gVlcMp, kDeintV[gDeintIdx]); }
static void VlcApplyRate(void)   { if (gVlcMp && V.mp_set_rate) V.mp_set_rate(gVlcMp, gVRate / 100.0f); }

static void VlcApplyAdjust(void)
{
    if (!gVlcMp) return;
    V.v_adj_int(gVlcMp, 0, gVAdjOn ? 1 : 0);          /* 0 = enable the filter */
    if (!gVAdjOn) return;
    V.v_adj_float(gVlcMp, 1, gVCon / 100.0f);         /* 1 contrast, 2 brightness, 3 hue, 4 saturation, 5 gamma */
    V.v_adj_float(gVlcMp, 2, gVBri / 100.0f);
    V.v_adj_int(gVlcMp, 3, gVHue);
    V.v_adj_float(gVlcMp, 4, gVSat / 100.0f);
    V.v_adj_float(gVlcMp, 5, gVGam / 100.0f);
}

static void VlcApplyDelays(void)
{
    if (!gVlcMp) return;
    V.a_delay(gVlcMp, (long long)gAudDelay * 1000);
}

static void VlcApplyVideoBits(void)
{
    VlcApplyAspect(); VlcApplyCrop(); VlcApplyZoom(); VlcApplyDeint(); VlcApplyAdjust();
}

static void VlcApplyAll(void)
{
    if (!gVlcMp) return;
    if (V.v_mouse) V.v_mouse(gVlcMp, 0);
    if (V.v_key) V.v_key(gVlcMp, 0);
    VlcApplyVolume();
    VlcApplyEq();
    VlcApplyVideoBits();
    VlcApplyRate();
    VlcApplyDelays();
}

static DWORD VlcPos(void)
{
    long long t;
    if (!gVlcMp) return 0;
    t = V.mp_get_time(gVlcMp);
    return t < 0 ? 0 : (DWORD)t;
}

static void VlcPause(void)  { if (gVlcMp) V.mp_set_pause(gVlcMp, 1); }

static void VlcResume(void)
{
    if (!gVlcMp) return;
    if (V.mp_get_state(gVlcMp) == 4) V.mp_set_pause(gVlcMp, 0);
    else { gVlcEnd = 0; V.mp_play(gVlcMp); }
}

static void VlcSeek(DWORD ms)
{
    if (!gVlcMp) return;
    gVlcEnd = 0;
    V.mp_set_time(gVlcMp, (long long)ms);
}

static void VlcClose(void)
{
    if (!gVlcMp) return;
    if (gCur >= 0 && gCur < gN && !VIsUrl(gPl[gCur])) {      /* remember where the video was left */
        long pos = (long)VlcPos();
        if (gResume && !gVlcEnd && gLen > 120000 && pos > 15000 && (DWORD)pos + 30000 < gLen) ResumeSave(gPl[gCur], pos);
        else ResumeSave(gPl[gCur], 0);
    }
    if (gVfx) { gVStop = 1; if (gVEvt) SetEvent(gVEvt); }
    V.mp_stop(gVlcMp);
    V.mp_release(gVlcMp);
    gVlcMp = NULL;
    gVlc = 0;
    VfxClose();
}

/* startMs < 0: resume where it was left (if that is switched on) */
static int VlcStart(int i, long startMs)
{
    const wchar_t *path = gPl[i];
    int url = VIsUrl(path), fromResume = 0;
    char *u, opt[96];
    void *m;

    if (!VlcEnsure()) return 0;
    u = VUtf8(path);
    if (!u) return 0;
    m = url ? V.media_new_loc(gVlcInst, u) : V.media_new_path(gVlcInst, u);
    free(u);
    if (!m) return 0;
    V.media_add_option(m, ":no-spu");              /* VLC draws no subtitles: BK Multimedia Player's own subtitles are used */
    if (gRotIdx > 0) {
        V.media_add_option(m, ":video-filter=transform");
        strcpy(opt, ":transform-type=");
        strcat(opt, kRotV[gRotIdx]);
        V.media_add_option(m, opt);
    }
    if (startMs < 0) {
        startMs = (gResume && !url) ? ResumeGet(path) : 0;
        fromResume = startMs > 0;
    }
    if (startMs > 0) {
        sprintf(opt, ":start-time=%.3f", startMs / 1000.0);
        V.media_add_option(m, opt);
    }
    gVlcMp = V.mp_new(m);
    V.media_release(m);
    if (!gVlcMp) return 0;
    V.mp_set_hwnd(gVlcMp, hVideo);
    if (!gVfxOff) VfxOpen(gVlcMp);             /* video sound through the Audio menu effects */
    gVlc = 1;
    gVlcEnd = 0; gVlcSeen = 0;
    gVlcT0 = GetTickCount();
    gHasVideo = (!url && IS_VID(path)) ? 1 : 0;
    gState = ST_PLAY; YtPauseForPlayer();
    gLen = 0;
    VlcApplyAll();
    if (V.mp_play(gVlcMp) != 0) { VlcClose(); gHasVideo = 0; gState = ST_STOP; return 0; }
    SendMessageW(hPos, TBM_SETRANGEMIN, FALSE, 0);
    SendMessageW(hPos, TBM_SETRANGEMAX, TRUE, 0);
    SendMessageW(hPos, TBM_SETPOS, TRUE, 0);
    EnableWindow(hPos, FALSE);                 /* until VLC knows the length */
    gLastShown = 0xFFFFFFFF;
    ShowTime(0);
    ApplyVolume();
    UpdateMode();
    UpdateUi();
    if (fromResume) {
        wchar_t t[120], tm[32];
        FmtTime((DWORD)startMs, tm, 32);
        Fmt(t, 120, L"Continuing from %ls", tm);
        VTell(t);
    }
    return 1;
}

static void VlcReopen(void)         /* restart the playing video at the same place (rotation, hardware decoding) */
{
    long pos;
    int paused = (gState != ST_PLAY);
    if (!gVlc || gCur < 0 || gCur >= gN) return;
    pos = (long)VlcPos();
    VlcClose();
    if (!VlcStart(gCur, pos > 0 ? pos : 0)) return;
    if (paused) { VlcPause(); gState = ST_PAUSE; UpdateUi(); }
}

/* about 4 times a second while VLC plays */
static void VlcTick(void)
{
    int st;
    long long len;
    unsigned vout;
    if (!gVlcMp) return;
    /* VLC's picture window belongs to another thread and can take the keyboard: bring it back so the
       Applications key, F10, Alt and the shortcut keys keep opening the menus while a video plays */
    if (gVideoUi && hMain && GetForegroundWindow() == hMain) {
        HWND f = GetFocus();
        if (!f || f == hVideo || IsChild(hVideo, f)) SetFocus(hMain);
    }
    st = V.mp_get_state(gVlcMp);
    if (gVfx && st == 3 && gState == ST_PLAY && gVCalls == 0 && GetTickCount() - gVlcT0 > 6000) {
        gVfxOff = 1;                       /* no sound came through the effects path: use VLC's own sound */
        VTell(L"The sound effects could not start for this video. Playing it with VLC's own sound.");
        VlcReopen();
        return;
    }
    if (st == 7 && GetTickCount() - gVlcT0 < 15000) {      /* VLC could not play it: try the Windows engine */
        VTell(L"VLC could not play this file. Trying the Windows engine.");
        gNoVlc = 1;
        PlayIndex(gCur);
        return;
    }
    if (!gLen) {
        len = V.mp_get_length(gVlcMp);
        if (len > 0) {
            gLen = (DWORD)len;
            SendMessageW(hPos, TBM_SETRANGEMIN, FALSE, 0);
            SendMessageW(hPos, TBM_SETRANGEMAX, TRUE, (LPARAM)(gLen / 1000));
            EnableWindow(hPos, TRUE);
            gLastShown = 0xFFFFFFFF;
        }
    }
    if (V.mp_has_vout) {
        vout = V.mp_has_vout(gVlcMp);
        if (vout && !gHasVideo) { gHasVideo = 1; UpdateMode(); }
        else if (!vout && gHasVideo && st == 3 && GetTickCount() - gVlcT0 > 4000) { gHasVideo = 0; UpdateMode(); }
        if (vout && !gVlcSeen) { gVlcSeen = 1; VlcApplyVideoBits(); VlcApplyDelays(); }   /* the picture exists now: apply once more */
    }
    if (st == 6 && !gVlcEnd) {
        gVlcEnd = 1;
        OnTrackEnd();
    }
}

/* ---- the video tools */
static int NeedVlc(void)
{
    if (gVlc) return 1;
    VTell(L"This works while a video is playing with the VLC video engine.");
    return 0;
}

static int VlcSpeedIdx(void)
{
    int i, best = 3;
    float d = 1000.0f;
    for (i = 0; i < 9; i++) {
        float x = (float)fabs(kSpeedV[i] * 100.0f - gVRate);
        if (x < d) { d = x; best = i; }
    }
    return best;
}

static void SetRateIdx(int i)
{
    wchar_t t[80];
    if (i < 0) i = 0;
    if (i > 8) i = 8;
    gVRate = (int)(kSpeedV[i] * 100.0f + 0.5f);
    VlcApplyRate();
    Fmt(t, 80, L"Speed %ls%ls", kSpeedName[i], gVlc ? L"" : L". It works with the VLC engine.");
    VTell(t);
}

static void VlcSpeedStep(int dir) { SetRateIdx(VlcSpeedIdx() + dir); }

static void ChangeSubDelay(int d)
{
    wchar_t t[100];
    gSubDelay += d;
    if (gSubDelay < -5000) gSubDelay = -5000;
    if (gSubDelay > 5000) gSubDelay = 5000;
    VlcApplyDelays();
    gCueShown = -1;
    if (gSubDelay == 0) Fmt(t, 100, L"Subtitles in sync");
    else Fmt(t, 100, L"Subtitles %d milliseconds %ls", gSubDelay < 0 ? -gSubDelay : gSubDelay, gSubDelay < 0 ? L"earlier" : L"later");
    VTell(t);
}

static void ChangeAudDelay(int d)
{
    wchar_t t[100];
    gAudDelay += d;
    if (gAudDelay < -5000) gAudDelay = -5000;
    if (gAudDelay > 5000) gAudDelay = 5000;
    VlcApplyDelays();
    if (gAudDelay == 0) Fmt(t, 100, L"Sound in sync");
    else Fmt(t, 100, L"Sound %d milliseconds %ls%ls", gAudDelay < 0 ? -gAudDelay : gAudDelay, gAudDelay < 0 ? L"earlier" : L"later",
             gVlc ? L"" : L". It works with the VLC engine.");
    VTell(t);
}

static void VlcSnapshot(void)
{
    wchar_t dir[MAX_PATH], file[MAX_PATH + 120], nm[200];
    char *u;
    int i;
    if (!NeedVlc() || !gHasVideo || !V.v_snapshot) return;
    if (FAILED(SHGetFolderPathW(NULL, CSIDL_MYPICTURES, NULL, 0, dir))) return;
    wcscat(dir, L"\\BK Multimedia Player");
    CreateDirectoryW(dir, NULL);
    wcscat(dir, L"\\Snapshots");
    CreateDirectoryW(dir, NULL);
    Fmt(nm, 200, L"%ls", (gCur >= 0 && gCur < gN) ? FileName(gPl[gCur]) : L"video");
    for (i = 0; nm[i]; i++) if (wcschr(L"\\/:*?\"<>|", nm[i])) nm[i] = L'_';
    {
        wchar_t *dot = wcsrchr(nm, L'.');
        if (dot) *dot = 0;
    }
    Fmt(file, MAX_PATH + 120, L"%ls\\%ls_%lu.png", dir, nm, (unsigned long)GetTickCount());
    u = VUtf8(file);
    if (!u) return;
    if (V.v_snapshot(gVlcMp, 0, u, 0, 0) == 0) VTell(L"Snapshot saved in Pictures, BK Multimedia Player, Snapshots");
    else VTell(L"The snapshot could not be saved");
    free(u);
}

static int MediaOpen(void);
static DWORD PosMs(void);

static void VlcFrameStep(void)
{
    if (!NeedVlc() || !V.mp_next_frame) return;
    if (gState == ST_PLAY) { VlcPause(); gState = ST_PAUSE; UpdateUi(); }
    V.mp_next_frame(gVlcMp);
}

static void AbLoopStep(void)
{
    wchar_t t[100], tm[32];
    long p;
    if (!MediaOpen()) return;
    p = (long)PosMs();
    FmtTime((DWORD)p, tm, 32);
    if (gAbA < 0) { gAbA = p; Fmt(t, 100, L"Loop start set at %ls. Press U again for the loop end.", tm); }
    else if (gAbB < 0) {
        if (p <= gAbA + 500) { VTell(L"The loop end must be later than the start"); return; }
        gAbB = p;
        Fmt(t, 100, L"Looping up to %ls. Press U to stop the loop.", tm);
    } else { gAbA = gAbB = -1; Fmt(t, 100, L"Loop off"); }
    VTell(t);
}

static void VlcChapter(int dir)
{
    if (!NeedVlc()) return;
    if (dir > 0 && V.mp_next_chapter) V.mp_next_chapter(gVlcMp);
    else if (dir < 0 && V.mp_prev_chapter) V.mp_prev_chapter(gVlcMp);
    VTell(dir > 0 ? L"Next chapter" : L"Previous chapter");
}

static void ApplyOnTop(void)
{
    SetWindowPos(hMain, gOnTop ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}

static void PlayClipboardUrl(void)
{
    wchar_t url[1024];
    HANDLE h;
    const wchar_t *s;
    size_t n;
    url[0] = 0;
    if (OpenClipboard(hMain)) {
        h = GetClipboardData(CF_UNICODETEXT);
        if (h) {
            s = (const wchar_t *)GlobalLock(h);
            if (s) { Fmt(url, 1024, L"%ls", s); GlobalUnlock(h); }
        }
        CloseClipboard();
    }
    while (url[0] == L' ' || url[0] == L'\r' || url[0] == L'\n' || url[0] == L'\t') memmove(url, url + 1, (wcslen(url)) * sizeof(wchar_t));
    n = wcslen(url);
    while (n && (url[n - 1] == L' ' || url[n - 1] == L'\r' || url[n - 1] == L'\n' || url[n - 1] == L'\t')) url[--n] = 0;
    if (!VIsUrl(url)) {
        VTell(L"Copy a stream address (http, https, rtsp, rtmp, mms, udp) first, then choose this again.");
        return;
    }
    AddFile(url);
    PlayIndex(gN - 1);
}

/* ---- subtitle tracks of the video (menu is filled each time it opens) */
static int gSpuId[40], gSpuN;

static void VlcFillSpuMenu(HMENU hm)
{
    VTrack *list, *d;
    int cur, n = 0;
    while (GetMenuItemCount(hm) > 0) DeleteMenu(hm, 0, MF_BYPOSITION);
    gSpuN = 0;
    if (!gVlc || !V.v_spu_desc) {
        AppendMenuW(hm, MF_STRING | MF_GRAYED, IDM_SPU, L"Subtitle tracks show here while a video plays with the VLC engine");
        return;
    }
    cur = V.v_get_spu(gVlcMp);
    list = V.v_spu_desc(gVlcMp);
    for (d = list; d && n < 40; d = d->next, n++) {
        wchar_t w[200];
        gSpuId[n] = d->id;
        w[0] = 0;
        if (d->name) MultiByteToWideChar(CP_UTF8, 0, d->name, -1, w, 200);
        if (d->id == -1) wcscpy(w, L"No subtitles");
        AppendMenuW(hm, MF_STRING | (d->id == cur ? MF_CHECKED : 0), (UINT_PTR)(IDM_SPU + n), w[0] ? w : L"Track");
    }
    gSpuN = n;
    if (list && V.track_release) V.track_release(list);
    if (!n) AppendMenuW(hm, MF_STRING | MF_GRAYED, IDM_SPU, L"This video has no subtitle tracks");
}

/* ---- audio tracks of the video (menu is filled each time it opens; F3 / Shift+F3 step through them) */
static int gAudId[40], gAudN;

static int VlcAudioList(int *ids, wchar_t names[][160], int *cur)
{
    VTrack *list, *d;
    int n = 0;
    *cur = -1;
    if (!gVlc || !V.a_desc || !V.a_get_track) return 0;
    *cur = V.a_get_track(gVlcMp);
    list = V.a_desc(gVlcMp);
    for (d = list; d && n < 40; d = d->next) {
        if (d->id < 0) continue;                            /* "Disable" is not offered: the sound is always BK Player's */
        ids[n] = d->id;
        names[n][0] = 0;
        if (d->name) MultiByteToWideChar(CP_UTF8, 0, d->name, -1, names[n], 160);
        if (!names[n][0]) Fmt(names[n], 160, L"Audio track %d", n + 1);
        n++;
    }
    if (list && V.track_release) V.track_release(list);
    return n;
}

static void VlcFillAudMenu(HMENU hm)
{
    int ids[40], n, cur, i;
    static wchar_t names[40][160];
    while (GetMenuItemCount(hm) > 0) DeleteMenu(hm, 0, MF_BYPOSITION);
    gAudN = 0;
    if (!gVlc || !V.a_desc) {
        AppendMenuW(hm, MF_STRING | MF_GRAYED, IDM_ATRK, L"Audio tracks show here while a video plays with the VLC engine");
        return;
    }
    n = VlcAudioList(ids, names, &cur);
    for (i = 0; i < n && i < 28; i++) {
        gAudId[i] = ids[i];
        AppendMenuW(hm, MF_STRING | (ids[i] == cur ? MF_CHECKED : 0), (UINT_PTR)(IDM_ATRK + i), names[i]);
    }
    gAudN = i;
    if (!n) AppendMenuW(hm, MF_STRING | MF_GRAYED, IDM_ATRK, L"This video has no audio tracks");
}

static void VlcAudioStep(int dir)
{
    int ids[40], n, cur, i, at = -1;
    static wchar_t names[40][160];
    wchar_t t[260];
    if (!gVlc || !V.a_set_track) {
        VTell(L"Audio tracks can be changed while a video plays with the VLC video engine.");
        return;
    }
    n = VlcAudioList(ids, names, &cur);
    if (n < 2) { VTell(n == 1 ? L"This video has only one audio track." : L"This video has no audio track."); return; }
    for (i = 0; i < n; i++) if (ids[i] == cur) at = i;
    i = at < 0 ? 0 : (at + dir + n) % n;
    V.a_set_track(gVlcMp, ids[i]);
    Fmt(t, 260, L"Audio track %d of %d: %ls", i + 1, n, names[i]);
    VTell(t);
}

/* ---- Video adjustments and delays window */
enum { IDVA_ON = 800, IDVA_RESET, IDVA_CLOSE, IDVA_TB = 810 };      /* 810..817 sliders */
static HWND hVid, hVidOn, hVidLbl[8], hVidTb[8];
static const wchar_t *kVidName[8] = { L"Brightness", L"Contrast", L"Saturation", L"Hue", L"Gamma", L"Playback speed", L"Audio delay", L"Subtitle delay" };
static const int kVidMin[8] = { 0, 0, 0, -180, 10, 25, -100, -100 };
static const int kVidMax[8] = { 200, 200, 300, 180, 300, 400, 100, 100 };

static int VidGet(int i)
{
    switch (i) {
    case 0: return gVBri;
    case 1: return gVCon;
    case 2: return gVSat;
    case 3: return gVHue;
    case 4: return gVGam;
    case 5: return gVRate;
    case 6: return gAudDelay / 50;
    default: return gSubDelay / 50;
    }
}

static void VidSet(int i, int v)
{
    if (v < kVidMin[i]) v = kVidMin[i];
    if (v > kVidMax[i]) v = kVidMax[i];
    switch (i) {
    case 0: gVBri = v; break;
    case 1: gVCon = v; break;
    case 2: gVSat = v; break;
    case 3: gVHue = v; break;
    case 4: gVGam = v; break;
    case 5: gVRate = v; VlcApplyRate(); return;
    case 6: gAudDelay = v * 50; VlcApplyDelays(); return;
    default: gSubDelay = v * 50; VlcApplyDelays(); gCueShown = -1; return;
    }
    VlcApplyAdjust();
}

static void VidLabel(int i)
{
    wchar_t t[100];
    int v = VidGet(i);
    switch (i) {
    case 3: Fmt(t, 100, L"%ls: %d degrees", kVidName[i], v); break;
    case 4: Fmt(t, 100, L"%ls: %d.%02d", kVidName[i], v / 100, v % 100); break;
    case 5: Fmt(t, 100, L"%ls: %d.%02dx", kVidName[i], v / 100, v % 100); break;
    case 6:
    case 7: Fmt(t, 100, L"%ls: %d milliseconds (0 = in sync)", kVidName[i], v * 50); break;
    default: Fmt(t, 100, L"%ls: %d%%", kVidName[i], v); break;
    }
    SetWindowTextW(hVidLbl[i], t);
}

static void VidSync(void)
{
    int i;
    SendMessageW(hVidOn, BM_SETCHECK, gVAdjOn ? BST_CHECKED : BST_UNCHECKED, 0);
    for (i = 0; i < 8; i++) {
        SendMessageW(hVidTb[i], TBM_SETPOS, TRUE, VidGet(i));
        VidLabel(i);
    }
}

static LRESULT CALLBACK VidProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_HSCROLL: {
        int i = GetDlgCtrlID((HWND)lp) - IDVA_TB;
        if (i >= 0 && i < 8) {
            VidSet(i, (int)SendMessageW(hVidTb[i], TBM_GETPOS, 0, 0));
            VidLabel(i);
        }
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDVA_ON:
            gVAdjOn = (SendMessageW(hVidOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            VlcApplyAdjust();
            break;
        case IDVA_RESET:
            gVBri = gVCon = gVSat = gVGam = 100; gVHue = 0; gVRate = 100; gAudDelay = 0; gSubDelay = 0;
            VlcApplyAdjust(); VlcApplyRate(); VlcApplyDelays();
            gCueShown = -1;
            VidSync();
            break;
        case IDVA_CLOSE:
        case IDCANCEL:
            SendMessageW(h, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_CLOSE:                                 /* closing only hides the window: YouTube keeps playing in the background */
        ShowWindow(h, SW_HIDE);
        if (hMain) SetForegroundWindow(hMain);
        SpeakViaReader(L"YouTube keeps playing in the background. Press Y to bring it back.");
        return 0;
    case WM_DESTROY:
        hVid = NULL;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void ShowVideoTools(void)
{
    RECT r;
    int i, y = 44;
    if (hVid) { SetForegroundWindow(hVid); return; }
    r.left = 0; r.top = 0; r.right = 520; r.bottom = 560;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    hVid = CreateWindowExW(0, L"BKVidWin", L"Video adjustments and delays", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, hMain, NULL, gInst, NULL);
    if (!hVid) return;
    CreateWindowExW(0, L"STATIC", L"Picture settings and speed work while a video plays with the VLC engine.",
                    WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 10, 490, 22, hVid, NULL, gInst, NULL);
    hVidOn = CreateWindowExW(0, L"BUTTON", L"&Enable the picture adjustments (brightness to gamma)",
                             WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | WS_TABSTOP, 12, y, 490, 24, hVid, (HMENU)(INT_PTR)IDVA_ON, gInst, NULL);
    y += 34;
    for (i = 0; i < 8; i++) {          /* the label right before a slider names it */
        hVidLbl[i] = CreateWindowExW(0, L"STATIC", kVidName[i], WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 12, y, 490, 20, hVid, NULL, gInst, NULL);
        hVidTb[i] = CreateWindowExW(0, TRACKBAR_CLASSW, kVidName[i], WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                                    12, y + 22, 490, 28, hVid, (HMENU)(INT_PTR)(IDVA_TB + i), gInst, NULL);
        SendMessageW(hVidTb[i], TBM_SETRANGE, TRUE, MAKELONG(kVidMin[i], kVidMax[i]));
        SendMessageW(hVidTb[i], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hVidTb[i], TBM_SETPAGESIZE, 0, (kVidMax[i] - kVidMin[i]) > 100 ? 10 : 5);
        y += 56;
    }
    CreateWindowExW(0, L"BUTTON", L"&Reset all", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP, 12, y + 4, 120, 32, hVid, (HMENU)(INT_PTR)IDVA_RESET, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"&Close", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | WS_TABSTOP, 142, y + 4, 110, 32, hVid, (HMENU)(INT_PTR)IDVA_CLOSE, gInst, NULL);
    EnumChildWindows(hVid, SetFontProc, (LPARAM)gFont);
    VidSync();
    SetFocus(hVidOn);
}

/* ---- instruments: piano, tabla, violin, flute, drum set and mridangam, played from the computer keyboard (Audio menu > Instruments, Ctrl+I).
 * The sound is made here by the program itself (no sample files): every note is a "voice". Piano and tabla die away by
 * themselves, violin and flute keep sounding while the key is held and fade out when it is let go. */
#define INS_RATE   44100
#define INS_VOICES 24
enum { INS_PIANO, INS_TABLA, INS_VIOLIN, INS_FLUTE, INS_DRUMS, INS_MRIDANGAM, INS_N };

typedef struct {
    int   on, inst, key, perc;      /* key = the keyboard key that holds the note (to find it again on release) */
    int   stroke;                   /* tabla and mridangam: which stroke; drum set: which drum */
    float f, vel, pan;              /* frequency, loudness, stereo place (-1 left ... +1 right) */
    long  n, rn, maxn;              /* samples since the start, since the release (-1 while held), longest life */
    float ph[16];                   /* oscillator phases 0..1 */
    float e[12], dec[12];           /* decaying amplitudes and the multiplier that makes them decay */
    float att, attc, damp, reld;    /* attack ramp, and the fade-out after the key is let go */
    float lp, lp2, lp3;             /* low pass states for the noise (hammer, bow, breath, the skin of the drums) */
    float ry1[12], ry2[12], cc[12], rr[12], rg[12], rd[12], w0[12];   /* resonator bank of the drums: state, coefficients, gain, radius, angle */
    int   pulseN;                   /* length of the contact pulse in samples */
    unsigned rng;
} InsVoice;

/* Tabla and mridangam, modelled on what the measurements of real drums show (C. V. Raman and later studies):
 *  - the right drum (dayan; on the mridangam the right head) is loaded with the black syahi, so it rings with a fundamental and four
 *    overtones that are very nearly harmonic. The fundamental sits about 7% off the series, which gives the bell-like tone.
 *    A struck skin starts a little sharp for a few milliseconds.
 *  - the bass drum (bayan; the mridangam's left head): a main tone around 100 Hz with weak overtones near 2.9 and 4.5 times that.
 *    When the heel of the palm presses, the pitch bends UP and comes back down slowly (the "whoop" of the ge stroke).
 *  - three families: ringing strokes (clear pitch, sharp attack, long sustain), damped strokes (short, little pitch) and the bass stroke. */
typedef struct {
    float dA[5], dTau;              /* right drum: strength of the fundamental and 4 overtones, ring time in seconds */
    float bA, bTau, bLo, bHi, bBend;/* bass drum: strength, ring time, pitch at the strike, pitch it bends up to, how long the bend lasts */
    float click;                    /* the slap of the fingers or the palm */
    float pw;                       /* contact time of the fingers on the right drum in ms (short = bright, long = round) */
} InsStroke;

static const InsStroke kInsStroke[8] = {
    /* 0 Dha  = Na + Ge   */ { { 0.30f, 1.00f, 0.85f, 0.55f, 0.30f }, 0.40f, 1.0f, 0.50f,  98.0f, 128.0f, 0.28f, 0.45f, 0.50f },
    /* 1 Dhin = Tin + Ge  */ { { 0.40f, 1.00f, 0.70f, 0.40f, 0.20f }, 0.55f, 1.0f, 0.50f,  98.0f, 128.0f, 0.28f, 0.30f, 0.60f },
    /* 2 Na   (rim, ring) */ { { 0.30f, 1.00f, 0.85f, 0.55f, 0.30f }, 0.40f, 0.0f, 0.10f,  98.0f,  98.0f, 0.10f, 0.45f, 0.50f },
    /* 3 Tin  (rim, full) */ { { 0.40f, 1.00f, 0.70f, 0.40f, 0.20f }, 0.55f, 0.0f, 0.10f,  98.0f,  98.0f, 0.10f, 0.30f, 0.60f },
    /* 4 Tun  (centre)    */ { { 1.70f, 1.35f, 0.58f, 0.25f, 0.08f }, 0.20f, 0.0f, 0.10f,  98.0f,  98.0f, 0.10f, 0.30f, 2.00f },
    /* 5 Te   (damped)    */ { { 0.35f, 0.90f, 0.60f, 0.35f, 0.20f }, 0.06f, 0.0f, 0.10f,  98.0f,  98.0f, 0.10f, 0.80f, 1.00f },
    /* 6 Ge   (bass, bend)*/ { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, 0.10f, 1.0f, 0.50f,  98.0f, 128.0f, 0.28f, 0.30f, 1.00f },
    /* 7 Ke   (bass slap) */ { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, 0.10f, 0.8f, 0.03f, 120.0f, 120.0f, 0.10f, 1.00f, 1.50f }
};

/* mridangam: the right head is tuned to D (147 Hz), the left head gives the bass */
static const InsStroke kInsMrid[8] = {
    /* 0 Tha   (rim, crisp)       */ { { 0.30f, 1.00f, 0.90f, 0.70f, 0.40f }, 0.30f, 0.0f, 0.10f,  80.0f,  80.0f, 0.10f, 0.50f, 0.60f },
    /* 1 Thi   (rim, bright ring) */ { { 0.20f, 1.00f, 1.00f, 0.80f, 0.50f }, 0.35f, 0.0f, 0.10f,  80.0f,  80.0f, 0.10f, 0.35f, 0.50f },
    /* 2 Nam   (soft ring)        */ { { 0.80f, 1.00f, 0.50f, 0.25f, 0.10f }, 0.45f, 0.0f, 0.10f,  80.0f,  80.0f, 0.10f, 0.25f, 1.20f },
    /* 3 Din   (open, resonant)   */ { { 1.00f, 0.70f, 0.35f, 0.15f, 0.08f }, 0.55f, 0.0f, 0.10f,  80.0f,  80.0f, 0.10f, 0.20f, 1.80f },
    /* 4 Ta    (dead slap)        */ { { 0.20f, 0.70f, 0.60f, 0.40f, 0.30f }, 0.05f, 0.0f, 0.10f,  80.0f,  80.0f, 0.10f, 0.70f, 0.80f },
    /* 5 Thom  (bass, rising)     */ { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, 0.10f, 1.0f, 0.55f,  80.0f, 102.0f, 0.30f, 0.30f, 1.00f },
    /* 6 Dheem (bass and Din)     */ { { 1.00f, 0.70f, 0.35f, 0.15f, 0.08f }, 0.50f, 1.0f, 0.55f,  80.0f, 102.0f, 0.30f, 0.25f, 1.80f },
    /* 7 Chapu (bass, dead slap)  */ { { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f }, 0.10f, 0.8f, 0.04f, 110.0f, 110.0f, 0.10f, 1.00f, 1.50f }
};

/* the drum set. Every drum is a pitched part that glides down (kick, toms), a second tone, hissing noise (snare, hats, cymbals),
 * metal ringing (cymbals, cowbell) and a click of the stick. */
typedef struct {
    float pF0, pF1, pGl, pA, pTau;  /* pitched part: end pitch, start pitch, glide time, strength, ring time */
    float p2F, p2A, p2Tau;          /* a second tone */
    float nA, nTau, nHp;            /* noise: strength, ring time, high pass amount (bigger = only the highest hiss) */
    float mF, mA, mTau;             /* metal ringing: base pitch, strength, ring time */
    float cA, pan, len;             /* stick click, stereo place, longest life in seconds */
} InsDrum;
#define INS_DRUM_N 13
static const InsDrum kInsDrum[INS_DRUM_N] = {
    /*  0 Kick         */ {  48.0f, 160.0f, 0.035f, 1.00f, 0.30f,    0.0f, 0.00f, 0.01f,  0.00f, 0.01f, 0.10f,    0.0f, 0.00f, 0.01f,  0.35f,  0.00f, 0.60f },
    /*  1 Snare        */ { 185.0f, 215.0f, 0.020f, 0.55f, 0.09f,  330.0f, 0.25f, 0.06f,  0.85f, 0.14f, 0.08f,    0.0f, 0.00f, 0.01f,  0.20f, -0.10f, 0.50f },
    /*  2 Closed hi-hat*/ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.55f, 0.035f, 0.35f, 3500.0f, 0.12f, 0.03f,  0.00f,  0.30f, 0.15f },
    /*  3 Open hi-hat  */ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.50f, 0.30f, 0.35f, 3500.0f, 0.12f, 0.28f,  0.00f,  0.30f, 1.00f },
    /*  4 High tom     */ { 190.0f, 270.0f, 0.040f, 0.90f, 0.28f,    0.0f, 0.00f, 0.01f,  0.00f, 0.01f, 0.10f,    0.0f, 0.00f, 0.01f,  0.25f, -0.35f, 0.80f },
    /*  5 Mid tom      */ { 140.0f, 205.0f, 0.045f, 1.00f, 0.34f,    0.0f, 0.00f, 0.01f,  0.00f, 0.01f, 0.10f,    0.0f, 0.00f, 0.01f,  0.25f,  0.00f, 1.00f },
    /*  6 Floor tom    */ {  95.0f, 140.0f, 0.050f, 1.00f, 0.46f,    0.0f, 0.00f, 0.01f,  0.00f, 0.01f, 0.10f,    0.0f, 0.00f, 0.01f,  0.25f,  0.35f, 1.30f },
    /*  7 Crash        */ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.50f, 1.20f, 0.22f,  410.0f, 0.22f, 1.50f,  0.00f, -0.40f, 3.50f },
    /*  8 Ride         */ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.08f, 0.60f, 0.30f,  540.0f, 0.30f, 1.40f,  0.30f,  0.45f, 3.00f },
    /*  9 Side stick   */ { 520.0f, 480.0f, 0.010f, 0.60f, 0.03f, 1650.0f, 0.30f, 0.015f, 0.40f, 0.02f, 0.15f,    0.0f, 0.00f, 0.01f,  0.30f, -0.10f, 0.15f },
    /* 10 Hand clap    */ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.90f, 0.09f, 0.12f,    0.0f, 0.00f, 0.01f,  0.00f,  0.00f, 0.35f },
    /* 11 Cowbell      */ { 540.0f, 540.0f, 0.010f, 0.50f, 0.22f,  811.0f, 0.40f, 0.18f,  0.00f, 0.01f, 0.10f,    0.0f, 0.00f, 0.01f,  0.00f,  0.50f, 0.80f },
    /* 12 Splash       */ {   0.0f,   0.0f, 0.010f, 0.00f, 0.01f,    0.0f, 0.00f, 0.01f,  0.45f, 0.45f, 0.30f,  620.0f, 0.22f, 0.50f,  0.00f, -0.20f, 1.50f }
};

#define INS_TWO_PI_C 6.2831853f
static float f0z(float f0, float ratio) { return f0 * ratio; }

static const InsStroke *InsStrokeOf(int inst, int stroke)
{
    return inst == INS_MRIDANGAM ? &kInsMrid[stroke & 7] : &kInsStroke[stroke & 7];
}

static InsVoice gInsV[INS_VOICES];
static unsigned gInsHits;                       /* counts every note, so no two hits get the same random numbers */
static int   gInsInst = INS_PIANO, gInsOct = 0;     /* instrument, octave shift -2..+2 */
static float gInsVol = 0.7f;

static float InsRnd(InsVoice *v)
{
    v->rng ^= v->rng << 13;
    v->rng ^= v->rng >> 17;
    v->rng ^= v->rng << 5;
    return (float)(v->rng & 0xFFFFFF) / 8388608.0f - 1.0f;
}

static float InsDec(float tau) { return expf(-1.0f / (tau * INS_RATE)); }      /* per-sample multiplier for a decay time */

/* start a note. key = keyboard key, semi = semitones above C of the middle octave (tabla: stroke number) */
static void InsStart(int inst, int key, float f, int stroke)
{
    int i, k, slot = -1;
    InsVoice *v;
    long oldest = -1;
    for (i = 0; i < INS_VOICES; i++) if (!gInsV[i].on) { slot = i; break; }
    if (slot < 0) {                                     /* all busy: take over the oldest note */
        for (i = 0; i < INS_VOICES; i++) if (gInsV[i].n > oldest) { oldest = gInsV[i].n; slot = i; }
    }
    v = &gInsV[slot];
    memset(v, 0, sizeof(*v));
    v->on = 1; v->inst = inst; v->key = key; v->f = f; v->stroke = stroke; v->vel = 1.0f; v->rn = -1;
    v->rng = 2463534242u + (unsigned)(key * 7919) + (unsigned)slot * 104729u + (++gInsHits) * 2654435761u; if (!v->rng) v->rng = 1u; v->damp = 1.0f;
    switch (inst) {
    case INS_PIANO: {
        float tau0 = 3.0f * sqrtf(261.63f / f);
        if (tau0 > 4.5f) tau0 = 4.5f;
        if (tau0 < 0.5f) tau0 = 0.5f;
        for (k = 0; k < 6; k++) { v->e[k] = 1.0f; v->dec[k] = InsDec(tau0 / (1.0f + 0.7f * k)); }
        v->e[6] = 1.0f; v->dec[6] = InsDec(tau0);                 /* the second string */
        v->e[7] = 1.0f; v->dec[7] = InsDec(0.012f);               /* the hammer */
        v->attc = 1.0f - InsDec(0.002f);
        v->reld = InsDec(0.15f);                                  /* the damper falls on the string */
        v->maxn = (long)(tau0 * 7.0f * INS_RATE);
        v->pan = (logf(f / 261.63f) / 0.693147f) * 0.35f;         /* low notes left, high notes right */
        if (v->pan > 0.8f) v->pan = 0.8f;
        if (v->pan < -0.8f) v->pan = -0.8f;
        break;
    }
    case INS_DRUMS: {
        const InsDrum *d = &kInsDrum[stroke % INS_DRUM_N];
        v->perc = 1;
        v->e[0] = 1.0f; v->dec[0] = InsDec(d->pGl);
        v->e[1] = 1.0f; v->dec[1] = InsDec(d->pTau);
        v->e[2] = 1.0f; v->dec[2] = InsDec(d->p2Tau);
        v->e[3] = 1.0f; v->dec[3] = InsDec(d->nTau);
        v->e[4] = 1.0f; v->dec[4] = InsDec(d->mTau);
        v->e[5] = 1.0f; v->dec[5] = InsDec(0.004f);               /* the click of the stick */
        v->attc = 1.0f - InsDec(0.0006f);
        v->pan = d->pan;
        v->maxn = (long)(d->len * INS_RATE);
        break;
    }
    case INS_TABLA:
    case INS_MRIDANGAM: {
        const InsStroke *s = InsStrokeOf(inst, stroke);
        static const float hz[5] = { 0.93f, 2.0f, 3.0f, 4.0f, 5.0f };   /* the loaded head: fundamental about 7% off, overtones harmonic */
        float tv = 0.90f + 0.10f * (InsRnd(v) + 1.0f);                  /* every hit is a little different: ring time, strength, pitch */
        float av = 0.88f + 0.12f * (InsRnd(v) + 1.0f);
        v->perc = 1;
        v->vel = av;
        v->pulseN = (int)(s->pw * 0.001f * INS_RATE);
        if (v->pulseN < 8) v->pulseN = 8;
        for (k = 0; k < 5; k++) {                                       /* right drum: each mode (and a twin mode a touch away) is a resonator */
            int t;
            for (t = 0; t < 2; t++) {
                int i = k + 5 * t;
                float amp = s->dA[k] * (t ? 0.15f : 1.0f) * (0.90f + 0.10f * (InsRnd(v) + 1.0f));
                float f = f0z(v->f, hz[k]) * (1.0f + 0.0035f * InsRnd(v)) * (t ? 1.003f : 1.0f);
                float tau = s->dTau * tv / (1.0f + 1.0f * (float)k) * (t ? 0.85f : 1.0f);
                float r = expf(-1.0f / (tau * INS_RATE));
                v->w0[i] = INS_TWO_PI_C * f / INS_RATE;
                v->rd[i] = r;
                v->rr[i] = r * r;
                v->cc[i] = 2.0f * r * cosf(v->w0[i]);
                v->rg[i] = amp * sinf(v->w0[i]) * 1.1f;
            }
        }
        {                                                               /* bass drum: a shell resonance excited by the palm */
            float fr = 250.0f, r = expf(-1.0f / (0.10f * INS_RATE)), w = INS_TWO_PI_C * fr / INS_RATE;
            v->w0[10] = w; v->rd[10] = r; v->rr[10] = r * r; v->cc[10] = 2.0f * r * cosf(w); v->rg[10] = sinf(w) * 0.7f;
        }
        v->e[0] = 1.0f; v->dec[0] = InsDec(0.10f * tv);                 /* bass: the quick first part of the fade */
        v->e[1] = 1.0f; v->dec[1] = InsDec(0.18f * tv);                 /* bass overtone at 2.9x */
        v->e[2] = 1.0f; v->dec[2] = InsDec(0.10f * tv);                 /* bass overtone at 4.5x */
        v->e[5] = 1.0f; v->dec[5] = InsDec(s->bBend * tv);              /* the bass pitch coming back down */
        v->e[6] = 1.0f; v->dec[6] = InsDec(s->bTau * tv);               /* the slow part of the bass fade */
        v->e[7] = 1.0f; v->dec[7] = InsDec(0.015f);                     /* the slap of skin and fingers */
        v->e[8] = 0.0f; v->dec[8] = 1.0f - InsDec(0.03f);               /* the bass pitch going up (rise time 30 ms) */
        v->e[9] = 1.0f; v->dec[9] = InsDec(0.025f);                     /* a struck skin starts a little sharp */
        v->attc = 1.0f - InsDec(0.0004f);
        v->maxn = (long)((s->dTau > s->bTau ? s->dTau : s->bTau) * 5.0f * tv * INS_RATE);
        if (v->maxn < INS_RATE / 5) v->maxn = INS_RATE / 5;
        break;
    }
    case INS_VIOLIN:
        v->attc = 1.0f - InsDec(0.06f);
        v->reld = InsDec(0.12f);
        v->maxn = 40L * INS_RATE;
        v->pan = -0.15f;
        break;
    default:                                                      /* flute */
        v->attc = 1.0f - InsDec(0.05f);
        v->reld = InsDec(0.10f);
        v->e[0] = 1.0f; v->dec[0] = InsDec(0.04f);                /* the breath at the start of the note */
        v->maxn = 40L * INS_RATE;
        v->pan = 0.15f;
        break;
    }
}

/* the key was let go: violin and flute fade out, the piano damper falls; the drums just ring on */
static void InsRelease(int key)
{
    int i;
    for (i = 0; i < INS_VOICES; i++)
        if (gInsV[i].on && gInsV[i].key == key && gInsV[i].rn < 0 && !gInsV[i].perc) gInsV[i].rn = 0;
}

static void InsReleaseAll(void)
{
    int i;
    for (i = 0; i < INS_VOICES; i++)
        if (gInsV[i].on && gInsV[i].rn < 0 && !gInsV[i].perc) gInsV[i].rn = 0;
}

/* a small room around every instrument, so the sound is not dry and flat: 4 comb filters and 2 all-pass filters per side */
#define INS_RV_MAX 1500
static float gInsRvC[2][4][INS_RV_MAX], gInsRvA[2][2][600], gInsRvD[2][4];
static int   gInsRvPos[2][4], gInsRvAPos[2][2];

static void InsMute(void)                                         /* silence everything at once */
{
    memset(gInsV, 0, sizeof(gInsV));
    memset(gInsRvC, 0, sizeof(gInsRvC));
    memset(gInsRvA, 0, sizeof(gInsRvA));
    memset(gInsRvD, 0, sizeof(gInsRvD));
    memset(gInsRvPos, 0, sizeof(gInsRvPos));
    memset(gInsRvAPos, 0, sizeof(gInsRvAPos));
}

static float InsSendOf(int inst)                                  /* how much of each instrument goes to the room */
{
    switch (inst) {
    case INS_TABLA: case INS_MRIDANGAM: return 0.12f;
    case INS_DRUMS: return 0.35f;
    default: return 1.0f;
    }
}

static float InsRoom(int ch, float in)
{
    static const int cl[2][4] = { { 1116, 1188, 1277, 1356 }, { 1139, 1211, 1300, 1379 } };
    static const int al[2][2] = { { 556, 441 }, { 579, 464 } };
    float sum = 0.0f;
    int i;
    for (i = 0; i < 4; i++) {
        float *b = gInsRvC[ch][i];
        int p = gInsRvPos[ch][i];
        float y = b[p];
        gInsRvD[ch][i] += 0.35f * (y - gInsRvD[ch][i]);             /* the walls soak up the highs */
        b[p] = in + 0.80f * gInsRvD[ch][i];
        if (++gInsRvPos[ch][i] >= cl[ch][i]) gInsRvPos[ch][i] = 0;
        sum += y;
    }
    sum *= 0.25f;
    for (i = 0; i < 2; i++) {
        float *b = gInsRvA[ch][i];
        int p = gInsRvAPos[ch][i];
        float y = b[p];
        float x = sum + 0.5f * y;
        b[p] = x;
        sum = y - 0.5f * x;
        if (++gInsRvAPos[ch][i] >= al[ch][i]) gInsRvAPos[ch][i] = 0;
    }
    return sum;
}

#define INS_TWO_PI 6.2831853f

static float InsOsc(InsVoice *v, int idx, float freq)                 /* one sine oscillator */
{
    v->ph[idx] += freq / INS_RATE;
    if (v->ph[idx] >= 1.0f) v->ph[idx] -= 1.0f;
    return sinf(INS_TWO_PI * v->ph[idx]);
}

/* one sample of one voice, added to *l and *r */
static void InsVoiceSample(InsVoice *v, float *l, float *r)
{
    float s = 0.0f, t = (float)v->n / INS_RATE, th;
    int k;
    v->att += (1.0f - v->att) * v->attc;
    if (v->rn >= 0) { v->damp *= v->reld; v->rn++; }
    switch (v->inst) {
    case INS_PIANO: {
        static const float amp[6] = { 1.00f, 0.55f, 0.32f, 0.20f, 0.12f, 0.07f };
        for (k = 0; k < 6; k++) {
            float fk = (float)(k + 1) * v->f * sqrtf(1.0f + 0.0004f * (float)((k + 1) * (k + 1)));
            if (fk < INS_RATE * 0.45f) s += amp[k] * v->e[k] * InsOsc(v, k, fk);
            v->e[k] *= v->dec[k];
        }
        s += 0.45f * v->e[6] * InsOsc(v, 6, v->f * 1.0018f);    /* a second string a little out of tune: the piano's shimmer */
        v->e[6] *= v->dec[6];
        v->lp += 0.15f * (InsRnd(v) - v->lp);
        s += 1.5f * v->lp * v->e[7];                             /* the hammer thump */
        v->e[7] *= v->dec[7];
        s *= v->att * v->damp * 0.20f * v->vel;
        if (v->n >= v->maxn || v->damp < 0.0004f) v->on = 0;
        break;
    }
    case INS_DRUMS: {
        const InsDrum *d = &kInsDrum[v->stroke % INS_DRUM_N];
        static const float mr[4] = { 1.0f, 1.504f, 2.33f, 3.17f };      /* metal: partials that do not fit together */
        float nz = InsRnd(v), tone = 0.0f, nse, mt = 0.0f, cl;
        if (d->pA > 0.0f) tone = d->pA * v->e[1] * InsOsc(v, 0, d->pF0 + (d->pF1 - d->pF0) * v->e[0]);
        v->e[0] *= v->dec[0]; v->e[1] *= v->dec[1];
        if (d->p2A > 0.0f) tone += d->p2A * v->e[2] * InsOsc(v, 1, d->p2F);
        v->e[2] *= v->dec[2];
        v->lp += d->nHp * (nz - v->lp);
        nse = (nz - v->lp) * d->nA * v->e[3];
        v->e[3] *= v->dec[3];
        if (d->mA > 0.0f) {
            for (k = 0; k < 4; k++) {
                float fk = d->mF * mr[k];
                if (fk < INS_RATE * 0.45f) mt += (k ? 0.6f : 1.0f) * InsOsc(v, 2 + k, fk);
            }
            mt *= d->mA * v->e[4];
        }
        v->e[4] *= v->dec[4];
        cl = nz * d->cA * v->e[5];
        v->e[5] *= v->dec[5];
        s = (tone + nse + mt + cl) * 0.55f * v->att * v->vel;
        if (v->stroke == 10) s *= (t < 0.028f) ? 0.55f + 0.45f * cosf(INS_TWO_PI * t / 0.009f) : 1.0f;   /* a clap is a few hands one after another */
        if (v->n >= v->maxn) v->on = 0;
        break;
    }
    case INS_TABLA:
    case INS_MRIDANGAM: {
        const InsStroke *st = InsStrokeOf(v->inst, v->stroke);
        float dayan = 0.0f, bayan = 0.0f, nz = InsRnd(v), hp, band, x, fb, pulse = 0.0f, drive, body, thump;
        int ringing = (st->dA[0] + st->dA[1] > 0.0f);
        v->lp += 0.10f * (nz - v->lp);
        hp = nz - v->lp;                                         /* the skin slap: noise between about 700 Hz and 3 kHz */
        v->lp3 += 0.40f * (hp - v->lp3);
        band = v->lp3 * 3.0f;
        v->lp2 += 0.03f * (nz - v->lp2);                         /* the thud of the big head: noise below about 200 Hz */
        if (v->n < v->pulseN) pulse = sinf(3.14159265f * (float)v->n / (float)v->pulseN) * 1.5707963f / (float)v->pulseN;   /* contact pulse with area 1 */
        if (ringing) {
            int i, upd = (v->e[9] > 0.002f) && ((v->n & 15) == 0);
            x = pulse + nz * 0.0025f * v->e[7];                  /* the finger hits: a smooth pulse plus a little noise, shaking every mode */
            for (i = 0; i < 10; i++) {
                float y;
                if (upd) v->cc[i] = 2.0f * v->rd[i] * cosf(v->w0[i] * (1.0f + 0.025f * v->e[9]));   /* a struck skin starts a little sharp */
                y = v->cc[i] * v->ry1[i] - v->rr[i] * v->ry2[i] + v->rg[i] * x;
                v->ry2[i] = v->ry1[i];
                v->ry1[i] = y;
                dayan += y;
            }
            dayan *= 0.17f;
        }
        v->e[9] *= v->dec[9];
        if (st->bA > 0.0f) {                                     /* bass drum: hit, bend up, come back down slowly */
            float rise = v->e[8], amp, ov;
            v->e[8] += (1.0f - v->e[8]) * v->dec[8];
            fb = st->bLo + (st->bHi - st->bLo) * rise * v->e[5];
            v->e[5] *= v->dec[5];
            amp = 0.45f * v->e[0] + 0.55f * v->e[6];             /* a quick drop first, then a slow tail */
            drive = 1.0f + 2.2f * amp;                           /* the skin is stiffer when it moves a lot: bright at first, round later */
            body = tanhf(drive * InsOsc(v, 5, fb)) / sqrtf(drive);
            ov = 0.30f * v->e[1] * InsOsc(v, 6, fb * 2.9f) + 0.17f * v->e[2] * InsOsc(v, 7, fb * 4.5f);
            thump = pulse * 1.5f;                               /* the palm lands: a push that excites the copper shell */
            {
                float shell = v->cc[10] * v->ry1[10] - v->rr[10] * v->ry2[10] + v->rg[10] * (thump + nz * 0.01f * v->e[7]);
                v->ry2[10] = v->ry1[10];
                v->ry1[10] = shell;
                bayan = st->bA * (amp * body + ov * amp) * 0.34f + shell * 0.28f * st->bA;
            }
            bayan += v->lp2 * 5.0f * v->e[7] * 0.25f * st->bA;
            v->e[0] *= v->dec[0]; v->e[1] *= v->dec[1]; v->e[2] *= v->dec[2]; v->e[6] *= v->dec[6];
        }
        dayan += band * st->click * v->e[7] * (ringing ? 0.20f : 0.0f);
        bayan += band * st->click * v->e[7] * (ringing ? 0.0f : 0.14f);
        v->e[7] *= v->dec[7];
        *l += (bayan * 0.95f + dayan * 0.30f) * v->att * v->vel;     /* bass drum in the left speaker, right drum in the right one */
        *r += (bayan * 0.30f + dayan * 0.95f) * v->att * v->vel;
        if (v->n >= v->maxn) v->on = 0;
        v->n++;
        return;
    }
    case INS_VIOLIN: {
        float vib = 1.0f + 0.0045f * sinf(INS_TWO_PI * 5.4f * t) * (t < 0.35f ? t / 0.35f : 1.0f);
        float fv = v->f * vib;
        for (k = 0; k < 10; k++) {
            float fk = (float)(k + 1) * fv;
            if (fk < INS_RATE * 0.45f) s += powf((float)(k + 1), -0.85f) * InsOsc(v, k, fk);
        }
        v->lp += 0.3f * (InsRnd(v) - v->lp);
        s += 0.05f * v->lp;                                      /* the bow on the string */
        s *= v->att * v->damp * 0.18f * v->vel;
        if (v->n >= v->maxn || v->damp < 0.0004f) v->on = 0;
        break;
    }
    default: {                                                   /* flute */
        static const float amp[4] = { 1.00f, 0.22f, 0.07f, 0.025f };
        float vib = 1.0f + 0.003f * sinf(INS_TWO_PI * 5.0f * t) * (t < 0.5f ? 0.0f : (t < 1.0f ? (t - 0.5f) * 2.0f : 1.0f));
        float fv = v->f * vib;
        for (k = 0; k < 4; k++) {
            float fk = (float)(k + 1) * fv;
            if (fk < INS_RATE * 0.45f) s += amp[k] * InsOsc(v, k, fk);
        }
        v->lp += 0.25f * (InsRnd(v) - v->lp);
        s += v->lp * (0.12f + 0.60f * v->e[0]);                   /* breath, a little stronger at the start */
        v->e[0] *= v->dec[0];
        s *= v->att * v->damp * 0.34f * v->vel;
        if (v->n >= v->maxn || v->damp < 0.0004f) v->on = 0;
        break;
    }
    }
    th = (v->pan + 1.0f) * 0.785398f;                            /* equal-power pan */
    *l += s * cosf(th);
    *r += s * sinf(th);
    v->n++;
}

/* fill frames stereo 16-bit samples */
static void InsRender(short *out, int frames)
{
    int i, j;
    for (i = 0; i < frames; i++) {
        float L = 0.0f, R = 0.0f, sl = 0.0f, sr = 0.0f;
        for (j = 0; j < INS_VOICES; j++) if (gInsV[j].on) {
            float l0 = L, r0 = R, send = InsSendOf(gInsV[j].inst);
            InsVoiceSample(&gInsV[j], &L, &R);
            sl += (L - l0) * send;
            sr += (R - r0) * send;
        }
        L = L * gInsVol * 1.4f;
        R = R * gInsVol * 1.4f;
        L = tanhf(L + 0.22f * InsRoom(0, sl * gInsVol * 1.4f));        /* the room */
        R = tanhf(R + 0.22f * InsRoom(1, sr * gInsVol * 1.4f));
        out[2 * i]     = (short)(L * 30000.0f);
        out[2 * i + 1] = (short)(R * 30000.0f);
    }
}

/* the keyboard: two rows like a piano. Semitones above C (middle octave). Returns -1 for a key that plays nothing. */
static int InsKeySemi(int vk)
{
    static const struct { int vk, semi; } map[] = {
        { 'A', 0 }, { 'W', 1 }, { 'S', 2 }, { 'E', 3 }, { 'D', 4 }, { 'F', 5 }, { 'T', 6 }, { 'G', 7 }, { 'Y', 8 },
        { 'H', 9 }, { 'U', 10 }, { 'J', 11 }, { 'K', 12 }, { 'O', 13 }, { 'L', 14 }, { 'P', 15 }, { 0xBA /* ; */, 16 }
    };
    int i;
    for (i = 0; i < (int)(sizeof(map) / sizeof(map[0])); i++) if (map[i].vk == vk) return map[i].semi;
    return -1;
}

/* play the note of keyboard key vk with the chosen instrument and octave; returns 1 if the key is a note key */
static int InsPlayKey(int vk)
{
    int semi = InsKeySemi(vk), i;
    if (semi < 0) return 0;
    for (i = 0; i < INS_VOICES; i++)                             /* the same key pressed again: release the old note first */
        if (gInsV[i].on && gInsV[i].key == vk && gInsV[i].rn < 0 && !gInsV[i].perc) gInsV[i].rn = 0;
    if (gInsInst == INS_TABLA) {
        static const int stroke[17] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6, 7, -1, -1, -1, -1 };
        if (stroke[semi] < 0) return 1;                          /* the black keys play nothing on the tabla */
        InsStart(INS_TABLA, vk, 196.0f, stroke[semi]);
        return 1;
    }
    if (gInsInst == INS_MRIDANGAM) {
        static const int stroke[17] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6, 7, -1, -1, -1, -1 };
        if (stroke[semi] < 0) return 1;
        InsStart(INS_MRIDANGAM, vk, 147.0f, stroke[semi]);
        return 1;
    }
    if (gInsInst == INS_DRUMS) {
        static const int piece[17] = { 0, 10, 1, 11, 2, 3, 12, 4, -1, 5, -1, 6, 7, -1, 8, -1, 9 };
        if (piece[semi] < 0) return 1;                           /* a few keys play nothing */
        InsStart(INS_DRUMS, vk, 100.0f, piece[semi]);
        return 1;
    }
    {
        int oct = gInsOct + (gInsInst == INS_FLUTE ? 1 : 0);
        float f = 261.6256f * powf(2.0f, (float)(semi + 12 * oct) / 12.0f);
        InsStart(gInsInst, vk, f, 0);
    }
    return 1;
}

/* ---- recording. One "take" has up to two tracks: what is played on the instruments, and the microphone. Both are kept in memory
 * as 44100 Hz stereo 16-bit (10 minutes at most per track) and saved as WAV files. The Studio recording window mixes them with the
 * song that was playing (the song is decoded again by Media Foundation, so it also works while the VLC engine is not used). */
#define REC_MAX_FRAMES (INS_RATE * 600)
typedef struct { short *d; size_t n, cap; } RecTrack;
static RecTrack gRecIns, gRecMic, gRecSong;     /* gRecSong = the decoded song, kept for the mix */
static CRITICAL_SECTION gRecCs;
static int gRecCsInit;
static volatile LONG gRecOn, gRecInsOn, gRecFull;
static int gRecKind;                            /* 0 no take, 1 instrument take, 2 studio take */
static int gRecSaved;
static DWORD gRecT0, gRecLagMs;                 /* start time of the recording; how long after it the song really started */
static wchar_t gRecSongPath[MAX_PATH * 2], gRecDecPath[MAX_PATH * 2];
static unsigned char *gRecPlayImg;
static DWORD gRecPlayT0, gRecPlayMs;

static void RecInit(void)
{
    if (!gRecCsInit) { InitializeCriticalSection(&gRecCs); gRecCsInit = 1; }
}

static int TrackPush(RecTrack *t, const short *st, size_t fr)
{
    if (t->n + fr > REC_MAX_FRAMES) { fr = REC_MAX_FRAMES > t->n ? REC_MAX_FRAMES - t->n : 0; InterlockedExchange(&gRecFull, 1); }
    if (!fr) return 0;
    if (t->n + fr > t->cap) {
        size_t nc = t->cap ? t->cap * 2 : (size_t)INS_RATE * 30;
        short *np;
        if (nc < t->n + fr) nc = t->n + fr;
        if (nc > REC_MAX_FRAMES) nc = REC_MAX_FRAMES;
        np = (short *)realloc(t->d, nc * 2 * sizeof(short));
        if (!np) { InterlockedExchange(&gRecFull, 1); return 0; }
        t->d = np;
        t->cap = nc;
    }
    memcpy(t->d + t->n * 2, st, fr * 2 * sizeof(short));
    t->n += fr;
    return 1;
}

static void RecAppend(RecTrack *t, const short *st, size_t fr)
{
    EnterCriticalSection(&gRecCs);
    TrackPush(t, st, fr);
    LeaveCriticalSection(&gRecCs);
}

static void TrackFree(RecTrack *t) { free(t->d); t->d = NULL; t->n = t->cap = 0; }

static void RecClearTake(void)
{
    RecInit();
    EnterCriticalSection(&gRecCs);
    TrackFree(&gRecIns);
    TrackFree(&gRecMic);
    LeaveCriticalSection(&gRecCs);
    gRecKind = 0;
    gRecSaved = 0;
}

static int RecHasUnsaved(void) { return (gRecIns.n || gRecMic.n) && !gRecSaved; }

static int RecDiscardOk(HWND owner)
{
    if (!RecHasUnsaved()) return 1;
    return MessageBoxW(owner, L"The last recording has not been saved. Start a new one and lose it?", APP_NAME, MB_YESNO | MB_ICONQUESTION) == IDYES;
}

static int RecPeak(const RecTrack *t)
{
    size_t i, m = t->n * 2;
    int p = 0;
    for (i = 0; i < m; i++) { int v = t->d[i]; if (v < 0) v = -v; if (v > p) p = v; }
    return p;
}

/* a WAV file in memory: header filled in, the caller writes the samples at img + 44 */
static void Put32(unsigned char *p, unsigned v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }

static unsigned char *RecWavNew(size_t frames, size_t *size)
{
    size_t bytes = frames * 4;
    unsigned char *p = (unsigned char *)malloc(44 + bytes);
    if (!p) return NULL;
    memcpy(p, "RIFF", 4); Put32(p + 4, (unsigned)(36 + bytes));
    memcpy(p + 8, "WAVEfmt ", 8); Put32(p + 16, 16);
    p[20] = 1; p[21] = 0; p[22] = 2; p[23] = 0;
    Put32(p + 24, INS_RATE); Put32(p + 28, INS_RATE * 4);
    p[32] = 4; p[33] = 0; p[34] = 16; p[35] = 0;
    memcpy(p + 36, "data", 4); Put32(p + 40, (unsigned)bytes);
    *size = 44 + bytes;
    return p;
}

static int RecWriteFile(const wchar_t *path, const unsigned char *img, size_t size)
{
    HANDLE f = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    size_t off = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    while (off < size) {
        DWORD w = 0, chunk = (DWORD)((size - off) > (1u << 20) ? (1u << 20) : (size - off));
        if (!WriteFile(f, img + off, chunk, &w, NULL) || !w) { CloseHandle(f); return 0; }
        off += w;
    }
    CloseHandle(f);
    return 1;
}

static int RecAskPath(HWND owner, const wchar_t *what, wchar_t *dst, int n)
{
    OPENFILENAMEW ofn;
    SYSTEMTIME st;
    GetLocalTime(&st);
    Fmt(dst, (size_t)n, L"%ls %04d-%02d-%02d %02d-%02d.wav", what, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute);
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"WAV audio (*.wav)\0*.wav\0All files\0*.*\0";
    ofn.lpstrFile = dst;
    ofn.nMaxFile = (DWORD)n;
    ofn.lpstrDefExt = L"wav";
    ofn.lpstrTitle = L"Save the recording";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    return GetSaveFileNameW(&ofn);
}

/* listening back to a take: the WAV image is played from memory */
static void RecStopPlay(void)
{
    PlaySoundW(NULL, NULL, 0);
    free(gRecPlayImg);
    gRecPlayImg = NULL;
    gRecPlayMs = 0;
}

static int RecIsPlaying(void) { return gRecPlayImg && (GetTickCount() - gRecPlayT0) < gRecPlayMs; }

static int RecPlayImage(unsigned char *img, size_t frames)
{
    RecStopPlay();
    gRecPlayImg = img;
    gRecPlayT0 = GetTickCount();
    gRecPlayMs = (DWORD)((unsigned long long)frames * 1000ull / INS_RATE) + 400;
    if (!PlaySoundW((LPCWSTR)img, NULL, SND_MEMORY | SND_ASYNC | SND_NODEFAULT)) { RecStopPlay(); return 0; }
    return 1;
}

/* the microphone: waveIn, mono 16-bit, copied into the take as stereo */
#define MIC_FR 2048
#define MIC_NB 4
static HWAVEIN gMicWi;
static WAVEHDR gMicHdr[MIC_NB];
static short gMicBuf[MIC_NB][MIC_FR], gMicSt[MIC_FR * 2];
static HANDLE gMicEvt, gMicThread;
static volatile LONG gMicRun;
static int gMicNext;

static void MicDrain(void)
{
    int guard = 0;
    while (guard++ < MIC_NB && (gMicHdr[gMicNext].dwFlags & WHDR_DONE)) {
        WAVEHDR *h = &gMicHdr[gMicNext];
        size_t fr = h->dwBytesRecorded / 2, i;
        if (fr > MIC_FR) fr = MIC_FR;
        for (i = 0; i < fr; i++) { gMicSt[2 * i] = gMicBuf[gMicNext][i]; gMicSt[2 * i + 1] = gMicBuf[gMicNext][i]; }
        if (fr) RecAppend(&gRecMic, gMicSt, fr);
        if (gMicRun) { h->dwBytesRecorded = 0; waveInAddBuffer(gMicWi, h, sizeof(WAVEHDR)); }
        gMicNext = (gMicNext + 1) % MIC_NB;
    }
}

static DWORD WINAPI MicThread(LPVOID p)
{
    (void)p;
    while (gMicRun) {
        WaitForSingleObject(gMicEvt, 100);
        MicDrain();
    }
    return 0;
}

static void MicStop(void)
{
    int i;
    if (!gMicWi && !gMicThread) return;
    InterlockedExchange(&gMicRun, 0);
    if (gMicEvt) SetEvent(gMicEvt);
    if (gMicThread) { WaitForSingleObject(gMicThread, 2000); CloseHandle(gMicThread); gMicThread = NULL; }
    if (gMicWi) {
        waveInStop(gMicWi);
        waveInReset(gMicWi);
        MicDrain();                                             /* the last, partly filled buffer */
        for (i = 0; i < MIC_NB; i++) waveInUnprepareHeader(gMicWi, &gMicHdr[i], sizeof(WAVEHDR));
        waveInClose(gMicWi);
        gMicWi = NULL;
    }
    if (gMicEvt) { CloseHandle(gMicEvt); gMicEvt = NULL; }
}

static int MicStart(UINT dev)
{
    WAVEFORMATEX wf;
    int i;
    gMicEvt = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!gMicEvt) return 0;
    memset(&wf, 0, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 1;
    wf.nSamplesPerSec = INS_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 2;
    wf.nAvgBytesPerSec = INS_RATE * 2;
    if (waveInOpen(&gMicWi, dev, &wf, (DWORD_PTR)gMicEvt, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        gMicWi = NULL;
        CloseHandle(gMicEvt);
        gMicEvt = NULL;
        return 0;
    }
    for (i = 0; i < MIC_NB; i++) {
        memset(&gMicHdr[i], 0, sizeof(WAVEHDR));
        gMicHdr[i].lpData = (LPSTR)gMicBuf[i];
        gMicHdr[i].dwBufferLength = sizeof(gMicBuf[i]);
        waveInPrepareHeader(gMicWi, &gMicHdr[i], sizeof(WAVEHDR));
        waveInAddBuffer(gMicWi, &gMicHdr[i], sizeof(WAVEHDR));
    }
    gMicNext = 0;
    InterlockedExchange(&gMicRun, 1);
    gMicThread = CreateThread(NULL, 0, MicThread, NULL, 0, NULL);
    if (!gMicThread) { MicStop(); return 0; }
    waveInStart(gMicWi);
    return 1;
}

/* the song as 44100 Hz stereo 16-bit, for the mix. Returns 1 when it could be decoded. */
static int RecDecodeSong(const wchar_t *path)
{
    IMFSourceReader *rd = NULL;
    IMFMediaType *mt = NULL;
    int ok = 0;
    HRESULT hr;
    TrackFree(&gRecSong);
    gRecDecPath[0] = 0;
    if (FAILED(MFCreateSourceReaderFromURL(path, NULL, &rd)) || !rd) return 0;
    rd->lpVtbl->SetStreamSelection(rd, MF_SOURCE_READER_ALL_STREAMS, FALSE);
    if (FAILED(rd->lpVtbl->SetStreamSelection(rd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE))) goto done;
    if (FAILED(MFCreateMediaType(&mt)) || !mt) goto done;
    mt->lpVtbl->SetGUID(mt, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
    mt->lpVtbl->SetGUID(mt, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_NUM_CHANNELS, 2);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_SAMPLES_PER_SECOND, INS_RATE);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_BLOCK_ALIGNMENT, 4);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_AUDIO_AVG_BYTES_PER_SECOND, INS_RATE * 4);
    mt->lpVtbl->SetUINT32(mt, &MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
    hr = rd->lpVtbl->SetCurrentMediaType(rd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, NULL, mt);
    mt->lpVtbl->Release(mt);
    mt = NULL;
    if (FAILED(hr)) goto done;
    for (;;) {
        IMFSample *s = NULL;
        DWORD fl = 0;
        LONGLONG ts = 0;
        if (FAILED(rd->lpVtbl->ReadSample(rd, MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, NULL, &fl, &ts, &s))) break;
        if (s) {
            IMFMediaBuffer *b = NULL;
            if (SUCCEEDED(s->lpVtbl->ConvertToContiguousBuffer(s, &b)) && b) {
                BYTE *d = NULL;
                DWORD len = 0;
                if (SUCCEEDED(b->lpVtbl->Lock(b, &d, NULL, &len)) && d) {
                    TrackPush(&gRecSong, (const short *)d, len / 4);
                    b->lpVtbl->Unlock(b);
                }
                b->lpVtbl->Release(b);
            }
            s->lpVtbl->Release(s);
        }
        if (fl & MF_SOURCE_READERF_ENDOFSTREAM) { ok = 1; break; }
        if (fl & MF_SOURCE_READERF_ERROR) break;
        if (gRecSong.n >= REC_MAX_FRAMES) { ok = 1; break; }
    }
done:
    if (mt) mt->lpVtbl->Release(mt);
    rd->lpVtbl->Release(rd);
    if (ok && gRecSong.n) lstrcpynW(gRecDecPath, path, MAX_PATH * 2);
    else { TrackFree(&gRecSong); ok = 0; }
    return ok;
}

/* mix the take (and the song) into a WAV image. useSong 0 = only what was recorded. shiftMs moves the recording later (plus) or earlier (minus). */
typedef struct { float sv, mv; long shift, lag; int useSong; } RecMixCfg;

static void RecMixAt(const RecMixCfg *c, long i, float *l, float *r)
{
    float a = 0.0f, b = 0.0f;
    long k;
    if (c->useSong) {
        k = i - c->lag;
        if (k >= 0 && (size_t)k < gRecSong.n) { a += gRecSong.d[2 * k] * c->sv; b += gRecSong.d[2 * k + 1] * c->sv; }
    }
    k = i - c->shift;
    if (k >= 0 && (size_t)k < gRecMic.n) { a += gRecMic.d[2 * k] * c->mv; b += gRecMic.d[2 * k + 1] * c->mv; }
    if (k >= 0 && (size_t)k < gRecIns.n) { a += gRecIns.d[2 * k] * c->mv; b += gRecIns.d[2 * k + 1] * c->mv; }
    *l = a;
    *r = b;
}

static unsigned char *RecBuildMix(int useSong, float sv, float mv, int shiftMs, size_t *size, size_t *framesOut)
{
    RecMixCfg c;
    size_t len, i;
    float peak = 0.0f, g = 1.0f, l, r;
    unsigned char *img;
    short *o;
    c.useSong = useSong; c.sv = sv; c.mv = mv;
    c.shift = useSong ? (long)((long long)shiftMs * INS_RATE / 1000) : 0;
    c.lag = useSong ? (long)((unsigned long long)gRecLagMs * INS_RATE / 1000) : 0;
    len = gRecMic.n > gRecIns.n ? gRecMic.n : gRecIns.n;
    if (c.shift > 0) len += (size_t)c.shift;
    if (!len) return NULL;
    for (i = 0; i < len; i++) {
        RecMixAt(&c, (long)i, &l, &r);
        if (l < 0) l = -l;
        if (r < 0) r = -r;
        if (l > peak) peak = l;
        if (r > peak) peak = r;
    }
    if (peak > 32000.0f) g = 32000.0f / peak;                  /* only turned down when it would clip, never turned up */
    img = RecWavNew(len, size);
    if (!img) return NULL;
    o = (short *)(img + 44);
    for (i = 0; i < len; i++) {
        RecMixAt(&c, (long)i, &l, &r);
        o[2 * i] = (short)(l * g);
        o[2 * i + 1] = (short)(r * g);
    }
    *framesOut = len;
    return img;
}

/* ---- the Instruments window: sound output, keys and controls */
#define INS_FR 512                      /* frames per buffer: 4 buffers of 11.6 ms, about 46 ms from key to sound */
#define INS_NB 4
enum { IDIN_LIST = 9401, IDIN_VOL, IDIN_HELP, IDIN_CLOSE, IDIN_REC, IDIN_PLAYBACK, IDIN_SAVE };

static HWND hIns, hInsList, hInsVol, hInsHelp, hInsRecBtn;
static HWAVEOUT gInsWo;
static WAVEHDR gInsHdr[INS_NB];
static short gInsBuf[INS_NB][INS_FR * 2];
static HANDLE gInsEvt, gInsThread;
static volatile LONG gInsRun;
static CRITICAL_SECTION gInsCs;
static int gInsCsInit;

/* names shown in the list, and the names the screen reader says (the Tamil letters are written as codes so this file stays plain ASCII) */
static const wchar_t *kInsName[INS_N] = {
    L"Piano", L"Tabla", L"Violin", L"Flute", L"Drum set",
    L"Mridangam (\x0BAE\x0BBF\x0BB0\x0BC1\x0BA4\x0B99\x0BCD\x0B95\x0BAE\x0BCD)"
};
static const wchar_t *kInsSay[INS_N] = { L"Piano", L"Tabla", L"Violin", L"Flute", L"Drum set", L"Mridangam" };
#define INS_FOOT L"\r\n\r\n1 Piano, 2 Tabla, 3 Violin, 4 Flute, 5 Drum set, 6 Mridangam: choose the instrument.\r\nZ lower octave, X higher octave (piano, violin and flute).\r\nVolume: Alt+V.   Close: Esc.\r\nRecord your playing: F9 starts and stops, F8 plays it back, F7 saves it as a WAV file."
static const wchar_t *kInsHelp[INS_N] = {
    L"PIANO\r\nWhite keys: A S D F G H J K L ; are C D E F G A B C D E.\r\nBlack keys: W E T Y U O P are C# D# F# G# A# C# D#.\r\nHold a key and the note rings on; let it go and the damper stops it. Low notes sound on the left, high notes on the right." INS_FOOT,
    L"TABLA\r\nA Dha (Na and Ge together)\r\nS Dhin (Tin and Ge together)\r\nD Na (the rim of the right drum)\r\nF Tin (the rim, ringing)\r\nG Tun (open, ringing)\r\nH Te (a dead, short stroke)\r\nJ Ge (the bass drum, open)\r\nK Ke (the bass drum, a slap)\r\nThe right drum (dayan) is in the right speaker, the left bass drum (bayan) in the left one. The black keys play nothing." INS_FOOT,
    L"VIOLIN\r\nThe same keys as the piano: A S D F G H J K L ; and W E T Y U O P.\r\nHold a key to keep bowing. The vibrato grows after a moment. Let the key go and the note fades out." INS_FOOT,
    L"FLUTE\r\nThe same keys as the piano: A S D F G H J K L ; and W E T Y U O P. The flute starts one octave higher.\r\nHold a key to keep blowing. A soft breath is heard at the start of each note. Let the key go and the note fades out." INS_FOOT,
    L"DRUM SET\r\nA Kick drum\r\nS Snare drum\r\nD Closed hi-hat\r\nF Open hi-hat\r\nG High tom\r\nH Mid tom\r\nJ Floor tom\r\nK Crash cymbal\r\nL Ride cymbal\r\n; Side stick (rim click)\r\nW Hand clap\r\nE Cowbell\r\nT Splash cymbal\r\nThe toms and cymbals are spread from left to right like a real kit. Y U O P play nothing." INS_FOOT,
    L"MRIDANGAM\r\nThe South Indian double-headed drum. The right head is tuned to D, the left head gives the bass.\r\nA Tha (a crisp stroke on the rim)\r\nS Thi (the rim, a bright ring)\r\nD Nam (a soft ring)\r\nF Din (open and resonant)\r\nG Ta (a dead slap)\r\nH Thom (the bass head, the pitch rises)\r\nJ Dheem (the bass head and Din together)\r\nK Chapu (a dead slap on the bass head)\r\nThe right head is in the right speaker and the bass head in the left one. The black keys play nothing." INS_FOOT
};

static DWORD WINAPI InsThread(LPVOID p)
{
    int i;
    (void)p;
    while (gInsRun) {
        WaitForSingleObject(gInsEvt, 100);
        for (i = 0; i < INS_NB && gInsRun; i++) {
            if (gInsHdr[i].dwFlags & WHDR_DONE) {
                EnterCriticalSection(&gInsCs);
                InsRender(gInsBuf[i], INS_FR);
                LeaveCriticalSection(&gInsCs);
                if (gRecOn && gRecInsOn) RecAppend(&gRecIns, gInsBuf[i], INS_FR);      /* what is heard is what is recorded */
                waveOutWrite(gInsWo, &gInsHdr[i], sizeof(WAVEHDR));
            }
        }
    }
    return 0;
}

static void InsAudioStop(void)
{
    int i;
    InterlockedExchange(&gInsRun, 0);
    if (gInsEvt) SetEvent(gInsEvt);
    if (gInsThread) { WaitForSingleObject(gInsThread, 2000); CloseHandle(gInsThread); gInsThread = NULL; }
    if (gInsWo) {
        waveOutReset(gInsWo);
        for (i = 0; i < INS_NB; i++) waveOutUnprepareHeader(gInsWo, &gInsHdr[i], sizeof(WAVEHDR));
        waveOutClose(gInsWo);
        gInsWo = NULL;
    }
    if (gInsEvt) { CloseHandle(gInsEvt); gInsEvt = NULL; }
}

static int InsAudioStart(void)
{
    WAVEFORMATEX wf;
    int i;
    if (!gInsCsInit) { InitializeCriticalSection(&gInsCs); gInsCsInit = 1; }
    InsMute();
    gInsEvt = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (!gInsEvt) return 0;
    memset(&wf, 0, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = INS_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = INS_RATE * 4;
    if (waveOutOpen(&gInsWo, WAVE_MAPPER, &wf, (DWORD_PTR)gInsEvt, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        gInsWo = NULL;
        CloseHandle(gInsEvt);
        gInsEvt = NULL;
        return 0;
    }
    for (i = 0; i < INS_NB; i++) {
        memset(&gInsHdr[i], 0, sizeof(WAVEHDR));
        memset(gInsBuf[i], 0, sizeof(gInsBuf[i]));
        gInsHdr[i].lpData = (LPSTR)gInsBuf[i];
        gInsHdr[i].dwBufferLength = sizeof(gInsBuf[i]);
        waveOutPrepareHeader(gInsWo, &gInsHdr[i], sizeof(WAVEHDR));
        waveOutWrite(gInsWo, &gInsHdr[i], sizeof(WAVEHDR));
    }
    InterlockedExchange(&gInsRun, 1);
    gInsThread = CreateThread(NULL, 0, InsThread, NULL, 0, NULL);
    if (!gInsThread) { InsAudioStop(); return 0; }
    return 1;
}

static void InsSetInst(int i, int speak)
{
    if (i < 0 || i >= INS_N || !hIns) return;
    EnterCriticalSection(&gInsCs);
    InsReleaseAll();
    gInsInst = i;
    LeaveCriticalSection(&gInsCs);
    if ((int)SendMessageW(hInsList, LB_GETCURSEL, 0, 0) != i) SendMessageW(hInsList, LB_SETCURSEL, (WPARAM)i, 0);
    SetWindowTextW(hInsHelp, kInsHelp[i]);
    if (speak) SpeakViaReader(kInsSay[i]);
}

static void InsOctave(int d)
{
    wchar_t t[80];
    if (gInsInst == INS_TABLA || gInsInst == INS_DRUMS || gInsInst == INS_MRIDANGAM) { SpeakViaReader(L"This instrument has no octaves."); return; }
    EnterCriticalSection(&gInsCs);
    gInsOct += d;
    if (gInsOct > 2) gInsOct = 2;
    if (gInsOct < -2) gInsOct = -2;
    InsReleaseAll();
    LeaveCriticalSection(&gInsCs);
    Fmt(t, 80, L"Octave %d", 4 + gInsOct + (gInsInst == INS_FLUTE ? 1 : 0));
    SpeakViaReader(t);
}

/* ---- recording what is played on the instruments: F9 starts and stops, F8 plays it back, F7 saves it as a WAV file */
static void InsRecSetButton(void)
{
    if (hInsRecBtn) SetWindowTextW(hInsRecBtn, gRecOn ? L"Stop &recording (F9)" : L"&Record (F9)");
}

static void InsRecToggle(void)
{
    wchar_t t[220];
    if (gRecOn && gRecKind == 2) { SpeakViaReader(L"The studio recording is running. Stop it first in the Studio recording window."); return; }
    RecInit();
    if (!gRecOn) {
        if (!RecDiscardOk(hIns)) return;
        RecStopPlay();
        RecClearTake();
        gRecKind = 1;
        InterlockedExchange(&gRecFull, 0);
        InterlockedExchange(&gRecInsOn, 1);
        InterlockedExchange(&gRecOn, 1);
        InsRecSetButton();
        SpeakViaReader(L"Recording. Play now. F9 stops.");
    } else {
        unsigned long secs;
        InterlockedExchange(&gRecOn, 0);
        InsRecSetButton();
        secs = (unsigned long)((gRecIns.n + INS_RATE / 2) / INS_RATE);
        if (!gRecIns.n) SpeakViaReader(L"Recording stopped. Nothing was played.");
        else {
            Fmt(t, 220, L"Recording stopped, %lu seconds. F8 plays it back. F7 saves it.%ls", secs,
                gRecFull ? L" The 10 minute limit was reached." : L"");
            SpeakViaReader(t);
        }
    }
}

static void InsRecPlay(void)
{
    unsigned char *img;
    size_t size, fr;
    if (gRecOn) { SpeakViaReader(L"Stop the recording first with F9."); return; }
    if (gRecKind != 1 || !gRecIns.n) { SpeakViaReader(L"There is no instrument recording yet. Press F9 to record."); return; }
    if (RecIsPlaying()) { RecStopPlay(); SpeakViaReader(L"Stopped."); return; }
    img = RecBuildMix(0, 0.0f, 1.0f, 0, &size, &fr);
    if (!img) { SpeakViaReader(L"The recording could not be played."); return; }
    if (!RecPlayImage(img, fr)) { free(img); SpeakViaReader(L"The recording could not be played."); return; }
    SpeakViaReader(L"Playing the recording. F8 again stops it.");
}

static int InsRecSave(void)
{
    wchar_t p[MAX_PATH];
    unsigned char *img;
    size_t size, fr;
    int ok;
    if (gRecOn && gRecKind == 1) InsRecToggle();
    if (gRecKind != 1 || !gRecIns.n) { SpeakViaReader(L"There is no instrument recording yet. Press F9 to record."); return 0; }
    if (!RecAskPath(hIns, L"Instrument recording", p, MAX_PATH)) return 0;
    img = RecBuildMix(0, 0.0f, 1.0f, 0, &size, &fr);
    if (!img) { MessageBoxW(hIns, L"There is not enough memory to save the recording.", APP_NAME, MB_OK | MB_ICONWARNING); return 0; }
    ok = RecWriteFile(p, img, size);
    free(img);
    if (ok) { gRecSaved = 1; SpeakViaReader(L"Recording saved."); }
    else MessageBoxW(hIns, L"The recording could not be saved. Choose another folder.", APP_NAME, MB_OK | MB_ICONWARNING);
    return ok;
}

/* closing the window: stop recording, and offer to save a take that has not been saved */
static void InsRequestClose(HWND h)
{
    if (gRecOn && gRecKind == 1) InsRecToggle();
    RecStopPlay();
    if (gRecKind == 1 && RecHasUnsaved()) {
        int r = MessageBoxW(h, L"Save the instrument recording before closing?\n\nYes: choose where to save it.\nNo: throw the recording away.\nCancel: keep this window open.",
                            APP_NAME, MB_YESNOCANCEL | MB_ICONQUESTION);
        if (r == IDCANCEL) return;
        if (r == IDYES && !InsRecSave()) return;
    }
    DestroyWindow(h);
}

/* notes and instrument keys of the Instruments window. Called from the message loop before the dialog handling, so the
 * letter keys play notes even when the instrument list has the focus. Ctrl+letter and Alt+letter keep their normal use. */
static int InsKey(const MSG *m)
{
    int vk, down, repeat;
    if (!hIns || (m->message != WM_KEYDOWN && m->message != WM_KEYUP)) return 0;
    if (GetAncestor(m->hwnd, GA_ROOT) != hIns) return 0;
    if (GetKeyState(VK_CONTROL) & 0x8000) return 0;
    vk = (int)m->wParam;
    down = (m->message == WM_KEYDOWN);
    repeat = (m->lParam & 0x40000000) != 0;
    if (vk == VK_F9 || vk == VK_F8 || vk == VK_F7) {
        if (down && !repeat) { if (vk == VK_F9) InsRecToggle(); else if (vk == VK_F8) InsRecPlay(); else InsRecSave(); }
        return 1;
    }
    if (InsKeySemi(vk) >= 0) {
        EnterCriticalSection(&gInsCs);
        if (down) { if (!repeat) InsPlayKey(vk); }
        else InsRelease(vk);
        LeaveCriticalSection(&gInsCs);
        return 1;
    }
    if (down && vk >= '1' && vk <= '0' + INS_N) { if (!repeat) InsSetInst(vk - '1', 1); return 1; }
    if (down && (vk == 'Z' || vk == 'X')) { if (!repeat) InsOctave(vk == 'X' ? 1 : -1); return 1; }
    return 0;
}

static LRESULT CALLBACK InsProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDIN_LIST:
            if (HIWORD(wp) == LBN_SELCHANGE) InsSetInst((int)SendMessageW(hInsList, LB_GETCURSEL, 0, 0), 0);
            break;
        case IDIN_REC:      InsRecToggle(); break;
        case IDIN_PLAYBACK: InsRecPlay(); break;
        case IDIN_SAVE:     InsRecSave(); break;
        case IDIN_CLOSE:
        case IDCANCEL:
            InsRequestClose(h);
            break;
        }
        return 0;
    case WM_TIMER:                                              /* the 10 minute limit was reached: stop by itself */
        if (gRecOn && gRecKind == 1 && gRecFull) InsRecToggle();
        return 0;
    case WM_HSCROLL:
        if ((HWND)lp == hInsVol) gInsVol = (float)SendMessageW(hInsVol, TBM_GETPOS, 0, 0) / 100.0f;
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && gInsCsInit) {          /* never leave a note hanging when the window loses the keyboard */
            EnterCriticalSection(&gInsCs);
            InsReleaseAll();
            LeaveCriticalSection(&gInsCs);
        }
        break;
    case WM_CLOSE:
        InsRequestClose(h);
        return 0;
    case WM_DESTROY:
        KillTimer(h, 1);
        if (gRecOn && gRecKind == 1) InterlockedExchange(&gRecOn, 0);
        RecStopPlay();
        if (gRecKind == 1) RecClearTake();
        InsAudioStop();
        hIns = hInsList = hInsVol = hInsHelp = hInsRecBtn = NULL;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void ShowInstruments(void)
{
    RECT r;
    int i;
    wchar_t t[40];
    if (hIns) { SetForegroundWindow(hIns); return; }
    RecInit();
    if (!InsAudioStart()) {
        MessageBoxW(hMain, L"The sound output could not be opened for the instruments.", APP_NAME, MB_OK | MB_ICONWARNING);
        return;
    }
    r.left = 0; r.top = 0; r.right = 560; r.bottom = 610;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    hIns = CreateWindowExW(0, L"BKInsWin", L"Instruments: piano, tabla, violin, flute, drum set and mridangam", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, hMain, NULL, gInst, NULL);
    if (!hIns) { InsAudioStop(); return; }
    /* the label right before a control names it; creation order is the Tab order */
    CreateWindowExW(0, L"STATIC", L"&Instrument (or press 1 to 6):", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 10, 530, 22, hIns, NULL, gInst, NULL);
    hInsList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                               12, 34, 530, 140, hIns, (HMENU)(INT_PTR)IDIN_LIST, gInst, NULL);
    for (i = 0; i < INS_N; i++) {
        Fmt(t, 40, L"%d. %ls", i + 1, kInsName[i]);
        SendMessageW(hInsList, LB_ADDSTRING, 0, (LPARAM)t);
    }
    CreateWindowExW(0, L"STATIC", L"&Volume:", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 182, 530, 22, hIns, NULL, gInst, NULL);
    hInsVol = CreateWindowExW(0, TRACKBAR_CLASSW, L"Volume", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                              12, 204, 530, 28, hIns, (HMENU)(INT_PTR)IDIN_VOL, gInst, NULL);
    SendMessageW(hInsVol, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(hInsVol, TBM_SETLINESIZE, 0, 5);
    SendMessageW(hInsVol, TBM_SETPAGESIZE, 0, 10);
    SendMessageW(hInsVol, TBM_SETPOS, TRUE, (LPARAM)(gInsVol * 100.0f + 0.5f));
    CreateWindowExW(0, L"STATIC", L"Keys for this instrument:", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 12, 242, 530, 22, hIns, NULL, gInst, NULL);
    hInsHelp = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                               12, 266, 530, 220, hIns, (HMENU)(INT_PTR)IDIN_HELP, gInst, NULL);
    hInsRecBtn = CreateWindowExW(0, L"BUTTON", L"&Record (F9)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 12, 496, 170, 32, hIns, (HMENU)(INT_PTR)IDIN_REC, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"Play &back (F8)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 190, 496, 170, 32, hIns, (HMENU)(INT_PTR)IDIN_PLAYBACK, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"&Save recording (F7)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 368, 496, 174, 32, hIns, (HMENU)(INT_PTR)IDIN_SAVE, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"&Close", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 12, 548, 120, 32, hIns, (HMENU)(INT_PTR)IDIN_CLOSE, gInst, NULL);
    EnumChildWindows(hIns, SetFontProc, (LPARAM)gFont);
    SendMessageW(hInsList, LB_SETCURSEL, (WPARAM)gInsInst, 0);
    SetWindowTextW(hInsHelp, kInsHelp[gInsInst]);
    SetTimer(hIns, 1, 1000, NULL);
    SetFocus(hInsList);
}

/* ---- Studio recording window (Audio menu > Studio recording, Ctrl+Shift+R): record your microphone (and the Instruments window)
 * while a song plays in the player, then listen to the mix and save it. */
enum { IDRC_DEV = 9501, IDRC_INS, IDRC_SVOL, IDRC_MVOL, IDRC_TIMING, IDRC_START, IDRC_LISTEN, IDRC_SAVEMIX, IDRC_SAVEVOICE, IDRC_CLOSE, IDRC_INFO };
static HWND hRec, hRecDev, hRecInsChk, hRecSvol, hRecMvol, hRecTiming, hRecStart, hRecInfo;

#define REC_HELP L"HOW IT WORKS\r\n" \
    L"1. Put on headphones, so the microphone does not pick up the song.\r\n" \
    L"2. Press F9 (or Alt+S). The song that is chosen in the main window starts from the beginning, and your microphone is recorded at the same time. Sing or play along. Press F9 again to stop.\r\n" \
    L"3. If the Instruments window is open and the box is ticked, what you play on the instruments is recorded too.\r\n" \
    L"4. Alt+L listens to the mix of the song and your recording. Press it again to stop listening.\r\n" \
    L"5. If your voice sounds early or late, change the timing number and listen again. A number like -100 moves your recording 100 milliseconds earlier, +100 moves it later.\r\n" \
    L"6. Alt+W saves the whole mix as a WAV file. Alt+O saves only your recording, without the song.\r\n" \
    L"\r\nWith no songs in the list, only your microphone is recorded. One recording can be 10 minutes long. Esc closes the window."

static void RecInfo(const wchar_t *status)
{
    static wchar_t buf[2400];
    Fmt(buf, 2400, L"STATUS: %ls\r\n\r\n%ls", status, REC_HELP);
    if (hRecInfo) SetWindowTextW(hRecInfo, buf);
}

static void RecSay(const wchar_t *t) { RecInfo(t); SpeakViaReader(t); }

static void RecUpdateButtons(void)
{
    if (hRecStart) SetWindowTextW(hRecStart, gRecOn ? L"&Stop recording (F9)" : L"&Start recording (F9)");
}

static int RecTimingMs(void)
{
    wchar_t t[32];
    int v;
    GetWindowTextW(hRecTiming, t, 32);
    v = _wtoi(t);
    if (v > 1000) v = 1000;
    if (v < -1000) v = -1000;
    return v;
}

static void RecStudioStart(void)
{
    UINT dev = (UINT)WAVE_MAPPER;
    int sel, idx = -1;
    if (gRecOn) { RecSay(L"The instrument recording is running. Stop it first in the Instruments window."); return; }
    if (!RecDiscardOk(hRec)) return;
    RecInit();
    RecStopPlay();
    sel = (int)SendMessageW(hRecDev, CB_GETCURSEL, 0, 0);
    if (sel > 0) dev = (UINT)(sel - 1);
    RecClearTake();
    gRecKind = 2;
    InterlockedExchange(&gRecFull, 0);
    InterlockedExchange(&gRecInsOn, (hIns && SendMessageW(hRecInsChk, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0);
    gRecSongPath[0] = 0;
    gRecLagMs = 0;
    if (!MicStart(dev)) {
        gRecKind = 0;
        MessageBoxW(hRec, L"The microphone could not be opened. Check that a microphone is connected, that no other program is using it, and that Windows allows microphone access (Settings > Privacy > Microphone).",
                    APP_NAME, MB_OK | MB_ICONWARNING);
        return;
    }
    gRecT0 = GetTickCount();
    InterlockedExchange(&gRecOn, 1);
    if (gN > 0) {
        idx = gCur >= 0 && gCur < gN ? gCur : 0;
        lstrcpynW(gRecSongPath, gPl[idx], MAX_PATH * 2);
        PlayIndex(idx);
        gRecLagMs = GetTickCount() - gRecT0;
    }
    RecUpdateButtons();
    RecSay(idx >= 0 ? L"Recording. The song is playing. F9 stops." : L"Recording the microphone. F9 stops.");
}

static void RecStudioStop(void)
{
    wchar_t t[400];
    unsigned long secs;
    size_t n;
    InterlockedExchange(&gRecOn, 0);
    MicStop();
    if (gRecSongPath[0] && MediaOpen() && gState == ST_PLAY) StopMedia();
    RecUpdateButtons();
    n = gRecMic.n > gRecIns.n ? gRecMic.n : gRecIns.n;
    secs = (unsigned long)((n + INS_RATE / 2) / INS_RATE);
    if (!n) { RecSay(L"Recording stopped. Nothing was recorded."); return; }
    if (gRecMic.n && RecPeak(&gRecMic) < 300)
        Fmt(t, 400, L"Recording stopped, %lu seconds. Almost no sound came from the microphone. Check the microphone in the list, its volume in Windows, and Settings > Privacy > Microphone.", secs);
    else
        Fmt(t, 400, L"Recording stopped, %lu seconds.%ls Alt+L listens to the mix. Alt+W saves it.", secs, gRecFull ? L" The 10 minute limit was reached." : L"");
    RecSay(t);
}

static void RecStudioToggle(void)
{
    if (gRecOn) RecStudioStop(); else RecStudioStart();
}

/* decode the song when it is needed. Sets *useSong; returns 0 if the person chose to cancel */
static int RecPrepareSong(int *useSong)
{
    *useSong = gRecSongPath[0] != 0;
    if (!*useSong) return 1;
    if (gRecDecPath[0] && wcscmp(gRecDecPath, gRecSongPath) == 0 && gRecSong.n) return 1;
    SpeakViaReader(L"Preparing the mix, please wait.");
    SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    if (RecDecodeSong(gRecSongPath)) { SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_ARROW)); return 1; }
    SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_ARROW));
    if (MessageBoxW(hRec, L"The song could not be read for the mix (this kind of file only plays with the VLC engine).\n\nContinue with your recording alone, without the song?",
                    APP_NAME, MB_YESNO | MB_ICONQUESTION) == IDYES) { *useSong = 0; return 1; }
    return 0;
}

static unsigned char *RecStudioMix(int useSong, size_t *size, size_t *fr)
{
    float sv = (float)SendMessageW(hRecSvol, TBM_GETPOS, 0, 0) / 100.0f;
    float mv = (float)SendMessageW(hRecMvol, TBM_GETPOS, 0, 0) / 100.0f;
    return RecBuildMix(useSong, sv, mv, RecTimingMs(), size, fr);
}

static int RecNothingToUse(void)
{
    if (gRecOn) { RecSay(L"Stop the recording first with F9."); return 1; }
    if (gRecKind != 2 || (!gRecMic.n && !gRecIns.n)) { RecSay(L"There is no recording yet. Press F9 to record."); return 1; }
    return 0;
}

static void RecStudioListen(void)
{
    int useSong;
    unsigned char *img;
    size_t size, fr;
    if (RecNothingToUse()) return;
    if (RecIsPlaying()) { RecStopPlay(); RecSay(L"Stopped listening."); return; }
    if (!RecPrepareSong(&useSong)) return;
    img = RecStudioMix(useSong, &size, &fr);
    if (!img) { RecSay(L"The mix could not be made."); return; }
    if (!RecPlayImage(img, fr)) { free(img); RecSay(L"The mix could not be played."); return; }
    RecSay(useSong ? L"Listening to the mix of the song and your recording. Alt+L again stops." : L"Listening to your recording. Alt+L again stops.");
}

/* whole = 1: the mix with the song; whole = 0: only the recording. Returns 1 when a file was saved. */
static int RecStudioSave(int whole)
{
    wchar_t p[MAX_PATH];
    int useSong = 0, ok;
    unsigned char *img;
    size_t size, fr;
    if (RecNothingToUse()) return 0;
    if (whole && !RecPrepareSong(&useSong)) return 0;
    if (!RecAskPath(hRec, whole ? L"Mix" : L"My recording", p, MAX_PATH)) return 0;
    img = RecStudioMix(whole ? useSong : 0, &size, &fr);
    if (!img) { MessageBoxW(hRec, L"There is not enough memory to save the recording.", APP_NAME, MB_OK | MB_ICONWARNING); return 0; }
    ok = RecWriteFile(p, img, size);
    free(img);
    if (ok) { gRecSaved = 1; RecSay(L"Saved."); }
    else MessageBoxW(hRec, L"The file could not be saved. Choose another folder.", APP_NAME, MB_OK | MB_ICONWARNING);
    return ok;
}

static void RecRequestClose(void)
{
    if (gRecOn) RecStudioStop();
    RecStopPlay();
    if (gRecKind == 2 && RecHasUnsaved()) {
        int r = MessageBoxW(hRec, L"Save the recording before closing?\n\nYes: save the whole mix.\nNo: throw the recording away.\nCancel: keep this window open.",
                            APP_NAME, MB_YESNOCANCEL | MB_ICONQUESTION);
        if (r == IDCANCEL) return;
        if (r == IDYES && !RecStudioSave(1)) return;
    }
    DestroyWindow(hRec);
}

/* F9 works from anywhere in the window */
static int RecKey(const MSG *m)
{
    if (!hRec || m->message != WM_KEYDOWN || m->wParam != VK_F9) return 0;
    if (GetAncestor(m->hwnd, GA_ROOT) != hRec) return 0;
    if (!(m->lParam & 0x40000000)) RecStudioToggle();
    return 1;
}

static LRESULT CALLBACK RecProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDRC_START:     RecStudioToggle(); break;
        case IDRC_LISTEN:    RecStudioListen(); break;
        case IDRC_SAVEMIX:   RecStudioSave(1); break;
        case IDRC_SAVEVOICE: RecStudioSave(0); break;
        case IDRC_CLOSE:
        case IDCANCEL:       RecRequestClose(); break;
        }
        return 0;
    case WM_TIMER:                                              /* the 10 minute limit was reached */
        if (gRecOn && gRecKind == 2 && gRecFull) RecStudioStop();
        return 0;
    case WM_CLOSE:
        RecRequestClose();
        return 0;
    case WM_DESTROY:
        KillTimer(h, 1);
        if (gRecOn && gRecKind == 2) { InterlockedExchange(&gRecOn, 0); MicStop(); }
        RecStopPlay();
        if (gRecKind == 2) RecClearTake();
        TrackFree(&gRecSong);
        gRecDecPath[0] = 0;
        hRec = hRecDev = hRecInsChk = hRecSvol = hRecMvol = hRecTiming = hRecStart = hRecInfo = NULL;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void ShowRecStudio(void)
{
    RECT r;
    UINT i, nd;
    if (hRec) { SetForegroundWindow(hRec); return; }
    RecInit();
    r.left = 0; r.top = 0; r.right = 600; r.bottom = 610;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    hRec = CreateWindowExW(0, L"BKRecWin", L"Studio recording: record yourself while the song plays", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, hMain, NULL, gInst, NULL);
    if (!hRec) return;
    /* the label right before a control names it; creation order is the Tab order */
    CreateWindowExW(0, L"STATIC", L"&Microphone:", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 10, 576, 22, hRec, NULL, gInst, NULL);
    hRecDev = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                              12, 34, 576, 200, hRec, (HMENU)(INT_PTR)IDRC_DEV, gInst, NULL);
    SendMessageW(hRecDev, CB_ADDSTRING, 0, (LPARAM)L"Default microphone");
    nd = waveInGetNumDevs();
    for (i = 0; i < nd && i < 16; i++) {
        WAVEINCAPSW caps;
        if (waveInGetDevCapsW(i, &caps, sizeof(caps)) == MMSYSERR_NOERROR) SendMessageW(hRecDev, CB_ADDSTRING, 0, (LPARAM)caps.szPname);
        else SendMessageW(hRecDev, CB_ADDSTRING, 0, (LPARAM)L"Microphone");
    }
    SendMessageW(hRecDev, CB_SETCURSEL, 0, 0);
    hRecInsChk = CreateWindowExW(0, L"BUTTON", L"Also record the &Instruments window (open it first with Ctrl+I)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                 12, 70, 576, 24, hRec, (HMENU)(INT_PTR)IDRC_INS, gInst, NULL);
    SendMessageW(hRecInsChk, BM_SETCHECK, BST_CHECKED, 0);
    CreateWindowExW(0, L"STATIC", L"Song &volume in the mix:", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 104, 576, 22, hRec, NULL, gInst, NULL);
    hRecSvol = CreateWindowExW(0, TRACKBAR_CLASSW, L"Song volume", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                               12, 126, 576, 28, hRec, (HMENU)(INT_PTR)IDRC_SVOL, gInst, NULL);
    SendMessageW(hRecSvol, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(hRecSvol, TBM_SETLINESIZE, 0, 5);
    SendMessageW(hRecSvol, TBM_SETPAGESIZE, 0, 10);
    SendMessageW(hRecSvol, TBM_SETPOS, TRUE, 70);
    CreateWindowExW(0, L"STATIC", L"My &recording volume in the mix:", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 164, 576, 22, hRec, NULL, gInst, NULL);
    hRecMvol = CreateWindowExW(0, TRACKBAR_CLASSW, L"My recording volume", WS_CHILD | WS_VISIBLE | TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                               12, 186, 576, 28, hRec, (HMENU)(INT_PTR)IDRC_MVOL, gInst, NULL);
    SendMessageW(hRecMvol, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(hRecMvol, TBM_SETLINESIZE, 0, 5);
    SendMessageW(hRecMvol, TBM_SETPAGESIZE, 0, 10);
    SendMessageW(hRecMvol, TBM_SETPOS, TRUE, 100);
    CreateWindowExW(0, L"STATIC", L"&Timing of my recording in milliseconds (minus is earlier, plus is later):", WS_CHILD | WS_VISIBLE | SS_LEFT, 12, 224, 576, 22, hRec, NULL, gInst, NULL);
    hRecTiming = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                                 12, 248, 120, 26, hRec, (HMENU)(INT_PTR)IDRC_TIMING, gInst, NULL);
    hRecStart = CreateWindowExW(0, L"BUTTON", L"&Start recording (F9)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 12, 288, 200, 32, hRec, (HMENU)(INT_PTR)IDRC_START, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"&Listen (again to stop)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 220, 288, 200, 32, hRec, (HMENU)(INT_PTR)IDRC_LISTEN, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"Save the &whole mix...", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 12, 328, 200, 32, hRec, (HMENU)(INT_PTR)IDRC_SAVEMIX, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"Save my recording &only...", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 220, 328, 200, 32, hRec, (HMENU)(INT_PTR)IDRC_SAVEVOICE, gInst, NULL);
    CreateWindowExW(0, L"BUTTON", L"&Close", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON, 428, 328, 160, 32, hRec, (HMENU)(INT_PTR)IDRC_CLOSE, gInst, NULL);
    CreateWindowExW(0, L"STATIC", L"Status and instructions:", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX, 12, 370, 576, 22, hRec, NULL, gInst, NULL);
    hRecInfo = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                               12, 394, 576, 204, hRec, (HMENU)(INT_PTR)IDRC_INFO, gInst, NULL);
    EnumChildWindows(hRec, SetFontProc, (LPARAM)gFont);
    RecInfo(L"ready. Press F9 to start recording.");
    SetTimer(hRec, 1, 1000, NULL);
    SetFocus(hRecStart);
}

/* ---- menu commands */
static void VlcCommand(int id)
{
    wchar_t t[160];
    if (id >= IDM_SPEED && id < IDM_SPEED + 9) { SetRateIdx(id - IDM_SPEED); return; }
    if (id >= IDM_ASPECT && id < IDM_ASPECT + 9) {
        gAspIdx = id - IDM_ASPECT; VlcApplyAspect();
        Fmt(t, 160, L"Aspect ratio %ls", kAspName[gAspIdx]); VTell(t); return;
    }
    if (id >= IDM_CROP && id < IDM_CROP + 9) {
        gCropIdx = id - IDM_CROP; VlcApplyCrop();
        Fmt(t, 160, L"Crop %ls", kCropName[gCropIdx]); VTell(t); return;
    }
    if (id >= IDM_ZOOM && id < IDM_ZOOM + 5) {
        gZoomIdx = id - IDM_ZOOM; VlcApplyZoom();
        Fmt(t, 160, L"Zoom %ls", kZoomName[gZoomIdx]); VTell(t); return;
    }
    if (id >= IDM_DEINT && id < IDM_DEINT + 10) {
        gDeintIdx = id - IDM_DEINT; VlcApplyDeint();
        Fmt(t, 160, L"Deinterlace %ls", kDeintName[gDeintIdx]); VTell(t); return;
    }
    if (id >= IDM_ROT && id < IDM_ROT + 8) {
        gRotIdx = id - IDM_ROT;
        if (gVlc) VlcReopen();
        Fmt(t, 160, L"%ls", kRotName[gRotIdx]); VTell(t); return;
    }
    if (id >= IDM_SPU && id < IDM_SPU + 40) {
        if (gVlc && id - IDM_SPU < gSpuN) {
            V.v_set_spu(gVlcMp, gSpuId[id - IDM_SPU]);
            VTell(gSpuId[id - IDM_SPU] == -1 ? L"Subtitles off" : L"Subtitle track changed");
        }
        return;
    }
    if (id >= IDM_ATRK && id < IDM_ATRK + 28) {
        if (gVlc && id - IDM_ATRK < gAudN && V.a_set_track) {
            wchar_t t[260], nm[160];
            int ids[40], cur, n, i;
            static wchar_t names[40][160];
            V.a_set_track(gVlcMp, gAudId[id - IDM_ATRK]);
            n = VlcAudioList(ids, names, &cur);
            nm[0] = 0;
            for (i = 0; i < n; i++) if (ids[i] == gAudId[id - IDM_ATRK]) { wcscpy(nm, names[i]); break; }
            Fmt(t, 260, L"Audio track: %ls", nm[0] ? nm : L"changed");
            VTell(t);
        }
        return;
    }
    switch (id) {
    case IDM_ANEXT: VlcAudioStep(1); break;
    case IDM_APREV: VlcAudioStep(-1); break;
    case IDM_ADJ: ShowVideoTools(); break;
    case IDM_SNAP: VlcSnapshot(); break;
    case IDM_FRAME: VlcFrameStep(); break;
    case IDM_ABLOOP: AbLoopStep(); break;
    case IDM_CHNEXT: VlcChapter(1); break;
    case IDM_CHPREV: VlcChapter(-1); break;
    case IDM_AUDEARLY: ChangeAudDelay(-50); break;
    case IDM_AUDLATE: ChangeAudDelay(50); break;
    case IDM_SUBEARLY: ChangeSubDelay(-50); break;
    case IDM_SUBLATE: ChangeSubDelay(50); break;
    case IDM_ASPNEXT: gAspIdx = (gAspIdx + 1) % 9; VlcApplyAspect(); Fmt(t, 160, L"Aspect ratio %ls", kAspName[gAspIdx]); VTell(t); break;
    case IDM_NETCLIP: PlayClipboardUrl(); break;
    case IDM_HWDEC:
        gHwdec = !gHwdec;
        VlcSaveSettings();
        if (gVlcInst && !gVlcMp) { V.inst_release(gVlcInst); gVlcInst = NULL; }
        else if (gVlc) { VlcClose(); V.inst_release(gVlcInst); gVlcInst = NULL; if (gCur >= 0) VlcStart(gCur, -1); }
        VTell(gHwdec ? L"Hardware decoding on" : L"Hardware decoding off");
        break;
    case IDM_RESUME:
        gResume = !gResume;
        VlcSaveSettings();
        VTell(gResume ? L"Continue where you stopped: on" : L"Continue where you stopped: off");
        break;
    case IDM_ONTOP:
        gOnTop = !gOnTop;
        ApplyOnTop();
        VTell(gOnTop ? L"Always on top: on" : L"Always on top: off");
        break;
    }
}

static HMENU MkRadio(const wchar_t *const *names, int n, int base)
{
    HMENU m = CreatePopupMenu();
    int i;
    for (i = 0; i < n; i++) AppendMenuW(m, MF_STRING, (UINT_PTR)(base + i), names[i]);
    return m;
}

/* check marks of the video menus; called when any menu opens */
static void VlcMenuRefresh(HMENU hm)
{
    if (GetMenuState(hm, IDM_SPEED, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_SPEED, IDM_SPEED + 8, (UINT)(IDM_SPEED + VlcSpeedIdx()), MF_BYCOMMAND);
    if (GetMenuState(hm, IDM_ASPECT, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_ASPECT, IDM_ASPECT + 8, (UINT)(IDM_ASPECT + gAspIdx), MF_BYCOMMAND);
    if (GetMenuState(hm, IDM_CROP, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_CROP, IDM_CROP + 8, (UINT)(IDM_CROP + gCropIdx), MF_BYCOMMAND);
    if (GetMenuState(hm, IDM_ZOOM, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_ZOOM, IDM_ZOOM + 4, (UINT)(IDM_ZOOM + gZoomIdx), MF_BYCOMMAND);
    if (GetMenuState(hm, IDM_DEINT, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_DEINT, IDM_DEINT + 9, (UINT)(IDM_DEINT + gDeintIdx), MF_BYCOMMAND);
    if (GetMenuState(hm, IDM_ROT, MF_BYCOMMAND) != (UINT)-1) CheckMenuRadioItem(hm, IDM_ROT, IDM_ROT + 7, (UINT)(IDM_ROT + gRotIdx), MF_BYCOMMAND);
    CheckMenuItem(hm, IDM_HWDEC, MF_BYCOMMAND | (gHwdec ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, IDM_RESUME, MF_BYCOMMAND | (gResume ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, IDM_ONTOP, MF_BYCOMMAND | (gOnTop ? MF_CHECKED : MF_UNCHECKED));
    /* Only the track pop-ups themselves are refilled.  GetMenuState(MF_BYCOMMAND) also looks inside sub menus, so testing by
     * command made the whole Video menu (and the Applications key menu) look like the audio track list and emptied it. */
    if (GetMenuItemCount(hm) > 0 && GetMenuItemID(hm, 0) == (UINT)IDM_SPU) VlcFillSpuMenu(hm);
    if (GetMenuItemCount(hm) > 0 && GetMenuItemID(hm, 0) == (UINT)IDM_ATRK) VlcFillAudMenu(hm);
}

/* ------------------------------------------------------------- playback */
static int MediaOpen(void) { return gEng || gPlayer != NULL || gVlc; }
static DWORD PosMs(void) { return gVlc ? VlcPos() : gEng ? EnginePos() : GetPosMs(); }

static void CloseMedia(int updateMode)
{
    VlcClose();
    gAbA = gAbB = -1;
    EngineClose();
    if (hVideo) SubClear();
    if (gPlayer) {
        gPlayer->lpVtbl->Shutdown(gPlayer);
        gPlayer->lpVtbl->Release(gPlayer);
        gPlayer = NULL;
    }
    gHasVideo = 0;
    gState = ST_STOP;
    gLen = 0;
    gLastShown = 0xFFFFFFFF;
    SendMessageW(hPos, TBM_SETPOS, TRUE, 0);
    EnableWindow(hPos, FALSE);
    SetWindowTextW(hTime, L"0:00 / 0:00");
    if (hVideo) InvalidateRect(hVideo, NULL, TRUE);
    if (updateMode) UpdateMode();
}

static void ReportFail(const wchar_t *path, HRESULT hr)
{
    wchar_t why[400], s[1200];
    HrText(hr, why, 400);
    Fmt(s, 1200, L"Cannot play %ls: %ls", FileName(path), why);
    SetStatus(s);
    Fmt(s, 1200, L"Windows could not play this file:\n\n%ls\n\nReason: %ls\n\n"
        L"The file type may need a codec that this Windows PC does not have.\n"
        L"Open the Video menu and choose Video codecs to check which codecs are installed.%ls", FileName(path), why,
        VlcLoad() ? L"" : L"\n\nFor many more formats (MKV, HEVC, FLV and others) install the VLC engine: run MAKE_APP.bat again, it downloads it, "
                          L"or put a VLC folder named vlc next to BKPlayer.exe.");
    MessageBoxW(hMain, s, APP_NAME, MB_OK | MB_ICONWARNING);
}


static void PlayIndex(int i)
{
    HRESULT hr;
    int hasVideo = 0;
    if (i < 0 || i >= gN) return;
    CloseMedia(0);
    gCur = i;
    SendMessageW(hList, LB_SETCURSEL, (WPARAM)i, 0);
    SubAutoLoad(gPl[i]);

    /* 0. the VLC engine: video of every kind, and formats Windows does not know */
    gVfxOff = 0;
    if (!gNoVlc && VlcWanted(gPl[i]) && VlcStart(i, -1)) return;
    gNoVlc = 0;

    /* 1. our own audio engine (the equaliser works here) */
    if (EngineOpen(gPl[i], &hasVideo)) {
        gEng = 1;
        gLen = gEngLen;
        gState = ST_PLAY; YtPauseForPlayer();
        SendMessageW(hPos, TBM_SETRANGEMIN, FALSE, 0);
        SendMessageW(hPos, TBM_SETRANGEMAX, TRUE, (LPARAM)(gLen / 1000));
        SendMessageW(hPos, TBM_SETPOS, TRUE, 0);
        EnableWindow(hPos, TRUE);
        gLastShown = 0xFFFFFFFF;
        ShowTime(0);
        ApplyVolume();
        if (hasVideo) {            /* the picture comes from a silent video player */
            hr = MFPCreateMediaPlayer(gPl[i], FALSE, 0, &gCb, hVideo, &gPlayer);
            if (FAILED(hr) || !gPlayer) {
                gPlayer = NULL;
            } else {
                gPlayer->lpVtbl->SetMute(gPlayer, TRUE);
                gWaitVideo = 1;
                gWaitStart = GetTickCount();
                gHasVideo = 1;         /* we already know it is a video: hide the buttons right away */
                UpdateMode();
            }
        }
        if (!gWaitVideo) EngineResume();
        UpdateUi();
        return;
    }

    /* 2. fallback: the plain Windows player (no equaliser for this file) */
    hr = MFPCreateMediaPlayer(gPl[i], TRUE, 0, &gCb, hVideo, &gPlayer);
    if (FAILED(hr) || !gPlayer) {
        gPlayer = NULL;
        UpdateMode();
        ReportFail(gPl[i], hr);
        return;
    }
    gState = ST_PLAY; YtPauseForPlayer();
    ApplyVolume();
    UpdateUi();
}

static void TogglePlay(void)
{
    if (!MediaOpen()) {
        if (gN) PlayIndex(gCur >= 0 ? gCur : 0);
        return;
    }
    if (gWaitVideo) return;
    if (gState == ST_PLAY) {
        if (gVlc) VlcPause();
        if (gEng) EnginePause();
        if (gPlayer) gPlayer->lpVtbl->Pause(gPlayer);
        gState = ST_PAUSE;
    } else {
        if (gPlayer) gPlayer->lpVtbl->Play(gPlayer);
        if (gVlc) VlcResume();
        if (gEng) EngineResume();
        gState = ST_PLAY; YtPauseForPlayer();
    }
    UpdateUi();
}

static void StopMedia(void)
{
    if (!MediaOpen() || gWaitVideo) return;
    if (gVlc) { VlcPause(); VlcSeek(0); }
    if (gEng) { EnginePause(); EngineSeek(0); }
    if (gPlayer) {
        gPlayer->lpVtbl->Stop(gPlayer);
        SetPosMs(0);
    }
    gState = ST_STOP;
    SendMessageW(hPos, TBM_SETPOS, TRUE, 0);
    gLastShown = 0xFFFFFFFF;
    ShowTime(0);
    UpdateUi();
}

static void SeekTo(DWORD ms)
{
    if (!MediaOpen()) return;
    if (gLen && ms > gLen) ms = gLen;
    if (gVlc) VlcSeek(ms);
    if (gEng) EngineSeek(ms);
    if (gPlayer) SetPosMs(ms);
    SendMessageW(hPos, TBM_SETPOS, TRUE, (LPARAM)(ms / 1000));
    gLastShown = 0xFFFFFFFF;
    ShowTime(ms);
}

static void SeekRel(long deltaMs)
{
    long p;
    if (!MediaOpen()) return;
    p = (long)PosMs() + deltaMs;
    if (p < 0) p = 0;
    SeekTo((DWORD)p);
}

/* dir = +1 next, -1 previous. automatic = 1 when a track ended by itself. */
static int PickNext(int dir, int automatic)
{
    int n;
    if (!gN) return -1;
    if (SendMessageW(hShuffle, BM_GETCHECK, 0, 0) == BST_CHECKED && gN > 1) {
        do { n = rand() % gN; } while (n == gCur);
        return n;
    }
    n = gCur + dir;
    if (n >= gN) {
        if (automatic && SendMessageW(hRepeat, BM_GETCHECK, 0, 0) != BST_CHECKED)
            return -1;
        return 0;
    }
    if (n < 0) return gN - 1;
    return n;
}

static void OnTrackEnd(void)
{
    int n = PickNext(1, 1);
    if (n < 0) {
        StopMedia();
    } else {
        PlayIndex(n);
    }
}

static void OnMfEvent(MfMsg *m)
{
    if (m->pl != gPlayer || !gPlayer) return;

    if (m->type == MFP_EVENT_TYPE_ERROR ||
        ((m->type == MFP_EVENT_TYPE_MEDIAITEM_CREATED ||
          m->type == MFP_EVENT_TYPE_MEDIAITEM_SET) && FAILED(m->hr))) {
        if (gEng) {
            /* the picture failed but the sound (with equaliser) goes on */
            gPlayer->lpVtbl->Shutdown(gPlayer);
            gPlayer->lpVtbl->Release(gPlayer);
            gPlayer = NULL;
            gHasVideo = 0;
            if (gWaitVideo) { gWaitVideo = 0; EngineResume(); }
            UpdateMode();
            UpdateUi();
            SetStatus(L"The picture could not be shown, only the sound plays. The video codec may be missing. Open Video, Video codecs.");
            SpeakViaReader(L"The picture could not be shown. The video codec may be missing. Open the Video menu, then Video codecs.");
        } else {
            wchar_t path[1024];
            path[0] = 0;
            if (gCur >= 0 && gCur < gN) Fmt(path, 1024, L"%ls", gPl[gCur]);
            CloseMedia(1);
            ReportFail(path, m->hr);
            UpdateUi();
        }
        return;
    }

    switch (m->type) {
    case MFP_EVENT_TYPE_MEDIAITEM_SET: {
        IMFPMediaItem *item = NULL;
        BOOL hv = FALSE, sel = FALSE;
        if (SUCCEEDED(gPlayer->lpVtbl->GetMediaItem(gPlayer, &item)) && item) {
            item->lpVtbl->HasVideo(item, &hv, &sel);
            item->lpVtbl->Release(item);
        }
        if (!gEng) gHasVideo = (hv && sel) ? 1 : 0;   /* with our engine the video flag is already set */
        if (!gEng) {
            gLen = GetLenMs();
            SendMessageW(hPos, TBM_SETRANGEMIN, FALSE, 0);
            SendMessageW(hPos, TBM_SETRANGEMAX, TRUE, (LPARAM)(gLen / 1000));
            SendMessageW(hPos, TBM_SETPOS, TRUE, 0);
            EnableWindow(hPos, TRUE);
            gLastShown = 0xFFFFFFFF;
            ShowTime(0);
        }
        ApplyVolume();
        UpdateMode();
        ApplyVideo();
        InvalidateRect(hVideo, NULL, TRUE);
        if (gEng && gWaitVideo) {          /* picture ready: start picture and sound together */
            gWaitVideo = 0;
            gPlayer->lpVtbl->Play(gPlayer);
            EngineResume();
        }
        break;
    }
    case MFP_EVENT_TYPE_PLAYBACK_ENDED:
        if (!gEng) OnTrackEnd();           /* with our engine, the sound decides when a track ends */
        break;
    default:
        break;
    }
}

/* ------------------------------------------------------------- playlist */
static void AddFile(const wchar_t *path)
{
    if (gN >= gCap) {
        int nc = gCap ? gCap * 2 : 64;
        wchar_t **np = (wchar_t **)realloc(gPl, (size_t)nc * sizeof(wchar_t *));
        if (!np) return;
        gPl = np;
        gCap = nc;
    }
    gPl[gN] = _wcsdup(path);
    if (!gPl[gN]) return;
    SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)FileName(path));
    gN++;
}

static void AddFolder(const wchar_t *dir)
{
    wchar_t pat[1024];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    Fmt(pat, 1024, L"%ls\\*", dir);
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        wchar_t full[1024];
        if (fd.cFileName[0] == L'.' &&
            (fd.cFileName[1] == 0 || (fd.cFileName[1] == L'.' && fd.cFileName[2] == 0)))
            continue;
        Fmt(full, 1024, L"%ls\\%ls", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) AddFolder(full);
        else if (HasMediaExt(fd.cFileName)) AddFile(full);
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

/* explicit file or folder from drop / command line */
static void AddPath(const wchar_t *p)
{
    DWORD a = GetFileAttributesW(p);
    if (a == INVALID_FILE_ATTRIBUTES) return;
    if (a & FILE_ATTRIBUTE_DIRECTORY) AddFolder(p);
    else AddFile(p);
}

static void AfterAdd(int before)
{
    if (gN > before && !MediaOpen()) PlayIndex(before);
    else UpdateUi();
}

static void DoOpenFiles(void)
{
    static wchar_t buf[65536];
    OPENFILENAMEW ofn;
    int before = gN;

    memset(&ofn, 0, sizeof(ofn));
    buf[0] = 0;
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMain;
    ofn.lpstrFilter =
        L"Media files\0*.mp3;*.wav;*.wma;*.m4a;*.aac;*.flac;*.ogg;*.opus;*.mid;*.midi;"
        L"*.mp4;*.m4v;*.avi;*.wmv;*.mkv;*.mov;*.mpg;*.mpeg;*.3gp;*.webm;*.flv;*.ts;*.m2ts;*.mts;*.vob;*.ogv;*.divx;*.asf;*.rm;*.rmvb;*.f4v;*.wtv;*.mxf;*.mka;*.ape;*.wv;*.ac3;*.dts;*.tta;*.amr;*.mpc;*.dsf\0"
        L"All files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = 65536;
    ofn.lpstrTitle = L"Open audio or video files";
    ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST |
                OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;

    if (!GetOpenFileNameW(&ofn)) return;
    {
        wchar_t *p = buf;
        size_t l = wcslen(p);
        if (p[l + 1] == 0) {
            AddFile(p);                       /* single file: full path */
        } else {                              /* folder, then names */
            wchar_t full[1024];
            const wchar_t *dir = p;
            p += l + 1;
            while (*p) {
                Fmt(full, 1024, L"%ls\\%ls", dir, p);
                AddFile(full);
                p += wcslen(p) + 1;
            }
        }
    }
    AfterAdd(before);
}

static void DoAddFolder(void)
{
    BROWSEINFOW bi;
    LPITEMIDLIST pidl;
    int before = gN;

    memset(&bi, 0, sizeof(bi));
    bi.hwndOwner = hMain;
    bi.lpszTitle = L"Choose a folder with music or videos";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return;
    {
        wchar_t p[MAX_PATH];
        if (SHGetPathFromIDListW(pidl, p)) AddFolder(p);
    }
    CoTaskMemFree(pidl);
    AfterAdd(before);
}

static void RemoveSelected(void)
{
    int s = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
    if (s < 0 || s >= gN) return;
    free(gPl[s]);
    memmove(&gPl[s], &gPl[s + 1], (size_t)(gN - s - 1) * sizeof(wchar_t *));
    gN--;
    SendMessageW(hList, LB_DELETESTRING, (WPARAM)s, 0);
    if (s == gCur) { CloseMedia(1); gCur = -1; }
    else if (s < gCur) gCur--;
    if (gN) SendMessageW(hList, LB_SETCURSEL, (WPARAM)(s < gN ? s : gN - 1), 0);
    UpdateUi();
}

static void ClearAll(void)
{
    int i;
    CloseMedia(1);
    for (i = 0; i < gN; i++) free(gPl[i]);
    gN = 0;
    gCur = -1;
    SendMessageW(hList, LB_RESETCONTENT, 0, 0);
    UpdateUi();
}

/* --------------------------------------------------------------- layout */
static void Mv(HWND h, int x, int y, int w, int hh)
{
    if (w < 1) w = 1;
    if (hh < 1) hh = 1;
    MoveWindow(h, x, y, w, hh, TRUE);
}

/* show or hide everything of the audio window (song list, buttons, sliders, status), like the video does:
   every command stays available from the menus and the keys */
static void AudioCtlApply(void)
{
    HWND a[] = { hOpen, hFolder, hRemove, hClear, hShuffle, hRepeat, hTutBtn, hUpdBtn, hList, hStatus,
                 hPrev, hPlay, hStop, hNext, hEqBtn, hSubBtn,
                 hPosLbl, hPos, hTime, hVolLbl, hVol, hVolTxt };
    size_t i;
    HWND f = GetFocus();
    for (i = 0; i < sizeof(a) / sizeof(a[0]); i++) {
        if (!a[i]) continue;
        if (gAudioCtl) {
            EnableWindow(a[i], a[i] == hPos ? (MediaOpen() ? TRUE : FALSE) : TRUE);
            ShowWindow(a[i], SW_SHOW);
        } else {
            if (f == a[i] && hMain) { SetFocus(hMain); f = hMain; }      /* never leave the focus on a hidden control */
            ShowWindow(a[i], SW_HIDE);
            EnableWindow(a[i], FALSE);
        }
    }
}

static void Layout(void)
{
    RECT rc;
    int W, H, m = 8, x, y, listH, vy, vh, statY, posY, volY, btnY, tw, subH;

    GetClientRect(hMain, &rc);
    W = rc.right;
    H = rc.bottom;

    subH = SubWant() ? 76 : 0;      /* strip for the subtitle line */
    if (gVideoUi) {                 /* video only: it fills the whole window (above the subtitle strip) */
        MoveWindow(hVideo, 0, 0, W, (H - subH) > 1 ? (H - subH) : 1, TRUE);
        if (subH) { MoveWindow(hSubText, 0, H - subH, W, subH, TRUE); ShowWindow(hSubText, SW_SHOW); }
        else ShowWindow(hSubText, SW_HIDE);
        ApplyVideo();
        return;
    }

    AudioCtlApply();
    x = m; y = m;
    Mv(hOpen,    x, y, 110, 28); x += 116;
    Mv(hFolder,  x, y, 100, 28); x += 106;
    Mv(hRemove,  x, y,  90, 28); x += 96;
    Mv(hClear,   x, y,  80, 28); x += 86;
    Mv(hShuffle, x, y,  90, 28); x += 96;
    Mv(hRepeat,  x, y, 110, 28); x += 116;
    Mv(hTutBtn,  x, y,  80, 28); x += 86;
    Mv(hUpdBtn,  x, y, 112, 28);

    btnY  = H - m - 32;
    volY  = btnY - 4 - 26;
    posY  = volY - 4 - 26;
    statY = posY - 4 - 22;
    if (!gAudioCtl) statY = H - m - 22;      /* controls hidden: the status line takes the bottom */

    listH = H / 4;
    if (listH < 80) listH = 80;
    if (listH > 200) listH = 200;
    Mv(hList, m, 44, W - 2 * m, listH);

    vy = 44 + listH + m;
    vh = statY - m - vy;
    if (vh < 1) vh = 1;
    if (subH && vh > subH + 40) vh -= subH; else subH = 0;
    Mv(hVideo, m, vy, W - 2 * m, vh);
    if (subH) { Mv(hSubText, m, vy + vh, W - 2 * m, subH); ShowWindow(hSubText, SW_SHOW); }
    else ShowWindow(hSubText, SW_HIDE);

    Mv(hStatus, m, statY, W - 2 * m, 22);

    tw = W - 2 * m - 76 - 120;
    if (!gAudioCtl) { ApplyVideo(); return; }
    Mv(hPosLbl, m, posY + 4, 70, 20);
    Mv(hPos,    m + 76, posY, tw, 26);
    Mv(hTime,   W - m - 116, posY + 4, 116, 20);

    Mv(hVolLbl, m, volY + 4, 70, 20);
    Mv(hVol,    m + 76, volY, tw, 26);
    Mv(hVolTxt, W - m - 116, volY + 4, 116, 20);

    x = m;
    Mv(hPrev, x, btnY, 110, 32); x += 118;
    Mv(hPlay, x, btnY, 110, 32); x += 118;
    Mv(hStop, x, btnY, 110, 32); x += 118;
    Mv(hNext, x, btnY, 110, 32); x += 118;
    Mv(hEqBtn, x, btnY, 130, 32); x += 138;
    Mv(hSubBtn, x, btnY, 110, 32);

    ApplyVideo();
}

static HWND Mk(DWORD ex, const wchar_t *cls, const wchar_t *txt, DWORD style, int id)
{
    return CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | style,
                           0, 0, 10, 10, hMain, (HMENU)(INT_PTR)id, gInst, NULL);
}

static BOOL CALLBACK SetFontProc(HWND h, LPARAM lp)
{
    SendMessageW(h, WM_SETFONT, (WPARAM)lp, TRUE);
    return TRUE;
}

/* the black panel where video is drawn */
static LRESULT CALLBACK VideoProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        if (gVlc) { }
        else if (gPlayer && gHasVideo) gPlayer->lpVtbl->UpdateVideo(gPlayer);
        else FillRect(dc, &ps.rcPaint, (HBRUSH)GetStockObject(BLACK_BRUSH));
        EndPaint(h, &ps);
        return 0;
    }
    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(h, &rc);
        FillRect((HDC)wp, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));
        return 1;
    }
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN:
        SetFocus(GetParent(h));          /* keys go to the player, not to the picture */
        return 0;
    case WM_LBUTTONDBLCLK:
        SendMessageW(GetParent(h), WM_COMMAND, ID_FULL, 0);
        return 0;
    case WM_RBUTTONUP:
        SendMessageW(GetParent(h), WM_COMMAND, ID_MENU, 0);
        return 0;
    case WM_SIZE:
        if (gPlayer && gHasVideo) gPlayer->lpVtbl->UpdateVideo(gPlayer);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static void CreateControls(void)
{
    const DWORD TAB = WS_TABSTOP;
    NONCLIENTMETRICSW ncm;

    /* creation order = Tab order; a label right before its slider names it */
    hOpen    = Mk(0, L"BUTTON", L"&Open files", BS_PUSHBUTTON | TAB, IDC_OPEN);
    hFolder  = Mk(0, L"BUTTON", L"Add &folder", BS_PUSHBUTTON | TAB, IDC_FOLDER);
    hRemove  = Mk(0, L"BUTTON", L"&Remove", BS_PUSHBUTTON | TAB, IDC_REMOVE);
    hClear   = Mk(0, L"BUTTON", L"&Clear", BS_PUSHBUTTON | TAB, IDC_CLEAR);
    hShuffle = Mk(0, L"BUTTON", L"S&huffle", BS_AUTOCHECKBOX | TAB, IDC_SHUFFLE);
    hRepeat  = Mk(0, L"BUTTON", L"Rep&eat all", BS_AUTOCHECKBOX | TAB, IDC_REPEAT);
    hTutBtn  = Mk(0, L"BUTTON", L"Tutor&ial", BS_PUSHBUTTON | TAB, ID_TUTORIAL);       /* same commands as Help > Show tutorial */
    hUpdBtn  = Mk(0, L"BUTTON", L"Chec&k updates", BS_PUSHBUTTON | TAB, ID_UPDATE);    /* and Help > Check for updates */
    hList    = Mk(WS_EX_CLIENTEDGE, L"LISTBOX", L"Playlist",
                  LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | TAB, IDC_LIST);
    hVideo   = Mk(0, L"BKVideoPanel", L"", WS_CLIPCHILDREN, IDC_VIDEO);
    hStatus  = Mk(0, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, IDC_STATUS);
    hSubText = Mk(0, L"STATIC", L"", SS_CENTER | SS_NOPREFIX, IDC_SUBTEXT);
    hPrev    = Mk(0, L"BUTTON", L"Pre&vious", BS_PUSHBUTTON | TAB, IDC_PREV);
    hPlay    = Mk(0, L"BUTTON", L"&Play", BS_PUSHBUTTON | TAB, IDC_PLAY);
    hStop    = Mk(0, L"BUTTON", L"&Stop", BS_PUSHBUTTON | TAB, IDC_STOP);
    hNext    = Mk(0, L"BUTTON", L"&Next", BS_PUSHBUTTON | TAB, IDC_NEXT);
    hEqBtn   = Mk(0, L"BUTTON", L"Soun&d Studio", BS_PUSHBUTTON | TAB, IDC_EQ);
    hSubBtn  = Mk(0, L"BUTTON", L"Su&btitles", BS_PUSHBUTTON | TAB, IDC_SUB);
    hPosLbl  = Mk(0, L"STATIC", L"Posi&tion:", SS_LEFT, IDC_POSLBL);
    hPos     = Mk(0, TRACKBAR_CLASSW, L"Position", TBS_HORZ | TBS_NOTICKS | TAB, IDC_POS);
    hTime    = Mk(0, L"STATIC", L"0:00 / 0:00", SS_RIGHT | SS_NOPREFIX, IDC_TIME);
    hVolLbl  = Mk(0, L"STATIC", L"Vol&ume:", SS_LEFT, IDC_VOLLBL);
    hVol     = Mk(0, TRACKBAR_CLASSW, L"Volume", TBS_HORZ | TBS_NOTICKS | TAB, IDC_VOL);
    hVolTxt  = Mk(0, L"STATIC", L"80%", SS_RIGHT | SS_NOPREFIX, IDC_VOLTXT);

    SendMessageW(hPos, TBM_SETRANGE, TRUE, MAKELONG(0, 0));
    SendMessageW(hPos, TBM_SETLINESIZE, 0, 5);
    SendMessageW(hPos, TBM_SETPAGESIZE, 0, 30);
    EnableWindow(hPos, FALSE);

    SendMessageW(hVol, TBM_SETRANGE, TRUE, MAKELONG(0, 100));
    SendMessageW(hVol, TBM_SETLINESIZE, 0, 5);
    SendMessageW(hVol, TBM_SETPAGESIZE, 0, 10);

    memset(&ncm, 0, sizeof(ncm));
    ncm.cbSize = sizeof(ncm);
    if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0))
        gFont = CreateFontIndirectW(&ncm.lfMessageFont);
    if (!gFont) gFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    EnumChildWindows(hMain, SetFontProc, (LPARAM)gFont);
    gSubFont = CreateFontW(-28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                           CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (gSubFont) SendMessageW(hSubText, WM_SETFONT, (WPARAM)gSubFont, TRUE);
    ShowWindow(hSubText, SW_HIDE);

    ApplyVolume();
    UpdateUi();
}


/* ===================================== SOUND STUDIO WINDOW (Equaliser + Reverb) + SETTINGS */
enum { IDS_EFFECT = 300, IDE_ON = 301, IDE_PRESETLBL, IDE_PRESET, IDE_RESET, IDE_CLOSE, IDR_ON, IDR_RESET,
       IDC_ECON = 370, IDC_ECPRELBL, IDC_ECPRE, IDC_ECRESET, IDC_SWON, IDC_SWRESET,
       IDC_FXON = 380, IDC_FXSEL, IDC_FXRESET, IDC_SXON, IDC_SXMODE, IDC_SXRESET,
       IDC_GPBASE = 500 };

static HWND hEq, hStEffect;                               /* hEq = the Sound Studio window */
static HWND hEqOn, hEqPreset, hEqLbl[11], hEqTb[11];       /* row 0 = preamp, 1..10 = bands */
static HWND hRvOn, hRvLbl[5], hRvTb[5];
static HWND hEcOn, hEcPre, hEcLbl[5], hEcTb[5];
static HWND hSwOn, hSwLbl[3], hSwTb[3];
static HWND hFxOn, hFxSel, hFxLbl[2], hFxTb[2];
static HWND hSxOn, hSxMode, hSxLbl[3], hSxTb[3];
static HWND hGpOn[6], hGpOn2[6], hGpCb[6], hGpLbl[6][4], hGpTb[6][4], gGpGrp[6][30];
static int  gGpGrpN[6];
static HWND gEqGrp[40], gRvGrp[20], gEcGrp[20], gSwGrp[20], gFxGrp[20], gSxGrp[20];
static int  gEqGrpN, gRvGrpN, gEcGrpN, gSwGrpN, gFxGrpN, gSxGrpN, gStPage;

static const wchar_t *kRvName[5] = { L"Room size", L"Room width", L"Wet", L"Dry", L"Damp" };
static const int kRvMax[5] = { 110, 100, 100, 100, 100 };

static int *RvPtr(int i)
{
    switch (i) {
    case 0: return &gRvSize;
    case 1: return &gRvWidth;
    case 2: return &gRvWet;
    case 3: return &gRvDry;
    default: return &gRvDamp;
    }
}

/* echo: delay ms, feedback %, echo level, original level, surround spread */
static const wchar_t *kEcName[5] = { L"Delay (ms)", L"Feedback", L"Echo level", L"Original level", L"Surround spread" };
static const int kEcMin[5] = { 10, 0, 0, 0, 0 };
static const int kEcMax[5] = { 1000, 90, 100, 100, 100 };
static const wchar_t *kEcPreName[7] = { L"Custom", L"Slapback", L"Small room", L"Large hall", L"Canyon",
                                        L"Surround ping-pong", L"Wide surround echo" };
static const int kEcPre[7][5] = { {0,0,0,0,0}, {90,15,40,100,0}, {160,30,35,100,20}, {380,45,45,100,40},
                                  {700,60,50,100,50}, {300,50,55,100,100}, {450,55,50,100,80} };

static int *EcPtr(int i)
{
    switch (i) {
    case 0: return &gEcDelay;
    case 1: return &gEcFb;
    case 2: return &gEcWet;
    case 3: return &gEcDry;
    default: return &gEcSpread;
    }
}

/* subwoofer: crossover (Hz), level, punch */
static const wchar_t *kSwName[3] = { L"Crossover (Hz)", L"Level", L"Punch" };
static const int kSwMin[3] = { 40, 0, 0 };
static const int kSwMax[3] = { 200, 100, 100 };

static int *SwPtr(int i)
{
    switch (i) {
    case 0: return &gSwFreq;
    case 1: return &gSwLevel;
    default: return &gSwPunch;
    }
}

/* special effects */
static const wchar_t *kFxName[FX_N] = { L"Chorus", L"Flanger", L"Vibrato", L"Tremolo", L"8D rotating sound",
                                        L"Telephone", L"Old radio", L"Underwater", L"Robot voice", L"Forest ambience" };
static const wchar_t *kFxSlName[2] = { L"Amount", L"Speed" };
static const int kFxMin[2] = { 0, 1 };
static const int kFxMax[2] = { 100, 20 };

static int *FxPtr(int i)
{
    return i == 0 ? &gFxAmount : &gFxSpeed;
}

/* stereo options */
static const wchar_t *kSxModeName[SX_MODES] = { L"Normal stereo", L"Mono (same sound in both ears)",
    L"Swap left and right", L"Left channel in both ears", L"Right channel in both ears",
    L"Karaoke (reduce the voice in the centre)" };
static const wchar_t *kSxSlName[3] = { L"Stereo width", L"Balance", L"Headphone crossfeed" };
static const int kSxMax[3] = { 200, 200, 100 };

static int *SxPtr(int i)
{
    switch (i) {
    case 0: return &gSxWidth;
    case 1: return &gSxBal;
    default: return &gSxCross;
    }
}

/* more effects: one generic page each (Virtualizer 3D, Bass boost, Amplifier, Speaker delay, Surround, Sound mastering) */
#define GP_N 6
typedef struct {
    const wchar_t *title, *onLabel, *on2Label, *note, *comboLabel;
    int *on, *on2;
    int ncombo;
    const wchar_t *combo[6];
    int *comboVal;
    const int (*pre)[4];                         /* optional: combo item n (above 0) sets the sliders to pre[n] */
    int nsl;
    const wchar_t *slName[4];
    int slMin[4], slMax[4], slLine[4], slPage[4];
    int *slVal[4];
    void (*rebuild)(void);
    void (*defaults)(void);
} GpPage;

static const GpPage kGp[GP_N] = {
    { L"Virtualizer 3D", L"Virtualizer 3&D on", NULL,
      L"Makes the sound wider and more around you (3D). The bass stays in the centre, so the sound does not go inside your head. Best on headphones.",
      NULL, &gVtOn, NULL, 0, { NULL }, NULL, NULL,
      1, { L"Strength", NULL, NULL, NULL }, { 0, 0, 0, 0 }, { 100, 0, 0, 0 }, { 1, 1, 1, 1 }, { 10, 10, 10, 10 },
      { &gVtStr, NULL, NULL, NULL }, VtRebuild, VtDefaults },
    { L"Bass boost", L"Bass boost &on", NULL,
      L"Adds more bass. Level is how much (up to 15 dB). Frequency is the highest bass frequency that is lifted.",
      NULL, &gBbOn, NULL, 0, { NULL }, NULL, NULL,
      2, { L"Level", L"Frequency (Hz)", NULL, NULL }, { 0, 40, 0, 0 }, { 100, 200, 0, 0 }, { 1, 5, 1, 1 }, { 10, 20, 10, 10 },
      { &gBbLevel, &gBbFreq, NULL, NULL }, BbRebuild, BbDefaults },
    { L"Amplifier", L"Amplifier &on", L"&Protect from crackling (safe limiter)",
      L"Makes everything louder. Gain is in dB: 6 dB is about twice as loud. The safe limiter rounds off the loudest parts so they do not crackle.",
      NULL, &gAmOn, &gAmLim, 0, { NULL }, NULL, NULL,
      1, { L"Gain (dB)", NULL, NULL, NULL }, { 0, 0, 0, 0 }, { 20, 0, 0, 0 }, { 1, 1, 1, 1 }, { 5, 5, 5, 5 },
      { &gAmGain, NULL, NULL, NULL }, AmRebuild, AmDefaults },
    { L"Speaker delay", L"Speaker delay &on", L"&Swap sides automatically",
      L"The left speaker plays first and the right speaker plays after the delay. With swap on, the delayed side changes by itself every interval, without any gap. Best on headphones.",
      NULL, &gSdOn, &gSdAuto, 0, { NULL }, NULL, NULL,
      2, { L"Delay (ms)", L"Swap every (ms)", NULL, NULL }, { 0, 100, 0, 0 }, { 500, 10000, 0, 0 }, { 1, 100, 1, 1 }, { 10, 1000, 10, 10 },
      { &gSdDelay, &gSdEvery, NULL, NULL }, SdRebuild, SdDefaults },
    { L"Surround 5.1, 7.1, 9.1 (atmosphere)", L"Surround &on", NULL,
      L"Spreads the sound over virtual speakers all around you and mixes it down for two ears, so it works on headphones and on normal speakers. 7.1 adds rear speakers, 9.1 adds front wide and height speakers. Atmosphere adds a room feel.",
      L"&Layout:", &gSrOn, NULL, 3, { L"5.1 surround", L"7.1 surround", L"9.1 surround", NULL, NULL, NULL }, &gSrMode, NULL,
      4, { L"Surround amount", L"Atmosphere", L"Centre level", L"Bass (LFE)" }, { 0, 0, 0, 0 }, { 100, 100, 100, 100 },
      { 1, 1, 1, 1 }, { 10, 10, 10, 10 }, { &gSrAmount, &gSrAtmos, &gSrCentre, &gSrBass }, SrRebuild, SrDefaults },
    { L"Sound mastering", L"Sound mastering &on", NULL,
      L"Makes the sound fuller and more even, like a finished record. Compression evens out loud and quiet parts. Warmth lifts the bass, Clarity lifts the treble, Loudness makes it louder with a safe limiter.",
      L"&Style:", &gMsOn, NULL, 5, { L"Custom", L"Balanced", L"Warm", L"Bright and clear", L"Loud", NULL }, &gMsStyle, kMsPre,
      4, { L"Compression", L"Warmth (bass)", L"Clarity (treble)", L"Loudness" }, { 0, 0, 0, 0 }, { 100, 100, 100, 100 },
      { 1, 1, 1, 1 }, { 10, 10, 10, 10 }, { &gMsComp, &gMsWarm, &gMsClar, &gMsLoud }, MsRebuild, MsDefaults }
};

static void GpDefaultsAll(void)
{
    int g;
    for (g = 0; g < GP_N; g++) kGp[g].defaults();
}

static void IniPath(wchar_t *out, size_t n)
{
    wchar_t d[MAX_PATH];
    out[0] = 0;
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, d))) {
        Fmt(out, n, L"%ls\\BKPlayer", d);
        CreateDirectoryW(out, NULL);
        Fmt(out, n, L"%ls\\BKPlayer\\settings.ini", d);
    }
}

static void IniInt(const wchar_t *sec, const wchar_t *key, int v, const wchar_t *ini)
{
    wchar_t val[24];
    Fmt(val, 24, L"%d", v);
    WritePrivateProfileStringW(sec, key, val, ini);
}

static void EqSave(void)
{
    wchar_t ini[MAX_PATH + 40], key[16];
    int k;
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    IniInt(L"eq", L"on", gEqOn, ini);
    IniInt(L"eq", L"preset", gEqPreset, ini);
    IniInt(L"eq", L"pre", (int)floor(gEqPre * 10.0 + 0.5), ini);
    for (k = 0; k < EQ_BANDS; k++) {
        Fmt(key, 16, L"b%d", k);
        IniInt(L"eq", key, (int)floor(gEqGain[k] * 10.0 + 0.5), ini);
    }
    IniInt(L"vlcrv", L"on", gRvOn, ini);
    IniInt(L"vlcrv", L"size", gRvSize, ini);
    IniInt(L"vlcrv", L"width", gRvWidth, ini);
    IniInt(L"vlcrv", L"wet", gRvWet, ini);
    IniInt(L"vlcrv", L"dry", gRvDry, ini);
    IniInt(L"vlcrv", L"damp", gRvDamp, ini);
    IniInt(L"echo", L"on", gEcOn, ini);
    IniInt(L"echo", L"delay", gEcDelay, ini);
    IniInt(L"echo", L"feedback", gEcFb, ini);
    IniInt(L"echo", L"wet", gEcWet, ini);
    IniInt(L"echo", L"dry", gEcDry, ini);
    IniInt(L"echo", L"spread", gEcSpread, ini);
    IniInt(L"sub", L"on", gSwOn, ini);
    IniInt(L"sub", L"freq", gSwFreq, ini);
    IniInt(L"sub", L"level", gSwLevel, ini);
    IniInt(L"sub", L"punch", gSwPunch, ini);
    IniInt(L"fx", L"on", gFxOn, ini);
    IniInt(L"fx", L"type", gFxType, ini);
    IniInt(L"fx", L"amount", gFxAmount, ini);
    IniInt(L"fx", L"speed", gFxSpeed, ini);
    IniInt(L"stereo", L"on", gSxOn, ini);
    IniInt(L"stereo", L"mode", gSxMode, ini);
    IniInt(L"stereo", L"width", gSxWidth, ini);
    IniInt(L"stereo", L"balance", gSxBal, ini);
    IniInt(L"stereo", L"crossfeed", gSxCross, ini);
    {
        int g, i;
        wchar_t k[32];
        for (g = 0; g < GP_N; g++) {
            Fmt(k, 32, L"on%d", g);
            IniInt(L"more", k, *kGp[g].on, ini);
            if (kGp[g].on2) { Fmt(k, 32, L"on2_%d", g); IniInt(L"more", k, *kGp[g].on2, ini); }
            if (kGp[g].ncombo) { Fmt(k, 32, L"c%d", g); IniInt(L"more", k, *kGp[g].comboVal, ini); }
            for (i = 0; i < kGp[g].nsl; i++) { Fmt(k, 32, L"v%d_%d", g, i); IniInt(L"more", k, *kGp[g].slVal[i], ini); }
        }
    }
}

static void EqLoadPreset(int idx)             /* idx 1..36 */
{
    int k;
    if (idx < 1 || idx > EQ_PRESETS_N) return;
    for (k = 0; k < EQ_BANDS; k++) gEqGain[k] = kPresetLevel[idx - 1][k] / 10.0;
    gEqPre = kPresetPre[idx - 1] / 10.0;
    gEqPreset = idx;
    gEqOn = 1;
}

static void RvDefaults(void)
{
    gRvSize = 85; gRvWidth = 100; gRvWet = 40; gRvDry = 50; gRvDamp = 50;      /* VLC defaults */
}

static void EcDefaults(void)
{
    gEcDelay = 300; gEcFb = 40; gEcWet = 40; gEcDry = 100; gEcSpread = 60;
}

static void SwDefaults(void)
{
    gSwFreq = 80; gSwLevel = 50; gSwPunch = 30;
}

static void FxDefaults(void)
{
    gFxType = 0; gFxAmount = 70; gFxSpeed = 6;
}

static void SxDefaults(void)
{
    gSxMode = 0; gSxWidth = 100; gSxBal = 100; gSxCross = 0;
}

static void EqLoad(void)
{
    wchar_t ini[MAX_PATH + 40], key[16];
    int k;
    EqLoadPreset(1);                          /* Flat */
    RvDefaults();
    EcDefaults();
    SwDefaults();
    FxDefaults();
    SxDefaults();
    GpDefaultsAll();
    RvInit();
    IniPath(ini, MAX_PATH + 40);
    if (ini[0] && GetFileAttributesW(ini) != INVALID_FILE_ATTRIBUTES) {
        gEqOn = (int)GetPrivateProfileIntW(L"eq", L"on", 1, ini) ? 1 : 0;
        gEqPreset = (int)GetPrivateProfileIntW(L"eq", L"preset", 1, ini);
        if (gEqPreset < 0 || gEqPreset > EQ_PRESETS_N) gEqPreset = 0;
        gEqPre = (int)GetPrivateProfileIntW(L"eq", L"pre", 0, ini) / 10.0;
        for (k = 0; k < EQ_BANDS; k++) {
            Fmt(key, 16, L"b%d", k);
            gEqGain[k] = (int)GetPrivateProfileIntW(L"eq", key, 0, ini) / 10.0;
        }
        gRvOn    = (int)GetPrivateProfileIntW(L"vlcrv", L"on", 0, ini) ? 1 : 0;
        gRvSize  = (int)GetPrivateProfileIntW(L"vlcrv", L"size", 85, ini);
        gRvWidth = (int)GetPrivateProfileIntW(L"vlcrv", L"width", 100, ini);
        gRvWet   = (int)GetPrivateProfileIntW(L"vlcrv", L"wet", 40, ini);
        gRvDry   = (int)GetPrivateProfileIntW(L"vlcrv", L"dry", 50, ini);
        gRvDamp  = (int)GetPrivateProfileIntW(L"vlcrv", L"damp", 50, ini);
        gEcOn     = (int)GetPrivateProfileIntW(L"echo", L"on", 0, ini) ? 1 : 0;
        gEcDelay  = (int)GetPrivateProfileIntW(L"echo", L"delay", 300, ini);
        gEcFb     = (int)GetPrivateProfileIntW(L"echo", L"feedback", 40, ini);
        gEcWet    = (int)GetPrivateProfileIntW(L"echo", L"wet", 40, ini);
        gEcDry    = (int)GetPrivateProfileIntW(L"echo", L"dry", 100, ini);
        gEcSpread = (int)GetPrivateProfileIntW(L"echo", L"spread", 60, ini);
        gSwOn    = (int)GetPrivateProfileIntW(L"sub", L"on", 0, ini) ? 1 : 0;
        gSwFreq  = (int)GetPrivateProfileIntW(L"sub", L"freq", 80, ini);
        gSwLevel = (int)GetPrivateProfileIntW(L"sub", L"level", 50, ini);
        gSwPunch = (int)GetPrivateProfileIntW(L"sub", L"punch", 30, ini);
        gFxOn     = (int)GetPrivateProfileIntW(L"fx", L"on", 0, ini) ? 1 : 0;
        gFxType   = (int)GetPrivateProfileIntW(L"fx", L"type", 0, ini);
        gFxAmount = (int)GetPrivateProfileIntW(L"fx", L"amount", 70, ini);
        gFxSpeed  = (int)GetPrivateProfileIntW(L"fx", L"speed", 6, ini);
        gSxOn     = (int)GetPrivateProfileIntW(L"stereo", L"on", 0, ini) ? 1 : 0;
        gSxMode   = (int)GetPrivateProfileIntW(L"stereo", L"mode", 0, ini);
        gSxWidth  = (int)GetPrivateProfileIntW(L"stereo", L"width", 100, ini);
        gSxBal    = (int)GetPrivateProfileIntW(L"stereo", L"balance", 100, ini);
        gSxCross  = (int)GetPrivateProfileIntW(L"stereo", L"crossfeed", 0, ini);
        {
            int g, i;
            wchar_t k[32];
            for (g = 0; g < GP_N; g++) {
                Fmt(k, 32, L"on%d", g);
                *kGp[g].on = (int)GetPrivateProfileIntW(L"more", k, 0, ini) ? 1 : 0;
                if (kGp[g].on2) {
                    Fmt(k, 32, L"on2_%d", g);
                    *kGp[g].on2 = (int)GetPrivateProfileIntW(L"more", k, (UINT)*kGp[g].on2, ini) ? 1 : 0;
                }
                if (kGp[g].ncombo) {
                    Fmt(k, 32, L"c%d", g);
                    *kGp[g].comboVal = RvClamp((int)GetPrivateProfileIntW(L"more", k, (UINT)*kGp[g].comboVal, ini), 0, kGp[g].ncombo - 1);
                }
                for (i = 0; i < kGp[g].nsl; i++) {
                    Fmt(k, 32, L"v%d_%d", g, i);
                    *kGp[g].slVal[i] = (int)GetPrivateProfileIntW(L"more", k, (UINT)*kGp[g].slVal[i], ini);
                }
            }
        }
    }
    for (k = 0; k < EQ_BANDS; k++) {
        if (gEqGain[k] > 20) gEqGain[k] = 20;
        if (gEqGain[k] < -20) gEqGain[k] = -20;
    }
    if (gEqPre > 20) gEqPre = 20;
    if (gEqPre < -20) gEqPre = -20;
    EqRebuild();
    RvRebuild();
    EcRebuild();
    SwRebuild();
    FxRebuild();
    SxRebuild();
    GpRebuildAll();
}

static double EqVal(int row) { return row == 0 ? gEqPre : gEqGain[row - 1]; }

static void EqSetVal(int row, double v)
{
    if (v > 20) v = 20;
    if (v < -20) v = -20;
    if (row == 0) gEqPre = v; else gEqGain[row - 1] = v;
}

static void EqLabel(int row)
{
    wchar_t t[64];
    Fmt(t, 64, L"%ls: %+.1f dB", row == 0 ? L"&Preamp" : kEqName[row - 1], EqVal(row));
    SetWindowTextW(hEqLbl[row], t);
}

static void RvLabel(int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kRvName[i], *RvPtr(i));
    SetWindowTextW(hRvLbl[i], t);
}

static void EcLabel(int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kEcName[i], *EcPtr(i));
    SetWindowTextW(hEcLbl[i], t);
}

static void SwLabel(int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kSwName[i], *SwPtr(i));
    SetWindowTextW(hSwLbl[i], t);
}

static int EcMatchPreset(void)       /* which preset the sliders match, 0 = custom */
{
    int p, i;
    for (p = 1; p < 7; p++) {
        for (i = 0; i < 5; i++) if (*EcPtr(i) != kEcPre[p][i]) break;
        if (i == 5) return p;
    }
    return 0;
}

static void EqSyncUi(void)
{
    int r;
    SendMessageW(hEqOn, BM_SETCHECK, gEqOn ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hEqPreset, CB_SETCURSEL, (WPARAM)gEqPreset, 0);
    for (r = 0; r < 11; r++) {
        SendMessageW(hEqTb[r], TBM_SETPOS, TRUE, (LPARAM)(long)floor(EqVal(r) + 0.5));
        EqLabel(r);
    }
}

static void RvSyncUi(void)
{
    int i;
    SendMessageW(hRvOn, BM_SETCHECK, gRvOn ? BST_CHECKED : BST_UNCHECKED, 0);
    for (i = 0; i < 5; i++) {
        SendMessageW(hRvTb[i], TBM_SETPOS, TRUE, (LPARAM)*RvPtr(i));
        RvLabel(i);
    }
}

static void EcSyncUi(void)
{
    int i;
    SendMessageW(hEcOn, BM_SETCHECK, gEcOn ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hEcPre, CB_SETCURSEL, (WPARAM)EcMatchPreset(), 0);
    for (i = 0; i < 5; i++) {
        SendMessageW(hEcTb[i], TBM_SETPOS, TRUE, (LPARAM)*EcPtr(i));
        EcLabel(i);
    }
}

static void SwSyncUi(void)
{
    int i;
    SendMessageW(hSwOn, BM_SETCHECK, gSwOn ? BST_CHECKED : BST_UNCHECKED, 0);
    for (i = 0; i < 3; i++) {
        SendMessageW(hSwTb[i], TBM_SETPOS, TRUE, (LPARAM)*SwPtr(i));
        SwLabel(i);
    }
}

static void FxLabel(int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kFxSlName[i], *FxPtr(i));
    SetWindowTextW(hFxLbl[i], t);
}

static void SxLabel(int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kSxSlName[i], i == 1 ? *SxPtr(i) - 100 : *SxPtr(i));   /* balance: -100 left ... 100 right */
    SetWindowTextW(hSxLbl[i], t);
}

static void FxSyncUi(void)
{
    int i;
    SendMessageW(hFxOn, BM_SETCHECK, gFxOn ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hFxSel, CB_SETCURSEL, (WPARAM)gFxType, 0);
    for (i = 0; i < 2; i++) {
        SendMessageW(hFxTb[i], TBM_SETPOS, TRUE, (LPARAM)*FxPtr(i));
        FxLabel(i);
    }
}

static void SxSyncUi(void)
{
    int i;
    SendMessageW(hSxOn, BM_SETCHECK, gSxOn ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hSxMode, CB_SETCURSEL, (WPARAM)gSxMode, 0);
    for (i = 0; i < 3; i++) {
        SendMessageW(hSxTb[i], TBM_SETPOS, TRUE, (LPARAM)*SxPtr(i));
        SxLabel(i);
    }
}

static void GpLabel(int g, int i)
{
    wchar_t t[80];
    Fmt(t, 80, L"%ls: %d", kGp[g].slName[i], *kGp[g].slVal[i]);
    SetWindowTextW(hGpLbl[g][i], t);
}

static void GpSyncUi(int g)
{
    int i;
    SendMessageW(hGpOn[g], BM_SETCHECK, *kGp[g].on ? BST_CHECKED : BST_UNCHECKED, 0);
    if (kGp[g].on2) SendMessageW(hGpOn2[g], BM_SETCHECK, *kGp[g].on2 ? BST_CHECKED : BST_UNCHECKED, 0);
    if (kGp[g].ncombo) SendMessageW(hGpCb[g], CB_SETCURSEL, (WPARAM)*kGp[g].comboVal, 0);
    for (i = 0; i < kGp[g].nsl; i++) {
        SendMessageW(hGpTb[g][i], TBM_SETPOS, TRUE, (LPARAM)*kGp[g].slVal[i]);
        GpLabel(g, i);
    }
}

static void GpScroll(HWND tb)
{
    int g, i;
    for (g = 0; g < GP_N; g++)
        for (i = 0; i < kGp[g].nsl; i++)
            if (tb == hGpTb[g][i]) {
                *kGp[g].slVal[i] = (int)SendMessageW(hGpTb[g][i], TBM_GETPOS, 0, 0);
                GpLabel(g, i);
                if (!*kGp[g].on) {                 /* moving a slider switches the effect on */
                    *kGp[g].on = 1;
                    SendMessageW(hGpOn[g], BM_SETCHECK, BST_CHECKED, 0);
                }
                if (kGp[g].pre) {                  /* the style is now custom */
                    *kGp[g].comboVal = 0;
                    SendMessageW(hGpCb[g], CB_SETCURSEL, 0, 0);
                }
                kGp[g].rebuild();
            }
}

static void GpCommand(int id, int note)
{
    int n = id - IDC_GPBASE, g, i, sel;
    if (n >= 0 && n < GP_N) {                       /* effect on / off */
        g = n;
        *kGp[g].on = (SendMessageW(hGpOn[g], BM_GETCHECK, 0, 0) == BST_CHECKED);
        kGp[g].rebuild();
    } else if (n >= 10 && n < 10 + GP_N) {          /* second switch of the page */
        g = n - 10;
        if (kGp[g].on2) {
            *kGp[g].on2 = (SendMessageW(hGpOn2[g], BM_GETCHECK, 0, 0) == BST_CHECKED);
            kGp[g].rebuild();
        }
    } else if (n >= 30 && n < 30 + GP_N) {          /* layout / style list */
        g = n - 30;
        if (note == CBN_SELCHANGE && kGp[g].ncombo) {
            sel = (int)SendMessageW(hGpCb[g], CB_GETCURSEL, 0, 0);
            if (sel >= 0 && sel < kGp[g].ncombo) {
                *kGp[g].comboVal = sel;
                if (kGp[g].pre && sel > 0)
                    for (i = 0; i < kGp[g].nsl; i++) *kGp[g].slVal[i] = kGp[g].pre[sel][i];
                *kGp[g].on = 1;                    /* choosing from the list turns the effect on */
                GpSyncUi(g);
                kGp[g].rebuild();
            }
        }
    } else if (n >= 20 && n < 20 + GP_N) {          /* reset */
        g = n - 20;
        kGp[g].defaults();
        GpSyncUi(g);
        kGp[g].rebuild();
    }
}

static void StudioPage(int pg)
{
    int i;
    gStPage = (pg < 0 || pg > 5 + GP_N) ? 0 : pg;
    for (i = 0; i < gEqGrpN; i++) ShowWindow(gEqGrp[i], gStPage == 0 ? SW_SHOW : SW_HIDE);
    for (i = 0; i < gRvGrpN; i++) ShowWindow(gRvGrp[i], gStPage == 1 ? SW_SHOW : SW_HIDE);
    for (i = 0; i < gEcGrpN; i++) ShowWindow(gEcGrp[i], gStPage == 2 ? SW_SHOW : SW_HIDE);
    for (i = 0; i < gSwGrpN; i++) ShowWindow(gSwGrp[i], gStPage == 3 ? SW_SHOW : SW_HIDE);
    for (i = 0; i < gFxGrpN; i++) ShowWindow(gFxGrp[i], gStPage == 4 ? SW_SHOW : SW_HIDE);
    for (i = 0; i < gSxGrpN; i++) ShowWindow(gSxGrp[i], gStPage == 5 ? SW_SHOW : SW_HIDE);
    {
        int g;
        for (g = 0; g < GP_N; g++)
            for (i = 0; i < gGpGrpN[g]; i++) ShowWindow(gGpGrp[g][i], gStPage == 6 + g ? SW_SHOW : SW_HIDE);
    }
    SendMessageW(hStEffect, CB_SETCURSEL, (WPARAM)gStPage, 0);
}

static LRESULT CALLBACK EqProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_HSCROLL: {
        int r;
        for (r = 0; r < 11; r++)
            if ((HWND)lp == hEqTb[r]) {
                EqSetVal(r, (double)(int)SendMessageW(hEqTb[r], TBM_GETPOS, 0, 0));
                EqLabel(r);
                gEqPreset = 0;
                SendMessageW(hEqPreset, CB_SETCURSEL, 0, 0);
                EqRebuild();
            }
        for (r = 0; r < 5; r++)
            if ((HWND)lp == hRvTb[r]) {
                *RvPtr(r) = (int)SendMessageW(hRvTb[r], TBM_GETPOS, 0, 0);
                RvLabel(r);
                if (!gRvOn) {                      /* moving a slider switches the reverb on */
                    gRvOn = 1;
                    SendMessageW(hRvOn, BM_SETCHECK, BST_CHECKED, 0);
                }
                RvRebuild();
            }
        for (r = 0; r < 5; r++)
            if ((HWND)lp == hEcTb[r]) {
                *EcPtr(r) = (int)SendMessageW(hEcTb[r], TBM_GETPOS, 0, 0);
                EcLabel(r);
                if (!gEcOn) {                      /* moving a slider switches the echo on */
                    gEcOn = 1;
                    SendMessageW(hEcOn, BM_SETCHECK, BST_CHECKED, 0);
                }
                SendMessageW(hEcPre, CB_SETCURSEL, (WPARAM)EcMatchPreset(), 0);
                EcRebuild();
            }
        for (r = 0; r < 3; r++)
            if ((HWND)lp == hSwTb[r]) {
                *SwPtr(r) = (int)SendMessageW(hSwTb[r], TBM_GETPOS, 0, 0);
                SwLabel(r);
                if (!gSwOn) {                      /* moving a slider switches the subwoofer on */
                    gSwOn = 1;
                    SendMessageW(hSwOn, BM_SETCHECK, BST_CHECKED, 0);
                }
                SwRebuild();
            }
        for (r = 0; r < 2; r++)
            if ((HWND)lp == hFxTb[r]) {
                *FxPtr(r) = (int)SendMessageW(hFxTb[r], TBM_GETPOS, 0, 0);
                FxLabel(r);
                if (!gFxOn) {                      /* moving a slider switches the effect on */
                    gFxOn = 1;
                    SendMessageW(hFxOn, BM_SETCHECK, BST_CHECKED, 0);
                }
                FxRebuild();
            }
        for (r = 0; r < 3; r++)
            if ((HWND)lp == hSxTb[r]) {
                *SxPtr(r) = (int)SendMessageW(hSxTb[r], TBM_GETPOS, 0, 0);
                SxLabel(r);
                if (!gSxOn) {                      /* moving a slider switches the stereo options on */
                    gSxOn = 1;
                    SendMessageW(hSxOn, BM_SETCHECK, BST_CHECKED, 0);
                }
                SxRebuild();
            }
        GpScroll((HWND)lp);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(wp) >= IDC_GPBASE && LOWORD(wp) < IDC_GPBASE + 70) { GpCommand(LOWORD(wp), HIWORD(wp)); return 0; }
        switch (LOWORD(wp)) {
        case IDS_EFFECT:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                StudioPage((int)SendMessageW(hStEffect, CB_GETCURSEL, 0, 0));
            }
            break;
        case IDE_ON:
            gEqOn = (SendMessageW(hEqOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            EqRebuild();
            break;
        case IDE_PRESET:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int s = (int)SendMessageW(hEqPreset, CB_GETCURSEL, 0, 0);
                if (s > 0) { EqLoadPreset(s); EqSyncUi(); EqRebuild(); }
            }
            break;
        case IDE_RESET:
            EqLoadPreset(1);
            EqSyncUi();
            EqRebuild();
            break;
        case IDR_ON:
            gRvOn = (SendMessageW(hRvOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            RvRebuild();
            break;
        case IDR_RESET:
            RvDefaults();
            RvSyncUi();
            RvRebuild();
            break;
        case IDC_ECON:
            gEcOn = (SendMessageW(hEcOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            EcRebuild();
            break;
        case IDC_ECPRE:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int s = (int)SendMessageW(hEcPre, CB_GETCURSEL, 0, 0), i;
                if (s > 0 && s < 7) {
                    for (i = 0; i < 5; i++) *EcPtr(i) = kEcPre[s][i];
                    gEcOn = 1;
                    EcSyncUi();
                    EcRebuild();
                }
            }
            break;
        case IDC_ECRESET:
            EcDefaults();
            EcSyncUi();
            EcRebuild();
            break;
        case IDC_SWON:
            gSwOn = (SendMessageW(hSwOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            SwRebuild();
            break;
        case IDC_SWRESET:
            SwDefaults();
            SwSyncUi();
            SwRebuild();
            break;
        case IDC_FXON:
            gFxOn = (SendMessageW(hFxOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            FxRebuild();
            break;
        case IDC_FXSEL:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int t = (int)SendMessageW(hFxSel, CB_GETCURSEL, 0, 0);
                if (t >= 0 && t < FX_N) {
                    gFxType = t;
                    gFxOn = 1;                     /* choosing an effect turns it on */
                    SendMessageW(hFxOn, BM_SETCHECK, BST_CHECKED, 0);
                    FxClear2();
                    FxRebuild();
                }
            }
            break;
        case IDC_FXRESET:
            FxDefaults();
            FxSyncUi();
            FxRebuild();
            break;
        case IDC_SXON:
            gSxOn = (SendMessageW(hSxOn, BM_GETCHECK, 0, 0) == BST_CHECKED);
            SxRebuild();
            break;
        case IDC_SXMODE:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int t = (int)SendMessageW(hSxMode, CB_GETCURSEL, 0, 0);
                if (t >= 0 && t < SX_MODES) {
                    gSxMode = t;
                    gSxOn = 1;                     /* choosing a mode turns it on */
                    SendMessageW(hSxOn, BM_SETCHECK, BST_CHECKED, 0);
                    SxRebuild();
                }
            }
            break;
        case IDC_SXRESET:
            SxDefaults();
            SxSyncUi();
            SxRebuild();
            break;
        case IDE_CLOSE:
        case IDCANCEL:
            SendMessageW(h, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_CLOSE:
        EqSave();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        hEq = NULL;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static HWND MkEq(const wchar_t *cls, const wchar_t *txt, DWORD style, int id, int x, int y, int w, int hh, int grp)
{
    HWND c = CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | style, x, y, w, hh,
                             hEq, (HMENU)(INT_PTR)id, gInst, NULL);
    if (grp == 1 && gEqGrpN < 40) gEqGrp[gEqGrpN++] = c;
    if (grp == 2 && gRvGrpN < 20) gRvGrp[gRvGrpN++] = c;
    if (grp == 3 && gEcGrpN < 20) gEcGrp[gEcGrpN++] = c;
    if (grp == 4 && gSwGrpN < 20) gSwGrp[gSwGrpN++] = c;
    if (grp == 5 && gFxGrpN < 20) gFxGrp[gFxGrpN++] = c;
    if (grp == 6 && gSxGrpN < 20) gSxGrp[gSxGrpN++] = c;
    if (grp >= 10 && grp < 10 + GP_N && gGpGrpN[grp - 10] < 30) gGpGrp[grp - 10][gGpGrpN[grp - 10]++] = c;
    return c;
}

/* page 0 = Equaliser, 1 = Reverb, 2 = Echo (surround), 3 = Subwoofer, 4 = Special effects, 5 = Stereo options,
 * 6 = Virtualizer 3D, 7 = Bass boost, 8 = Amplifier, 9 = Speaker delay, 10 = Surround, 11 = Sound mastering */
static void ShowStudio(int page)
{
    RECT r;
    int r0, i, g, cw = 540, ch = 576;
    if (hEq) { StudioPage(page); SetForegroundWindow(hEq); SetFocus(hStEffect); return; }
    r.left = 0; r.top = 0; r.right = cw; r.bottom = ch;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    gEqGrpN = gRvGrpN = gEcGrpN = gSwGrpN = gFxGrpN = gSxGrpN = 0;
    for (g = 0; g < GP_N; g++) gGpGrpN[g] = 0;
    hEq = CreateWindowExW(0, L"BKEqWin", L"Sound Studio", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                          CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                          hMain, NULL, gInst, NULL);
    if (!hEq) return;

    MkEq(L"STATIC", L"&Effect:", SS_LEFT, 0, 12, 16, 70, 22, 0);
    hStEffect = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDS_EFFECT, 90, 12, 300, 120, 0);
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Equaliser");
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Reverb");
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Echo and surround echo");
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Subwoofer");
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Special sound effects");
    SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)L"Stereo options");
    for (g = 0; g < GP_N; g++) SendMessageW(hStEffect, CB_ADDSTRING, 0, (LPARAM)kGp[g].title);

    /* --- Equaliser page --- */
    hEqOn = MkEq(L"BUTTON", L"Equaliser &on", BS_AUTOCHECKBOX | WS_TABSTOP, IDE_ON, 12, 54, 240, 26, 1);
    MkEq(L"STATIC", L"Pre&set:", SS_LEFT, IDE_PRESETLBL, 12, 94, 70, 22, 1);
    hEqPreset = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDE_PRESET, 90, 90, 300, 320, 1);
    SendMessageW(hEqPreset, CB_ADDSTRING, 0, (LPARAM)L"Custom");
    for (i = 0; i < EQ_PRESETS_N; i++) SendMessageW(hEqPreset, CB_ADDSTRING, 0, (LPARAM)kPresetName[i]);
    for (r0 = 0; r0 < 11; r0++) {
        int y = 134 + r0 * 34;
        hEqLbl[r0] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 200, 22, 1);
        hEqTb[r0] = MkEq(TRACKBAR_CLASSW, r0 == 0 ? L"Preamp" : kEqName[r0 - 1],
                         TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 320 + r0, 220, y, 300, 30, 1);
        SendMessageW(hEqTb[r0], TBM_SETRANGEMIN, FALSE, (LPARAM)-20);
        SendMessageW(hEqTb[r0], TBM_SETRANGEMAX, TRUE, (LPARAM)20);
        SendMessageW(hEqTb[r0], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hEqTb[r0], TBM_SETPAGESIZE, 0, 5);
    }
    MkEq(L"BUTTON", L"&Reset to flat", BS_PUSHBUTTON | WS_TABSTOP, IDE_RESET, 12, 134 + 11 * 34 + 14, 150, 32, 1);

    /* --- Reverb page --- */
    hRvOn = MkEq(L"BUTTON", L"Reverb &on", BS_AUTOCHECKBOX | WS_TABSTOP, IDR_ON, 12, 54, 240, 26, 2);
    for (i = 0; i < 5; i++) {
        int y = 100 + i * 40;
        hRvLbl[i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 2);
        hRvTb[i] = MkEq(TRACKBAR_CLASSW, kRvName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 340 + i, 220, y, 300, 30, 2);
        SendMessageW(hRvTb[i], TBM_SETRANGEMIN, FALSE, 0);
        SendMessageW(hRvTb[i], TBM_SETRANGEMAX, TRUE, (LPARAM)kRvMax[i]);
        SendMessageW(hRvTb[i], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hRvTb[i], TBM_SETPAGESIZE, 0, 10);
    }
    MkEq(L"BUTTON", L"&Reset to VLC default", BS_PUSHBUTTON | WS_TABSTOP, IDR_RESET, 12, 134 + 11 * 34 + 14, 150, 32, 2);

    /* --- Echo page (with surround spread) --- */
    hEcOn = MkEq(L"BUTTON", L"Ec&ho on", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_ECON, 12, 54, 240, 26, 3);
    MkEq(L"STATIC", L"Echo pre&set:", SS_LEFT, IDC_ECPRELBL, 12, 94, 76, 22, 3);
    hEcPre = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_ECPRE, 90, 90, 300, 200, 3);
    for (i = 0; i < 7; i++) SendMessageW(hEcPre, CB_ADDSTRING, 0, (LPARAM)kEcPreName[i]);
    for (i = 0; i < 5; i++) {
        int y = 140 + i * 40;
        hEcLbl[i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 3);
        hEcTb[i] = MkEq(TRACKBAR_CLASSW, kEcName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 350 + i, 220, y, 300, 30, 3);
        SendMessageW(hEcTb[i], TBM_SETRANGEMIN, FALSE, (LPARAM)kEcMin[i]);
        SendMessageW(hEcTb[i], TBM_SETRANGEMAX, TRUE, (LPARAM)kEcMax[i]);
        SendMessageW(hEcTb[i], TBM_SETLINESIZE, 0, i == 0 ? 10 : 1);
        SendMessageW(hEcTb[i], TBM_SETPAGESIZE, 0, i == 0 ? 50 : 10);
    }
    MkEq(L"BUTTON", L"&Reset echo", BS_PUSHBUTTON | WS_TABSTOP, IDC_ECRESET, 12, 134 + 11 * 34 + 14, 150, 32, 3);

    /* --- Subwoofer page --- */
    hSwOn = MkEq(L"BUTTON", L"Subwoofer &on", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_SWON, 12, 54, 240, 26, 4);
    for (i = 0; i < 3; i++) {
        int y = 100 + i * 40;
        hSwLbl[i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 4);
        hSwTb[i] = MkEq(TRACKBAR_CLASSW, kSwName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 360 + i, 220, y, 300, 30, 4);
        SendMessageW(hSwTb[i], TBM_SETRANGEMIN, FALSE, (LPARAM)kSwMin[i]);
        SendMessageW(hSwTb[i], TBM_SETRANGEMAX, TRUE, (LPARAM)kSwMax[i]);
        SendMessageW(hSwTb[i], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hSwTb[i], TBM_SETPAGESIZE, 0, 5);
    }
    MkEq(L"STATIC", L"Adds deep bass. Crossover is the highest bass frequency added. Punch adds harmonics so the bass is also heard on small speakers and headphones.",
         SS_LEFT, 0, 12, 230, 510, 44, 4);
    MkEq(L"BUTTON", L"&Reset subwoofer", BS_PUSHBUTTON | WS_TABSTOP, IDC_SWRESET, 12, 134 + 11 * 34 + 14, 150, 32, 4);

    /* --- Special effects page --- */
    hFxOn = MkEq(L"BUTTON", L"Special effect &on", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_FXON, 12, 54, 240, 26, 5);
    MkEq(L"STATIC", L"Special e&ffect:", SS_LEFT, 0, 12, 94, 96, 22, 5);
    hFxSel = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_FXSEL, 112, 90, 280, 250, 5);
    for (i = 0; i < FX_N; i++) SendMessageW(hFxSel, CB_ADDSTRING, 0, (LPARAM)kFxName[i]);
    for (i = 0; i < 2; i++) {
        int y = 140 + i * 40;
        hFxLbl[i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 5);
        hFxTb[i] = MkEq(TRACKBAR_CLASSW, kFxSlName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 390 + i, 220, y, 300, 30, 5);
        SendMessageW(hFxTb[i], TBM_SETRANGEMIN, FALSE, (LPARAM)kFxMin[i]);
        SendMessageW(hFxTb[i], TBM_SETRANGEMAX, TRUE, (LPARAM)kFxMax[i]);
        SendMessageW(hFxTb[i], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hFxTb[i], TBM_SETPAGESIZE, 0, i == 0 ? 10 : 2);
    }
    MkEq(L"STATIC", L"One effect at a time. Amount is how strong it is. Speed is how fast it moves. "
         L"8D rotating sound walks the sound around your head, use headphones. "
         L"Telephone and Old radio change the tone, so Speed does nothing for them. "
         L"Forest ambience makes the song sound as if it plays among the trees: soft echoes, softer high sounds and a slow breeze. "
         L"Amount is how deep in the forest you are, Speed is how fast the breeze moves.",
         SS_LEFT, 0, 12, 236, 510, 130, 5);
    MkEq(L"BUTTON", L"&Reset effect", BS_PUSHBUTTON | WS_TABSTOP, IDC_FXRESET, 12, 134 + 11 * 34 + 14, 150, 32, 5);

    /* --- Stereo options page --- */
    hSxOn = MkEq(L"BUTTON", L"Stereo options &on", BS_AUTOCHECKBOX | WS_TABSTOP, IDC_SXON, 12, 54, 240, 26, 6);
    MkEq(L"STATIC", L"&Channels:", SS_LEFT, 0, 12, 94, 96, 22, 6);
    hSxMode = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_SXMODE, 112, 90, 360, 250, 6);
    for (i = 0; i < SX_MODES; i++) SendMessageW(hSxMode, CB_ADDSTRING, 0, (LPARAM)kSxModeName[i]);
    for (i = 0; i < 3; i++) {
        int y = 140 + i * 40;
        hSxLbl[i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 6);
        hSxTb[i] = MkEq(TRACKBAR_CLASSW, kSxSlName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, 395 + i, 220, y, 300, 30, 6);
        SendMessageW(hSxTb[i], TBM_SETRANGEMIN, FALSE, 0);
        SendMessageW(hSxTb[i], TBM_SETRANGEMAX, TRUE, (LPARAM)kSxMax[i]);
        SendMessageW(hSxTb[i], TBM_SETLINESIZE, 0, 1);
        SendMessageW(hSxTb[i], TBM_SETPAGESIZE, 0, 10);
    }
    MkEq(L"STATIC", L"Stereo width: 100 is normal, 0 is mono, 200 is extra wide. Balance: below 100 is the left, above 100 is the right. "
         L"Headphone crossfeed mixes a little of each side into the other ear, which is more natural on headphones.",
         SS_LEFT, 0, 12, 270, 510, 80, 6);
    MkEq(L"BUTTON", L"&Reset stereo", BS_PUSHBUTTON | WS_TABSTOP, IDC_SXRESET, 12, 134 + 11 * 34 + 14, 150, 32, 6);

    /* --- Virtualizer 3D, Bass boost, Amplifier, Speaker delay (generic pages) --- */
    for (g = 0; g < GP_N; g++) {
        const GpPage *pg = &kGp[g];
        int y0 = 100;
        hGpOn[g] = MkEq(L"BUTTON", pg->onLabel, BS_AUTOCHECKBOX | WS_TABSTOP, IDC_GPBASE + g, 12, 54, 360, 26, 10 + g);
        if (pg->ncombo) {
            MkEq(L"STATIC", pg->comboLabel, SS_LEFT, 0, 12, 94, 90, 22, 10 + g);
            hGpCb[g] = MkEq(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDC_GPBASE + 30 + g, 112, 90, 360, 200, 10 + g);
            for (i = 0; i < pg->ncombo; i++) SendMessageW(hGpCb[g], CB_ADDSTRING, 0, (LPARAM)pg->combo[i]);
            y0 = 140;
        }
        if (pg->on2) {
            int yb = pg->ncombo ? 134 : 90;
            hGpOn2[g] = MkEq(L"BUTTON", pg->on2Label, BS_AUTOCHECKBOX | WS_TABSTOP, IDC_GPBASE + 10 + g, 12, yb, 420, 26, 10 + g);
            y0 = yb + 46;
        }
        for (i = 0; i < pg->nsl; i++) {
            int y = y0 + i * 40;
            hGpLbl[g][i] = MkEq(L"STATIC", L"", SS_LEFT, 0, 12, y + 5, 205, 22, 10 + g);
            hGpTb[g][i] = MkEq(TRACKBAR_CLASSW, pg->slName[i], TBS_HORZ | TBS_NOTICKS | WS_TABSTOP,
                               IDC_GPBASE + 40 + g * 4 + i, 220, y, 300, 30, 10 + g);
            SendMessageW(hGpTb[g][i], TBM_SETRANGEMIN, FALSE, (LPARAM)pg->slMin[i]);
            SendMessageW(hGpTb[g][i], TBM_SETRANGEMAX, TRUE, (LPARAM)pg->slMax[i]);
            SendMessageW(hGpTb[g][i], TBM_SETLINESIZE, 0, (LPARAM)pg->slLine[i]);
            SendMessageW(hGpTb[g][i], TBM_SETPAGESIZE, 0, (LPARAM)pg->slPage[i]);
        }
        MkEq(L"STATIC", pg->note, SS_LEFT, 0, 12, y0 + pg->nsl * 40 + 16, 510, 100, 10 + g);
        MkEq(L"BUTTON", L"&Reset", BS_PUSHBUTTON | WS_TABSTOP, IDC_GPBASE + 20 + g, 12, 134 + 11 * 34 + 14, 150, 32, 10 + g);
    }

    /* --- shared --- */
    MkEq(L"BUTTON", L"C&lose", BS_PUSHBUTTON | WS_TABSTOP, IDE_CLOSE, 172, 134 + 11 * 34 + 14, 110, 32, 0);

    EnumChildWindows(hEq, SetFontProc, (LPARAM)gFont);
    EqSyncUi();
    RvSyncUi();
    EcSyncUi();
    SwSyncUi();
    FxSyncUi();
    SxSyncUi();
    for (g = 0; g < GP_N; g++) GpSyncUi(g);
    StudioPage(page);
    SetFocus(hStEffect);
}

/* =============================================== SUBTITLES: show on screen + read aloud
 * Same settings as the Android app ("Subtitles and voice"):
 *   Show subtitles on the video screen, Read subtitles aloud, Read with NVDA / Narrator (choose one),
 *   backup voice rate, pitch, volume, Test the reading, Choose the backup voice.
 * Subtitle files: a saved choice for the video, else a same-name .srt / .vtt beside the video,
 * else "Load subtitle file". */
enum { IDU_SHOW = 401, IDU_READ, IDU_NVDA, IDU_NARR, IDU_RATE, IDU_PITCH, IDU_VOL, IDU_TEST, IDU_VOICE,
       IDU_LOAD, IDU_REMOVE, IDU_CLOSE, IDU_INFO, IDU_ONLINE };

typedef struct { DWORD start, end; wchar_t *text; } Cue;

static const double kRates[9]   = { 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 2.5, 3.0 };
static const double kPitches[6] = { 0.5, 0.75, 1.0, 1.25, 1.5, 2.0 };

static int  gSubRead;                 /* Read subtitles aloud (off by default, like Android) */
static int  gSubEngine = 0;           /* who reads the subtitles: 0 = NVDA, 1 = Narrator */
static int  gSubRate = 2, gSubPitch = 2, gSubVol = 100;   /* index, index, percent */
static Cue *gCue;
static int  gCueCap;
static int  gLastSpoken = -1, gCueShown = -1;
static DWORD gLastPosSub;
static wchar_t gSubFile[1024];
static ISpVoice *gVoice;
static HWND hSub, hSuShow, hSuRead, hSuNvda, hSuNarr, hSuRate, hSuPitch, hSuVol, hSuInfo;

/* ---- Windows UI Automation notification (how NVDA / JAWS / Narrator are told to speak a line) */
typedef struct { const void *lpVtbl; } UiaProv;
typedef HRESULT (WINAPI *PFN_Raise)(void *prov, int kind, int proc, BSTR text, BSTR activity);
typedef LRESULT (WINAPI *PFN_Return)(HWND, WPARAM, LPARAM, void *prov);
typedef HRESULT (WINAPI *PFN_Host)(HWND, void **prov);
typedef BOOL (WINAPI *PFN_Listen)(void);
static PFN_Raise  pUiaRaise;
static PFN_Return pUiaReturn;
static PFN_Host   pUiaHost;
static PFN_Listen pUiaListen;

static HRESULT STDMETHODCALLTYPE Up_QI(void *This, REFIID riid, void **ppv)
{
    static const GUID iUnk = { 0x00000000, 0x0000, 0x0000, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
    static const GUID iPrv = { 0xD6DD68D1, 0x86FD, 0x4332, { 0x86, 0x66, 0x9A, 0xBE, 0xDE, 0xA2, 0xD2, 0x4C } };
    if (memcmp(riid, &iUnk, sizeof(GUID)) == 0 || memcmp(riid, &iPrv, sizeof(GUID)) == 0) { *ppv = This; return S_OK; }
    *ppv = NULL;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE Up_AddRef(void *This) { (void)This; return 2; }
static ULONG STDMETHODCALLTYPE Up_Release(void *This) { (void)This; return 1; }
static HRESULT STDMETHODCALLTYPE Up_Opts(void *This, int *r) { (void)This; *r = 1; return S_OK; }  /* server side */
static HRESULT STDMETHODCALLTYPE Up_Pat(void *This, int id, IUnknown **r) { (void)This; (void)id; *r = NULL; return S_OK; }
static HRESULT STDMETHODCALLTYPE Up_Prop(void *This, int id, VARIANT *r) { (void)This; (void)id; VariantInit(r); return S_OK; }
static HRESULT STDMETHODCALLTYPE Up_Host(void *This, void **r)
{
    (void)This;
    *r = NULL;
    return pUiaHost ? pUiaHost(hMain, r) : E_FAIL;
}
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QI)(void *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(void *);
    ULONG (STDMETHODCALLTYPE *Release)(void *);
    HRESULT (STDMETHODCALLTYPE *Opts)(void *, int *);
    HRESULT (STDMETHODCALLTYPE *Pat)(void *, int, IUnknown **);
    HRESULT (STDMETHODCALLTYPE *Prop)(void *, int, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *Host)(void *, void **);
} UiaVtbl;
static const UiaVtbl gUiaVtbl = { Up_QI, Up_AddRef, Up_Release, Up_Opts, Up_Pat, Up_Prop, Up_Host };
static UiaProv gUiaProv = { &gUiaVtbl };

static void UiaLoad(void)
{
    HMODULE m = LoadLibraryW(L"uiautomationcore.dll");
    if (!m) return;
    pUiaRaise  = (PFN_Raise)GetProcAddress(m, "UiaRaiseNotificationEvent");
    pUiaReturn = (PFN_Return)GetProcAddress(m, "UiaReturnRawElementProvider");
    pUiaHost   = (PFN_Host)GetProcAddress(m, "UiaHostProviderFromHwnd");
    pUiaListen = (PFN_Listen)GetProcAddress(m, "UiaClientsAreListening");
}

/* is a given program running (cached for 2 seconds, so a fast run of lines is cheap) */
static int ProcRunning(const wchar_t *exe)
{
    PROCESSENTRY32W pe;
    HANDLE snap;
    int found = 0;
    snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    memset(&pe, 0, sizeof(pe));
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe) == 0) { found = 1; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return found;
}

static int ReaderRunning(int engine)                 /* 0 = NVDA, 1 = Narrator */
{
    static DWORD t0;
    static int nv, na;
    DWORD now = GetTickCount();
    if (t0 == 0 || now - t0 > 2000) {
        nv = ProcRunning(L"nvda.exe");
        na = ProcRunning(L"narrator.exe");
        t0 = now ? now : 1;
    }
    return engine == 0 ? nv : na;
}

/* ---- NVDA, way 1: the NVDA controller client DLL (nvdaControllerClient64.dll beside BKPlayer.exe) */
typedef unsigned long (__stdcall *PFN_NvOut)(const wchar_t *);
typedef unsigned long (__stdcall *PFN_NvVoid)(void);
static HMODULE    gNvDll;
static PFN_NvOut  pNvSpeak;
static PFN_NvVoid pNvTest, pNvCancel;

static void NvdaLoad(void)
{
    static const wchar_t *names[3] = {
#ifdef _WIN64
        L"nvdaControllerClient64.dll", L"nvdaControllerClient.dll", L"nvdaControllerClient32.dll"
#else
        L"nvdaControllerClient32.dll", L"nvdaControllerClient.dll", L"nvdaControllerClient64.dll"
#endif
    };
    wchar_t dir[MAX_PATH + 40], full[MAX_PATH + 80];
    wchar_t *sl;
    int i;
    if (gNvDll) return;
    dir[0] = 0;
    GetModuleFileNameW(NULL, dir, MAX_PATH);
    sl = wcsrchr(dir, L'\\');
    if (sl) *sl = 0;
    for (i = 0; i < 3 && !gNvDll; i++) {
        _snwprintf(full, MAX_PATH + 79, L"%ls\\%ls", dir, names[i]);
        full[MAX_PATH + 79] = 0;
        gNvDll = LoadLibraryW(full);
        if (!gNvDll) gNvDll = LoadLibraryW(names[i]);
    }
    if (!gNvDll) return;
    pNvSpeak  = (PFN_NvOut)GetProcAddress(gNvDll, "nvdaController_speakText");
    pNvTest   = (PFN_NvVoid)GetProcAddress(gNvDll, "nvdaController_testIfRunning");
    pNvCancel = (PFN_NvVoid)GetProcAddress(gNvDll, "nvdaController_cancelSpeech");
    if (!pNvSpeak) { FreeLibrary(gNvDll); gNvDll = NULL; pNvTest = pNvCancel = NULL; }
}

/* ---- NVDA, way 2 (no DLL needed): a 1 pixel window whose accessible object has the role "alert".
 * NVDA speaks an alert event from any window, so this reaches NVDA with nothing extra installed. */
typedef struct {
    HRESULT (STDMETHODCALLTYPE *QI)(void *, REFIID, void **);
    ULONG (STDMETHODCALLTYPE *AddRef)(void *);
    ULONG (STDMETHODCALLTYPE *Release)(void *);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfoCount)(void *, UINT *);
    HRESULT (STDMETHODCALLTYPE *GetTypeInfo)(void *, UINT, LCID, void **);
    HRESULT (STDMETHODCALLTYPE *GetIDsOfNames)(void *, REFIID, LPOLESTR *, UINT, LCID, DISPID *);
    HRESULT (STDMETHODCALLTYPE *Invoke)(void *, DISPID, REFIID, LCID, WORD, DISPPARAMS *, VARIANT *, EXCEPINFO *, UINT *);
    HRESULT (STDMETHODCALLTYPE *get_accParent)(void *, IDispatch **);
    HRESULT (STDMETHODCALLTYPE *get_accChildCount)(void *, LONG *);
    HRESULT (STDMETHODCALLTYPE *get_accChild)(void *, VARIANT, IDispatch **);
    HRESULT (STDMETHODCALLTYPE *get_accName)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *get_accValue)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *get_accDescription)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *get_accRole)(void *, VARIANT, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *get_accState)(void *, VARIANT, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *get_accHelp)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *get_accHelpTopic)(void *, BSTR *, VARIANT, LONG *);
    HRESULT (STDMETHODCALLTYPE *get_accKeyboardShortcut)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *get_accFocus)(void *, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *get_accSelection)(void *, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *get_accDefaultAction)(void *, VARIANT, BSTR *);
    HRESULT (STDMETHODCALLTYPE *accSelect)(void *, LONG, VARIANT);
    HRESULT (STDMETHODCALLTYPE *accLocation)(void *, LONG *, LONG *, LONG *, LONG *, VARIANT);
    HRESULT (STDMETHODCALLTYPE *accNavigate)(void *, LONG, VARIANT, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *accHitTest)(void *, LONG, LONG, VARIANT *);
    HRESULT (STDMETHODCALLTYPE *accDoDefaultAction)(void *, VARIANT);
    HRESULT (STDMETHODCALLTYPE *put_accName)(void *, VARIANT, BSTR);
    HRESULT (STDMETHODCALLTYPE *put_accValue)(void *, VARIANT, BSTR);
} AccVtbl;
typedef struct { const AccVtbl *v; } AccObj;

typedef HRESULT (WINAPI *PFN_StdAcc)(HWND, LONG, REFIID, void **);
typedef LRESULT (WINAPI *PFN_Lresult)(REFIID, WPARAM, IUnknown *);
static const GUID kIidAcc  = { 0x618736E0, 0x3C3D, 0x11CF, { 0x81, 0x0C, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 } };
static const GUID kIidDisp = { 0x00020400, 0x0000, 0x0000, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static const GUID kIidUnk  = { 0x00000000, 0x0000, 0x0000, { 0xC0, 0, 0, 0, 0, 0, 0, 0x46 } };
static HWND        hAlert;
static WNDPROC     gAlertOld;
static wchar_t     gAlertText[1200];
static AccObj     *gAccStd;                /* the standard accessible object of the 1 pixel window */
static PFN_StdAcc  pStdAcc;
static PFN_Lresult pLresult;

#define ACC_SELF(v) ((v).vt == VT_I4 && (v).lVal == 0)
static HRESULT STDMETHODCALLTYPE Ac_QI(void *T, REFIID r, void **o)
{
    if (memcmp(r, &kIidUnk, sizeof(GUID)) == 0 || memcmp(r, &kIidDisp, sizeof(GUID)) == 0 || memcmp(r, &kIidAcc, sizeof(GUID)) == 0) { *o = T; return S_OK; }
    *o = NULL;
    return E_NOINTERFACE;
}
static ULONG STDMETHODCALLTYPE Ac_AddRef(void *T) { (void)T; return 2; }
static ULONG STDMETHODCALLTYPE Ac_Release(void *T) { (void)T; return 1; }
static HRESULT STDMETHODCALLTYPE Ac_GetTypeInfoCount(void *T, UINT *n) { (void)T; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE Ac_GetTypeInfo(void *T, UINT i, LCID l, void **o) { (void)T; (void)i; (void)l; *o = NULL; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE Ac_GetIDsOfNames(void *T, REFIID r, LPOLESTR *n, UINT c, LCID l, DISPID *d) { (void)T; (void)r; (void)n; (void)c; (void)l; (void)d; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE Ac_Invoke(void *T, DISPID d, REFIID r, LCID l, WORD f, DISPPARAMS *p, VARIANT *v, EXCEPINFO *e, UINT *u) { (void)T; (void)d; (void)r; (void)l; (void)f; (void)p; (void)v; (void)e; (void)u; return E_NOTIMPL; }
static HRESULT STDMETHODCALLTYPE Ac_Parent(void *T, IDispatch **o) { (void)T; return gAccStd->v->get_accParent(gAccStd, o); }
static HRESULT STDMETHODCALLTYPE Ac_ChildCount(void *T, LONG *n) { (void)T; *n = 0; return S_OK; }
static HRESULT STDMETHODCALLTYPE Ac_Child(void *T, VARIANT c, IDispatch **o) { (void)T; (void)c; *o = NULL; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE Ac_Name(void *T, VARIANT c, BSTR *o)
{
    (void)T;
    if (!ACC_SELF(c)) return gAccStd->v->get_accName(gAccStd, c, o);
    *o = SysAllocString(gAlertText);
    return *o ? S_OK : E_OUTOFMEMORY;
}
static HRESULT STDMETHODCALLTYPE Ac_Value(void *T, VARIANT c, BSTR *o) { (void)T; return gAccStd->v->get_accValue(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Desc(void *T, VARIANT c, BSTR *o) { (void)T; return gAccStd->v->get_accDescription(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Role(void *T, VARIANT c, VARIANT *o)
{
    (void)T;
    if (!ACC_SELF(c)) return gAccStd->v->get_accRole(gAccStd, c, o);
    VariantInit(o);
    o->vt = VT_I4;
    o->lVal = 8;                                   /* ROLE_SYSTEM_ALERT */
    return S_OK;
}
static HRESULT STDMETHODCALLTYPE Ac_State(void *T, VARIANT c, VARIANT *o) { (void)T; return gAccStd->v->get_accState(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Help(void *T, VARIANT c, BSTR *o) { (void)T; return gAccStd->v->get_accHelp(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_HelpTopic(void *T, BSTR *f, VARIANT c, LONG *o) { (void)T; return gAccStd->v->get_accHelpTopic(gAccStd, f, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Key(void *T, VARIANT c, BSTR *o) { (void)T; return gAccStd->v->get_accKeyboardShortcut(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Focus(void *T, VARIANT *o) { (void)T; return gAccStd->v->get_accFocus(gAccStd, o); }
static HRESULT STDMETHODCALLTYPE Ac_Sel(void *T, VARIANT *o) { (void)T; return gAccStd->v->get_accSelection(gAccStd, o); }
static HRESULT STDMETHODCALLTYPE Ac_DefAct(void *T, VARIANT c, BSTR *o) { (void)T; return gAccStd->v->get_accDefaultAction(gAccStd, c, o); }
static HRESULT STDMETHODCALLTYPE Ac_Select(void *T, LONG f, VARIANT c) { (void)T; return gAccStd->v->accSelect(gAccStd, f, c); }
static HRESULT STDMETHODCALLTYPE Ac_Loc(void *T, LONG *a, LONG *b, LONG *c, LONG *d, VARIANT v) { (void)T; return gAccStd->v->accLocation(gAccStd, a, b, c, d, v); }
static HRESULT STDMETHODCALLTYPE Ac_Nav(void *T, LONG d, VARIANT s, VARIANT *o) { (void)T; return gAccStd->v->accNavigate(gAccStd, d, s, o); }
static HRESULT STDMETHODCALLTYPE Ac_Hit(void *T, LONG x, LONG y, VARIANT *o) { (void)T; return gAccStd->v->accHitTest(gAccStd, x, y, o); }
static HRESULT STDMETHODCALLTYPE Ac_Do(void *T, VARIANT c) { (void)T; return gAccStd->v->accDoDefaultAction(gAccStd, c); }
static HRESULT STDMETHODCALLTYPE Ac_PutName(void *T, VARIANT c, BSTR n) { (void)T; (void)c; (void)n; return S_FALSE; }
static HRESULT STDMETHODCALLTYPE Ac_PutValue(void *T, VARIANT c, BSTR n) { (void)T; (void)c; (void)n; return S_FALSE; }

static const AccVtbl gAccVtbl = {
    Ac_QI, Ac_AddRef, Ac_Release, Ac_GetTypeInfoCount, Ac_GetTypeInfo, Ac_GetIDsOfNames, Ac_Invoke,
    Ac_Parent, Ac_ChildCount, Ac_Child, Ac_Name, Ac_Value, Ac_Desc, Ac_Role, Ac_State, Ac_Help, Ac_HelpTopic,
    Ac_Key, Ac_Focus, Ac_Sel, Ac_DefAct, Ac_Select, Ac_Loc, Ac_Nav, Ac_Hit, Ac_Do, Ac_PutName, Ac_PutValue
};
static AccObj gAccObj = { &gAccVtbl };

static LRESULT CALLBACK AlertProc(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_GETOBJECT && (LONG)l == (LONG)OBJID_CLIENT) {
        if (!gAccStd && pStdAcc) {
            void *p = NULL;
            if (SUCCEEDED(pStdAcc(h, (LONG)OBJID_CLIENT, &kIidAcc, &p))) gAccStd = (AccObj *)p;
        }
        if (gAccStd && pLresult) return pLresult(&kIidAcc, w, (IUnknown *)&gAccObj);
    }
    return CallWindowProcW(gAlertOld, h, m, w, l);
}

static void AlertSetup(void)                         /* called once, after the main window exists */
{
    HMODULE oa = LoadLibraryW(L"oleacc.dll");
    if (oa) {
        pStdAcc  = (PFN_StdAcc)GetProcAddress(oa, "CreateStdAccessibleObject");
        pLresult = (PFN_Lresult)GetProcAddress(oa, "LresultFromObject");
    }
    hAlert = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                             0, 0, 1, 1, hMain, NULL, gInst, NULL);
    if (hAlert) gAlertOld = (WNDPROC)SetWindowLongPtrW(hAlert, GWLP_WNDPROC, (LONG_PTR)AlertProc);
}

static int SpeakNvdaAlert(const wchar_t *text)
{
    if (!hAlert || !gAlertOld || !pStdAcc || !pLresult) return 0;
    wcsncpy(gAlertText, text, 1199);
    gAlertText[1199] = 0;
    SetWindowTextW(hAlert, gAlertText);
    NotifyWinEvent(EVENT_SYSTEM_ALERT, hAlert, OBJID_CLIENT, CHILDID_SELF);
    return 1;
}

/* choice 1: NVDA. 1 = sent. The DLL speaks straight through NVDA; without it the alert way is used. */
static int SpeakViaNvda(const wchar_t *text)
{
    if (!ReaderRunning(0)) return 0;
    NvdaLoad();
    if (pNvSpeak && (!pNvTest || pNvTest() == 0)) return pNvSpeak(text) == 0;
    return SpeakNvdaAlert(text);
}

/* choice 2: Windows Narrator, told through a UI Automation notification. 1 = sent. */
static int SpeakViaNarrator(const wchar_t *text)
{
    BSTR t, a;
    HRESULT hr;
    if (!pUiaRaise || !pUiaReturn || !pUiaHost || !ReaderRunning(1)) return 0;
    t = SysAllocString(text);
    a = SysAllocString(L"BKSubtitle");
    if (!t || !a) { SysFreeString(t); SysFreeString(a); return 0; }
    hr = pUiaRaise(&gUiaProv, 4 /* Other */, 1 /* ImportantMostRecent */, t, a);
    SysFreeString(t);
    SysFreeString(a);
    return SUCCEEDED(hr);
}

/* the reader the user chose in the Subtitles window; 1 = the line was handed to it */
static int SpeakViaReader(const wchar_t *text)
{
    return gSubEngine == 0 ? SpeakViaNvda(text) : SpeakViaNarrator(text);
}

static void ReaderStop(void)
{
    if (gNvDll && pNvCancel) pNvCancel();
}

/* ---- Windows text to speech (SAPI) */
static void VoiceEnsure(void)
{
    static const CLSID clsVoice = { 0x96749377, 0x3391, 0x11D2, { 0x9E, 0xE3, 0x00, 0xC0, 0x4F, 0x79, 0x73, 0x96 } };
    static const IID   iidVoice = { 0x6C44DF74, 0x72B9, 0x4992, { 0xA1, 0xEC, 0xEF, 0x99, 0x6E, 0x04, 0x22, 0xD4 } };
    if (gVoice) return;
    if (FAILED(CoCreateInstance(&clsVoice, NULL, CLSCTX_ALL, &iidVoice, (void **)&gVoice))) gVoice = NULL;
}

static void VoiceStop(void)
{
    if (gVoice) gVoice->lpVtbl->Speak(gVoice, L"", 1 | 2, NULL);     /* async + purge = stop talking */
}

static void SpeakViaVoice(const wchar_t *text)
{
    wchar_t *buf;
    size_t n = wcslen(text), i, o = 0;
    int rate = (int)floor(10.0 * log(kRates[gSubRate]) / log(3.0) + 0.5);
    int pitch = (int)floor(10.0 * log(kPitches[gSubPitch]) / log(2.0) + 0.5);
    VoiceEnsure();
    if (!gVoice) return;
    if (rate > 10) rate = 10;
    if (rate < -10) rate = -10;
    if (pitch > 10) pitch = 10;
    if (pitch < -10) pitch = -10;
    buf = (wchar_t *)malloc((n * 6 + 80) * sizeof(wchar_t));
    if (!buf) return;
    o += (size_t)_snwprintf(buf, 60, L"<pitch absmiddle=\"%d\">", pitch);
    for (i = 0; i < n; i++) {                       /* the text is sent as XML, so escape & < > */
        if (text[i] == L'&') { wcscpy(buf + o, L"&amp;"); o += 5; }
        else if (text[i] == L'<') { wcscpy(buf + o, L"&lt;"); o += 4; }
        else if (text[i] == L'>') { wcscpy(buf + o, L"&gt;"); o += 4; }
        else buf[o++] = text[i];
    }
    wcscpy(buf + o, L"</pitch>");
    gVoice->lpVtbl->SetRate(gVoice, rate);
    gVoice->lpVtbl->SetVolume(gVoice, (USHORT)gSubVol);
    gVoice->lpVtbl->Speak(gVoice, buf, 1 | 2 | 16, NULL);   /* async, purge before, XML */
    free(buf);
}

static void SubSpeak(const wchar_t *text)
{
    if (!text || !text[0]) return;
    if (SpeakViaReader(text)) return;      /* NVDA or Narrator, as chosen */
    SpeakViaVoice(text);                   /* backup: that reader is not running */
}

/* ---- subtitle files */
static void SubFreeCues(void)
{
    int i;
    for (i = 0; i < gCueN; i++) free(gCue[i].text);
    gCueN = 0;
}

static volatile LONG gEmbToken;       /* changes whenever subtitles are cleared: a slow read of built-in subtitles is then ignored */

static void SubClear(void)
{
    InterlockedIncrement(&gEmbToken);
    SubFreeCues();
    gSubFile[0] = 0;
    gLastSpoken = -1;
    gCueShown = -1;
    gLastPosSub = 0;
    if (hSubText) SetWindowTextW(hSubText, L"");
    VoiceStop();
    if (hMain) Layout();
}

static int SubWant(void) { return gHasVideo && gSubShow && gCueN > 0; }

static long SubTime(const wchar_t *t)
{
    wchar_t b[48];
    size_t n = 0, colons = 0, i;
    wchar_t *p1, *p2;
    double h = 0, m = 0, s = 0;
    while (*t == L' ' || *t == L'\t') t++;
    while (*t && *t != L' ' && *t != L'\t' && n < 47) { b[n] = (*t == L',') ? L'.' : *t; n++; t++; }
    b[n] = 0;
    for (i = 0; i < n; i++) if (b[i] == L':') colons++;
    if (colons == 2) {
        h = (double)wcstol(b, &p1, 10);
        if (*p1 != L':') return -1;
        m = (double)wcstol(p1 + 1, &p2, 10);
        if (*p2 != L':') return -1;
        s = wcstod(p2 + 1, NULL);
    } else if (colons == 1) {
        m = (double)wcstol(b, &p1, 10);
        if (*p1 != L':') return -1;
        s = wcstod(p1 + 1, NULL);
    } else return -1;
    return (long)((h * 3600.0 + m * 60.0 + s) * 1000.0);
}

/* strip <tags>, {\codes}, HTML entities and extra spaces; result in place */
static void SubClean(wchar_t *s)
{
    size_t i = 0, o = 0;
    int space = 1;
    while (s[i]) {
        if (s[i] == L'<') {
            if ((s[i + 1] == L'b' || s[i + 1] == L'B') && (s[i + 2] == L'r' || s[i + 2] == L'R') && !space) { s[o++] = L' '; space = 1; }
            while (s[i] && s[i] != L'>') i++;
            if (s[i]) i++;
            continue;
        }
        if (s[i] == L'{' && s[i + 1] == L'\\') { while (s[i] && s[i] != L'}') i++; if (s[i]) i++; continue; }
        if (s[i] == L'&') {
            if (!wcsncmp(s + i, L"&amp;", 5))  { s[o++] = L'&'; i += 5; space = 0; continue; }
            if (!wcsncmp(s + i, L"&lt;", 4))   { s[o++] = L'<'; i += 4; space = 0; continue; }
            if (!wcsncmp(s + i, L"&gt;", 4))   { s[o++] = L'>'; i += 4; space = 0; continue; }
            if (!wcsncmp(s + i, L"&nbsp;", 6)) { if (!space) s[o++] = L' '; space = 1; i += 6; continue; }
        }
        if (s[i] == L' ' || s[i] == L'\t' || s[i] == L'\n' || s[i] == L'\r') {
            if (!space) s[o++] = L' ';
            space = 1;
            i++;
            continue;
        }
        s[o++] = s[i++];
        space = 0;
    }
    while (o && s[o - 1] == L' ') o--;
    s[o] = 0;
}

static void SubAdd(DWORD a, DWORD b, const wchar_t *text)
{
    if (gCueN >= gCueCap) {
        int nc = gCueCap ? gCueCap * 2 : 512;
        Cue *np = (Cue *)realloc(gCue, (size_t)nc * sizeof(Cue));
        if (!np) return;
        gCue = np;
        gCueCap = nc;
    }
    gCue[gCueN].start = a;
    gCue[gCueN].end = b;
    gCue[gCueN].text = _wcsdup(text);
    if (gCue[gCueN].text) gCueN++;
}

static int CueCmp(const void *x, const void *y)
{
    const Cue *a = (const Cue *)x, *b = (const Cue *)y;
    return a->start < b->start ? -1 : (a->start > b->start ? 1 : 0);
}

/* parse .srt / .vtt text */
static void SubParse(wchar_t *s)
{
    wchar_t *p = s;
    wchar_t *line;
    if (*p == 0xFEFF) p++;
    while (*p) {
        wchar_t *e, *arrow;
        line = p;
        e = wcschr(p, L'\n');
        if (e) { *e = 0; p = e + 1; } else p = line + wcslen(line);
        if (!(arrow = wcsstr(line, L"-->"))) continue;
        {
            long a, b;
            wchar_t *acc;
            size_t accLen = 0, accCap = 512;
            *arrow = 0;
            a = SubTime(line);
            b = SubTime(arrow + 3);
            acc = (wchar_t *)malloc(accCap * sizeof(wchar_t));
            if (!acc) return;
            acc[0] = 0;
            while (*p) {                                  /* text lines up to the blank line */
                wchar_t *l2 = p, *t;
                int blank = 1;
                e = wcschr(p, L'\n');
                if (e) { *e = 0; p = e + 1; } else p = l2 + wcslen(l2);
                for (t = l2; *t; t++) if (*t != L' ' && *t != L'\t' && *t != L'\r') { blank = 0; break; }
                if (blank) break;
                {
                    size_t ln = wcslen(l2);
                    if (accLen + ln + 2 > accCap) {
                        wchar_t *na;
                        accCap = (accLen + ln + 2) * 2;
                        na = (wchar_t *)realloc(acc, accCap * sizeof(wchar_t));
                        if (!na) { free(acc); return; }
                        acc = na;
                    }
                    wcscpy(acc + accLen, l2);
                    accLen += ln;
                    acc[accLen++] = L' ';
                    acc[accLen] = 0;
                }
            }
            if (a >= 0 && b >= 0) {
                SubClean(acc);
                if (acc[0]) SubAdd((DWORD)a, (DWORD)b, acc);
            }
            free(acc);
        }
    }
}


/* ---- more subtitle formats: ASS / SSA, MicroDVD and SubViewer (.sub), SAMI (.smi) */
static const wchar_t *WFindI(const wchar_t *h, const wchar_t *n)
{
    size_t ln = wcslen(n);
    for (; *h; h++) if (!_wcsnicmp(h, n, ln)) return h;
    return NULL;
}

static void SubParseAss(wchar_t *s)
{
    int iS = 1, iE = 2, iT = 9, nf = 10, inEv = 0;
    wchar_t *p = s;
    while (*p) {
        wchar_t *line = p, *e = wcschr(p, L'\n');
        if (e) { *e = 0; p = e + 1; } else p = line + wcslen(line);
        while (*line == L' ' || *line == L'\t' || *line == 0xFEFF) line++;
        if (*line == L'[') { inEv = !_wcsnicmp(line, L"[Events]", 8); continue; }
        if (inEv && !_wcsnicmp(line, L"Format:", 7)) {           /* order of the fields in this file */
            wchar_t *q = line + 7, *c;
            int f = 0;
            iS = iE = iT = -1;
            while (q && *q) {
                wchar_t *nm;
                c = wcschr(q, L',');
                if (c) *c = 0;
                while (*q == L' ') q++;
                nm = q + wcslen(q);
                while (nm > q && (nm[-1] == L' ' || nm[-1] == L'\r')) *--nm = 0;
                if (!_wcsicmp(q, L"Start")) iS = f;
                else if (!_wcsicmp(q, L"End")) iE = f;
                else if (!_wcsicmp(q, L"Text")) iT = f;
                f++;
                q = c ? c + 1 : NULL;
            }
            nf = f;
            if (iS < 0 || iE < 0 || iT < 0 || nf > 30) { iS = 1; iE = 2; iT = 9; nf = 10; }
            continue;
        }
        if (inEv && !_wcsnicmp(line, L"Dialogue:", 9)) {
            wchar_t *fld[32], *q = line + 9, *t;
            int f;
            size_t i, o = 0;
            while (*q == L' ') q++;
            fld[0] = q;
            for (f = 1; f < nf; f++) {
                wchar_t *c = wcschr(fld[f - 1], L',');
                if (!c) break;
                *c = 0;
                fld[f] = c + 1;
            }
            if (f < nf) continue;
            t = fld[iT];
            if (wcsstr(t, L"\\p1") || wcsstr(t, L"\\p2")) continue;         /* drawings, not text */
            for (i = 0; t[i]; i++) {                                           /* \N \n \h */
                if (t[i] == L'\\' && (t[i + 1] == L'N' || t[i + 1] == L'n' || t[i + 1] == L'h')) { t[o++] = L' '; i++; }
                else t[o++] = t[i];
            }
            t[o] = 0;
            {
                long a = SubTime(fld[iS]), b = SubTime(fld[iE]);
                if (a >= 0 && b >= 0) {
                    SubClean(t);
                    if (t[0]) SubAdd((DWORD)a, (DWORD)b, t);
                }
            }
        }
    }
}

static void SubParseMicro(wchar_t *s, double fps)
{
    wchar_t *p = s;
    while (*p) {
        wchar_t *line = p, *e = wcschr(p, L'\n'), *x, *y, *t;
        long a, b;
        size_t i;
        if (e) { *e = 0; p = e + 1; } else p = line + wcslen(line);
        while (*line == L' ' || *line == L'\t' || *line == 0xFEFF) line++;
        if (*line != L'{') continue;
        a = wcstol(line + 1, &x, 10);
        if (*x != L'}' || x[1] != L'{') continue;
        b = wcstol(x + 2, &y, 10);
        if (*y != L'}') continue;
        t = y + 1;
        if (a == 1 && b == 1) { double f = wcstod(t, NULL); if (f > 1.0 && f < 100.0) fps = f; continue; }
        while (*t == L'{') { while (*t && *t != L'}') t++; if (*t) t++; }       /* {y:i} style codes */
        for (i = 0; t[i]; i++) if (t[i] == L'|') t[i] = L' ';
        SubClean(t);
        if (t[0]) SubAdd((DWORD)((double)a * 1000.0 / fps), (DWORD)((double)b * 1000.0 / fps), t);
    }
}

static void SubParseViewer(wchar_t *s)           /* SubViewer: "00:00:20.00,00:00:24.40" then the text, [br] = new line */
{
    wchar_t *p = s;
    while (*p) {
        wchar_t *line = p, *e = wcschr(p, L'\n'), *c;
        if (e) { *e = 0; p = e + 1; } else p = line + wcslen(line);
        while (*line == L' ' || *line == L'\t' || *line == 0xFEFF) line++;
        c = wcschr(line, L',');
        if (!c || !(line[0] >= L'0' && line[0] <= L'9') || !wcschr(line, L':')) continue;
        {
            long a, b;
            *c = 0;
            a = SubTime(line);
            b = SubTime(c + 1);
            if (a < 0 || b < 0) continue;
            {
                wchar_t acc[2048];
                size_t n = 0;
                acc[0] = 0;
                while (*p) {
                    wchar_t *l2 = p, *t, *br;
                    int blank = 1;
                    e = wcschr(p, L'\n');
                    if (e) { *e = 0; p = e + 1; } else p = l2 + wcslen(l2);
                    for (t = l2; *t; t++) if (*t != L' ' && *t != L'\t' && *t != L'\r') { blank = 0; break; }
                    if (blank) break;
                    while ((br = (wchar_t *)WFindI(l2, L"[br]")) != NULL) { br[0] = L' '; wcscpy(br + 1, br + 4); }
                    if (n + wcslen(l2) + 2 < 2048) { wcscpy(acc + n, l2); n += wcslen(l2); acc[n++] = L' '; acc[n] = 0; }
                }
                SubClean(acc);
                if (acc[0]) SubAdd((DWORD)a, (DWORD)b, acc);
            }
        }
    }
}

static void SubParseSami(wchar_t *s)
{
    const wchar_t *q = WFindI(s, L"<sync");
    wchar_t cls[40] = L"";
    wchar_t *pend = NULL;
    long pendStart = 0;
    while (q) {
        const wchar_t *tagEnd = wcschr(q, L'>'), *st, *next;
        long ms = 0;
        wchar_t *seg;
        size_t len;
        if (!tagEnd) break;
        st = WFindI(q, L"start=");
        if (st && st < tagEnd) ms = wcstol(st + 6 + (st[6] == L'"' ? 1 : 0), NULL, 10);
        next = WFindI(tagEnd + 1, L"<sync");
        len = next ? (size_t)(next - (tagEnd + 1)) : wcslen(tagEnd + 1);
        seg = (wchar_t *)malloc((len + 1) * sizeof(wchar_t));
        if (!seg) break;
        memcpy(seg, tagEnd + 1, len * sizeof(wchar_t));
        seg[len] = 0;
        {
            const wchar_t *pc = WFindI(seg, L"class=");     /* keep one language only */
            int keep = 1;
            if (pc) {
                wchar_t name[40];
                size_t k = 0;
                pc += 6;
                if (*pc == L'"' || *pc == L'\'') pc++;
                while (*pc && *pc != L'>' && *pc != L' ' && *pc != L'"' && *pc != L'\'' && k < 39) name[k++] = *pc++;
                name[k] = 0;
                if (!cls[0]) wcscpy(cls, name);
                else if (_wcsicmp(cls, name)) keep = 0;
            }
            if (keep) {
                SubClean(seg);
                if (pend) { if (pend[0]) SubAdd((DWORD)pendStart, (DWORD)ms, pend); free(pend); pend = NULL; }
                if (seg[0]) { pend = seg; pendStart = ms; seg = NULL; }
            }
        }
        free(seg);
        q = next;
    }
    if (pend) { if (pend[0]) SubAdd((DWORD)pendStart, (DWORD)pendStart + 4000, pend); free(pend); }
}

/* look at the content, not the file name: the format is recognised from the text itself */
static void SubParseAny(wchar_t *s)
{
    wchar_t *p = s;
    while (*p == 0xFEFF || *p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') p++;
    if (wcsstr(p, L"-->")) SubParse(p);
    else if (WFindI(p, L"[Events]") || WFindI(p, L"Dialogue:")) SubParseAss(p);
    else if (WFindI(p, L"<sami") || WFindI(p, L"<sync")) SubParseSami(p);
    else if (*p == L'{') SubParseMicro(p, 23.976);
    else SubParseViewer(p);
}

/* read a text file as UTF-8 / UTF-16 / local code page */
static wchar_t *ReadTextFile(const wchar_t *path)
{
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    DWORD sz, got = 0;
    unsigned char *raw;
    wchar_t *w = NULL;
    if (f == INVALID_HANDLE_VALUE) return NULL;
    sz = GetFileSize(f, NULL);
    if (sz == INVALID_FILE_SIZE || sz > 20u * 1024u * 1024u) { CloseHandle(f); return NULL; }
    raw = (unsigned char *)malloc((size_t)sz + 4);
    if (!raw) { CloseHandle(f); return NULL; }
    if (!ReadFile(f, raw, sz, &got, NULL)) got = 0;
    CloseHandle(f);
    raw[got] = raw[got + 1] = raw[got + 2] = raw[got + 3] = 0;
    if (got >= 2 && raw[0] == 0xFF && raw[1] == 0xFE) {                 /* UTF-16 little endian */
        w = (wchar_t *)malloc(got + 4);
        if (w) { memcpy(w, raw + 2, got - 2); w[(got - 2) / 2] = 0; }
    } else if (got >= 2 && raw[0] == 0xFE && raw[1] == 0xFF) {          /* UTF-16 big endian */
        size_t i, n = (got - 2) / 2;
        w = (wchar_t *)malloc(got + 4);
        if (w) { for (i = 0; i < n; i++) w[i] = (wchar_t)((raw[2 + 2 * i] << 8) | raw[3 + 2 * i]); w[n] = 0; }
    } else {
        const char *src = (const char *)raw;
        int n;
        UINT cp = CP_UTF8;
        if (got >= 3 && raw[0] == 0xEF && raw[1] == 0xBB && raw[2] == 0xBF) src += 3;
        n = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, src, -1, NULL, 0);
        if (n <= 0) { cp = CP_ACP; n = MultiByteToWideChar(cp, 0, src, -1, NULL, 0); }
        if (n > 0) {
            w = (wchar_t *)malloc((size_t)n * sizeof(wchar_t));
            if (w) MultiByteToWideChar(cp, cp == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0, src, -1, w, n);
        }
    }
    free(raw);
    return w;
}

static unsigned SubHash(const wchar_t *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++) { h ^= (unsigned)(*s | 0x20); h *= 16777619u; }
    return h;
}

static void SubIni(wchar_t *ini, size_t n)
{
    IniPath(ini, n);
}

static void SubRemember(const wchar_t *video, const wchar_t *subfile)     /* subfile NULL = forget */
{
    wchar_t ini[MAX_PATH + 40], key[24];
    SubIni(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    Fmt(key, 24, L"f%08X", SubHash(video));
    WritePrivateProfileStringW(L"subfile", key, subfile, ini);
}

static int SubLoadFile(const wchar_t *path)
{
    wchar_t *txt = ReadTextFile(path);
    SubClear();
    if (!txt) return 0;
    SubParseAny(txt);
    free(txt);
    if (gCueN > 1) qsort(gCue, (size_t)gCueN, sizeof(Cue), CueCmp);
    if (gCueN > 0) Fmt(gSubFile, 1024, L"%ls", path);
    Layout();
    return gCueN;
}


/* ====================================================================== SUBTITLES BUILT INTO THE VIDEO (MKV / WebM)
 * When a video has no subtitle file, its own text subtitle track (SRT, ASS/SSA, WebVTT inside the Matroska file) is read
 * by the player itself, in the background, and then shown and read aloud exactly like a subtitle file.
 * The English track is preferred, "forced" tracks last. Picture subtitles (PGS, VobSub) are not text and cannot be read. */
#define WM_EMBSUB (WM_APP + 77)

typedef struct { LONG token; int n, cap; Cue *c; wchar_t label[80]; } EmbRes;
typedef struct { wchar_t path[MAX_PATH + 8]; LONG token; } EmbJob;
typedef struct { HANDLE h; LONGLONG size, win; DWORD n; unsigned char buf[8192]; } MkvRd;
typedef struct { LONGLONG num; int type, def, forced; char codec[40], lang[12], name[80]; } MkvTr;

static int MkvAt(MkvRd *r, LONGLONG off, unsigned char *dst, DWORD n)
{
    LARGE_INTEGER li;
    DWORD got = 0;
    if (off < 0 || off + n > r->size) return 0;
    if (n > sizeof(r->buf)) {
        li.QuadPart = off;
        if (!SetFilePointerEx(r->h, li, NULL, FILE_BEGIN)) return 0;
        return ReadFile(r->h, dst, n, &got, NULL) && got == n;
    }
    if (!(off >= r->win && off + n <= r->win + r->n)) {
        li.QuadPart = off;
        if (!SetFilePointerEx(r->h, li, NULL, FILE_BEGIN)) return 0;
        if (!ReadFile(r->h, r->buf, sizeof(r->buf), &got, NULL) || got < n) return 0;
        r->win = off;
        r->n = got;
    }
    memcpy(dst, r->buf + (off - r->win), n);
    return 1;
}

/* one EBML element header at pos: id, size (-1 = unknown) and where the data starts */
static int MkvHdr(MkvRd *r, LONGLONG pos, unsigned *id, LONGLONG *size, LONGLONG *data)
{
    unsigned char b[16], m;
    DWORD avail = (pos + 16 <= r->size) ? 16 : (DWORD)(r->size - pos);
    int l = 1, sl = 1, i;
    unsigned long long v;
    if (pos < 0 || pos >= r->size || avail < 2 || !MkvAt(r, pos, b, avail)) return 0;
    m = 0x80;
    while (l <= 4 && !(b[0] & m)) { m >>= 1; l++; }
    if (l > 4) return 0;
    *id = 0;
    for (i = 0; i < l; i++) *id = (*id << 8) | b[i];
    if (l >= (int)avail) return 0;
    m = 0x80;
    while (sl <= 8 && !(b[l] & m)) { m >>= 1; sl++; }
    if (sl > 8 || l + sl > (int)avail) return 0;
    v = (unsigned long long)(b[l] & (0xFF >> sl));
    for (i = 1; i < sl; i++) v = (v << 8) | b[l + i];
    *size = (v == ((1ULL << (7 * sl)) - 1)) ? -1 : (LONGLONG)v;
    *data = pos + l + sl;
    return 1;
}

static unsigned long long MkvUint(MkvRd *r, LONGLONG pos, LONGLONG size)
{
    unsigned char b[8];
    unsigned long long v = 0;
    int i;
    if (size < 1 || size > 8 || !MkvAt(r, pos, b, (DWORD)size)) return 0;
    for (i = 0; i < size; i++) v = (v << 8) | b[i];
    return v;
}

static double MkvFloat(MkvRd *r, LONGLONG pos, LONGLONG size)
{
    unsigned char b[8];
    if (size == 4 && MkvAt(r, pos, b, 4)) {
        unsigned u = ((unsigned)b[0] << 24) | ((unsigned)b[1] << 16) | ((unsigned)b[2] << 8) | b[3];
        float f;
        memcpy(&f, &u, 4);
        return f;
    }
    if (size == 8 && MkvAt(r, pos, b, 8)) {
        unsigned long long u = 0;
        double d;
        int i;
        for (i = 0; i < 8; i++) u = (u << 8) | b[i];
        memcpy(&d, &u, 8);
        return d;
    }
    return 0;
}

static void MkvStr(MkvRd *r, LONGLONG pos, LONGLONG size, char *out, size_t n)
{
    DWORD k = (size < 0 || size >= (LONGLONG)n) ? (DWORD)(n - 1) : (DWORD)size;
    out[0] = 0;
    if (k && MkvAt(r, pos, (unsigned char *)out, k)) out[k] = 0;
    else out[0] = 0;
}

static void EmbAdd(EmbRes *res, DWORD a, DWORD b, const wchar_t *text)
{
    if (res->n >= res->cap) {
        int nc = res->cap ? res->cap * 2 : 1024;
        Cue *np = (Cue *)realloc(res->c, (size_t)nc * sizeof(Cue));
        if (!np) return;
        res->c = np;
        res->cap = nc;
    }
    res->c[res->n].start = a;
    res->c[res->n].end = b;
    res->c[res->n].text = _wcsdup(text);
    if (res->c[res->n].text) res->n++;
}

static int EmbTrackScore(const MkvTr *t)
{
    int sc = 5;
    if (!_stricmp(t->lang, "eng") || !_stricmp(t->lang, "en") || !strncmp(t->lang, "en-", 3)) sc = 0;
    else if (!t->lang[0] || !_stricmp(t->lang, "und")) sc = 3;
    if (t->forced) sc += 20;
    if (strstr(t->name, "orced") || strstr(t->name, "igns")) sc += 10;
    if (t->def) sc -= 1;
    return sc;
}

static const wchar_t *EmbLangName(const char *l)
{
    if (!_stricmp(l, "eng") || !_strnicmp(l, "en", 2)) return L"English";
    if (!_stricmp(l, "spa")) return L"Spanish";
    if (!_stricmp(l, "fre") || !_stricmp(l, "fra")) return L"French";
    if (!_stricmp(l, "ger") || !_stricmp(l, "deu")) return L"German";
    if (!_stricmp(l, "ita")) return L"Italian";
    if (!_stricmp(l, "por")) return L"Portuguese";
    if (!_stricmp(l, "rus")) return L"Russian";
    if (!_stricmp(l, "jpn")) return L"Japanese";
    if (!_stricmp(l, "kor")) return L"Korean";
    if (!_stricmp(l, "chi") || !_stricmp(l, "zho")) return L"Chinese";
    if (!_stricmp(l, "hin")) return L"Hindi";
    if (!_stricmp(l, "tam")) return L"Tamil";
    if (!_stricmp(l, "ara")) return L"Arabic";
    return NULL;
}

/* common end of every reader: order the lines, give every line an end, hand the result to the window */
static void EmbFinish(EmbJob *job, EmbRes *res)
{
    int i;
    if (res && res->n > 0 && job->token == gEmbToken && hMain) {
        qsort(res->c, (size_t)res->n, sizeof(Cue), CueCmp);
        for (i = 0; i < res->n; i++)                               /* a line without a length ends at the next line, at most 5 s */
            if (res->c[i].end <= res->c[i].start) {
                DWORD e = res->c[i].start + 5000;
                if (i + 1 < res->n && res->c[i + 1].start < e) e = res->c[i + 1].start;
                res->c[i].end = e > res->c[i].start ? e : res->c[i].start + 1000;
            }
        if (PostMessageW(hMain, WM_EMBSUB, 0, (LPARAM)res)) res = NULL;
    }
    if (res) {
        for (i = 0; i < res->n; i++) free(res->c[i].text);
        free(res->c);
        free(res);
    }
    free(job);
}

static void EmbLabel(EmbRes *res, const char *lang)
{
    const wchar_t *ln = EmbLangName(lang);
    if (ln) Fmt(res->label, 80, L"[inside the video] %ls subtitles", ln);
    else if (lang[0] && _stricmp(lang, "und")) Fmt(res->label, 80, L"[inside the video] subtitles (%hs)", lang);
    else Fmt(res->label, 80, L"[inside the video] subtitles");
}

static MkvRd *EmbOpenFile(const wchar_t *path)
{
    MkvRd *r = (MkvRd *)calloc(1, sizeof(MkvRd));
    LARGE_INTEGER sz;
    if (!r) return NULL;
    r->h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (r->h == INVALID_HANDLE_VALUE || !GetFileSizeEx(r->h, &sz)) {
        if (r->h != INVALID_HANDLE_VALUE) CloseHandle(r->h);
        free(r);
        return NULL;
    }
    r->size = sz.QuadPart;
    return r;
}

static void EmbCloseFile(MkvRd *r)
{
    if (!r) return;
    if (r->h && r->h != INVALID_HANDLE_VALUE) CloseHandle(r->h);
    free(r);
}

/* text of a subtitle sample: UTF-8, UTF-16 with a byte order mark, or the local code page */
static wchar_t *EmbText(const unsigned char *b, size_t n)
{
    wchar_t *w;
    int wn;
    size_t i;
    if (n >= 2 && ((b[0] == 0xFE && b[1] == 0xFF) || (b[0] == 0xFF && b[1] == 0xFE))) {
        size_t cnt = (n - 2) / 2;
        w = (wchar_t *)malloc((cnt + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        for (i = 0; i < cnt; i++)
            w[i] = (b[0] == 0xFE) ? (wchar_t)((b[2 + 2 * i] << 8) | b[3 + 2 * i]) : (wchar_t)((b[3 + 2 * i] << 8) | b[2 + 2 * i]);
        w[cnt] = 0;
        return w;
    }
    wn = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)b, (int)n, NULL, 0);
    if (wn > 0) {
        w = (wchar_t *)malloc(((size_t)wn + 1) * sizeof(wchar_t));
        if (!w) return NULL;
        MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)b, (int)n, w, wn);
        w[wn] = 0;
        return w;
    }
    wn = MultiByteToWideChar(CP_ACP, 0, (const char *)b, (int)n, NULL, 0);
    if (wn <= 0) return NULL;
    w = (wchar_t *)malloc(((size_t)wn + 1) * sizeof(wchar_t));
    if (!w) return NULL;
    MultiByteToWideChar(CP_ACP, 0, (const char *)b, (int)n, w, wn);
    w[wn] = 0;
    return w;
}

/* ---- MP4 / M4V / MOV / 3GP: text tracks "tx3g" (mov_text) and "wvtt" (WebVTT) */
static unsigned B32(const unsigned char *p) { return ((unsigned)p[0] << 24) | ((unsigned)p[1] << 16) | ((unsigned)p[2] << 8) | p[3]; }
static unsigned long long B64(const unsigned char *p) { return ((unsigned long long)B32(p) << 32) | B32(p + 4); }

static int Mp4Next(const unsigned char **pp, const unsigned char *end, char *type, const unsigned char **body, const unsigned char **bend)
{
    const unsigned char *q = *pp;
    unsigned long long sz;
    int hdr = 8;
    if (end - q < 8) return 0;
    sz = B32(q);
    memcpy(type, q + 4, 4);
    if (sz == 1) { if (end - q < 16) return 0; sz = B64(q + 8); hdr = 16; }
    else if (sz == 0) sz = (unsigned long long)(end - q);
    if (sz < (unsigned long long)hdr || sz > (unsigned long long)(end - q)) return 0;
    *body = q + hdr;
    *bend = q + sz;
    *pp = q + sz;
    return 1;
}

static const unsigned char *Mp4Child(const unsigned char *p, const unsigned char *end, const char *type, const unsigned char **cend)
{
    const unsigned char *q = p, *b, *e;
    char t[4];
    while (Mp4Next(&q, end, t, &b, &e)) if (!memcmp(t, type, 4)) { *cend = e; return b; }
    return NULL;
}

typedef struct { const unsigned char *stbl, *stblEnd; unsigned timescale; char lang[4]; int kind; } Mp4Tr;

static void Mp4Sample(EmbRes *res, int kind, const unsigned char *d, size_t n, DWORD a, DWORD b)
{
    wchar_t *w = NULL;
    if (kind == 1) {                                         /* tx3g: 16-bit length, then the text */
        size_t tl;
        if (n < 2) return;
        tl = ((size_t)d[0] << 8) | d[1];
        if (tl == 0) return;                                 /* empty sample: nothing is shown */
        if (tl > n - 2) tl = n - 2;
        w = EmbText(d + 2, tl);
    } else {                                                 /* wvtt: boxes "vttc" > "payl" */
        const unsigned char *q = d, *end = d + n, *bd, *be;
        char t[4];
        wchar_t acc[1024];
        size_t used = 0;
        acc[0] = 0;
        while (Mp4Next(&q, end, t, &bd, &be)) {
            if (!memcmp(t, "vttc", 4)) {
                const unsigned char *q2 = bd, *b2, *e2;
                char t2[4];
                while (Mp4Next(&q2, be, t2, &b2, &e2)) {
                    if (!memcmp(t2, "payl", 4) && e2 > b2) {
                        wchar_t *x = EmbText(b2, (size_t)(e2 - b2));
                        if (x) {
                            size_t xl = wcslen(x);
                            if (used + xl + 2 < 1024) { wcscpy(acc + used, x); used += xl; acc[used++] = L' '; acc[used] = 0; }
                            free(x);
                        }
                    }
                }
            }
        }
        if (acc[0]) w = _wcsdup(acc);
    }
    if (!w) return;
    SubClean(w);
    if (w[0]) EmbAdd(res, a, b, w);
    free(w);
}

static void Mp4Extract(MkvRd *r, const Mp4Tr *t, EmbRes *res, LONG token)
{
    const unsigned char *stsz, *sze, *stts, *stte, *stsc, *scse, *co, *coe;
    unsigned nS, fixed, nE, nC, nCh, sample = 0, chunk, sIdx = 0, e = 0;
    unsigned long long dts = 0;
    unsigned sLeft;
    int co64 = 0;
    stsz = Mp4Child(t->stbl, t->stblEnd, "stsz", &sze);
    stts = Mp4Child(t->stbl, t->stblEnd, "stts", &stte);
    stsc = Mp4Child(t->stbl, t->stblEnd, "stsc", &scse);
    co = Mp4Child(t->stbl, t->stblEnd, "stco", &coe);
    if (!co) { co = Mp4Child(t->stbl, t->stblEnd, "co64", &coe); co64 = 1; }
    if (!stsz || !stts || !stsc || !co || sze - stsz < 12 || stte - stts < 8 || scse - stsc < 8 || coe - co < 8 || !t->timescale) return;
    fixed = B32(stsz + 4);
    nS = B32(stsz + 8);
    nE = B32(stts + 4);
    nC = B32(stsc + 4);
    nCh = B32(co + 4);
    if (!nE || !nC) return;
    if ((!fixed && (unsigned long long)12 + 4ULL * nS > (unsigned long long)(sze - stsz)) ||
        8 + 8ULL * nE > (unsigned long long)(stte - stts) || 8 + 12ULL * nC > (unsigned long long)(scse - stsc) ||
        8ULL + (co64 ? 8ULL : 4ULL) * nCh > (unsigned long long)(coe - co)) return;
    sLeft = B32(stts + 8);
    for (chunk = 1; chunk <= nCh && sample < nS; chunk++) {
        unsigned spc, k;
        unsigned long long off;
        if (token != gEmbToken) return;
        while (e + 1 < nC && B32(stsc + 8 + 12 * (e + 1)) <= chunk) e++;
        spc = B32(stsc + 8 + 12 * e + 4);
        off = co64 ? B64(co + 8 + 8 * (chunk - 1)) : B32(co + 8 + 4 * (chunk - 1));
        for (k = 0; k < spc && sample < nS; k++, sample++) {
            unsigned size = fixed ? fixed : B32(stsz + 12 + 4 * sample), delta;
            while (sLeft == 0 && sIdx + 1 < nE) { sIdx++; sLeft = B32(stts + 8 + 8 * sIdx); }
            delta = B32(stts + 8 + 8 * sIdx + 4);
            if (size > 0 && size < 65536) {
                unsigned char *buf = (unsigned char *)malloc(size + 2);
                if (buf && MkvAt(r, (LONGLONG)off, buf, size))
                    Mp4Sample(res, t->kind, buf, size, (DWORD)(dts * 1000ULL / t->timescale), (DWORD)((dts + delta) * 1000ULL / t->timescale));
                free(buf);
            }
            off += size;
            dts += delta;
            if (sLeft) sLeft--;
        }
    }
}

static DWORD WINAPI Mp4Thread(LPVOID param)
{
    EmbJob *job = (EmbJob *)param;
    EmbRes *res = (EmbRes *)calloc(1, sizeof(EmbRes));
    MkvRd *r = EmbOpenFile(job->path);
    unsigned char *moov = NULL;
    if (res) res->token = job->token;
    if (r && res) {
        LONGLONG pos = 0;
        size_t msz = 0;
        while (pos + 8 <= r->size) {                           /* top-level boxes: find "moov", skip "mdat" */
            unsigned char h[16];
            unsigned long long sz;
            int hdr = 8;
            if (!MkvAt(r, pos, h, 8)) break;
            sz = B32(h);
            if (sz == 1) { if (!MkvAt(r, pos, h, 16)) break; sz = B64(h + 8); hdr = 16; }
            else if (sz == 0) sz = (unsigned long long)(r->size - pos);
            if (sz < (unsigned long long)hdr) break;
            if (!memcmp(h + 4, "moov", 4)) {
                if (sz - hdr > 200ull * 1024 * 1024 || pos + (LONGLONG)sz > r->size) break;
                msz = (size_t)(sz - hdr);
                moov = (unsigned char *)malloc(msz + 16);
                if (moov && !MkvAt(r, pos + hdr, moov, (DWORD)msz)) { free(moov); moov = NULL; }
                break;
            }
            pos += (LONGLONG)sz;
        }
        if (moov) {
            const unsigned char *q = moov, *end = moov + msz, *b, *be;
            char t[4];
            Mp4Tr best;
            int bestSc = 1000, have = 0;
            memset(&best, 0, sizeof(best));
            while (Mp4Next(&q, end, t, &b, &be)) {
                const unsigned char *mdia, *mdiaE, *hdlr, *hdlrE, *mdhd, *mdhdE, *minf, *minfE, *stbl, *stblE, *stsd, *stsdE;
                Mp4Tr c;
                MkvTr mt;
                int kind = 0;
                if (memcmp(t, "trak", 4)) continue;
                mdia = Mp4Child(b, be, "mdia", &mdiaE);
                if (!mdia) continue;
                hdlr = Mp4Child(mdia, mdiaE, "hdlr", &hdlrE);
                mdhd = Mp4Child(mdia, mdiaE, "mdhd", &mdhdE);
                minf = Mp4Child(mdia, mdiaE, "minf", &minfE);
                if (!hdlr || !mdhd || !minf || hdlrE - hdlr < 12) continue;
                if (memcmp(hdlr + 8, "sbtl", 4) && memcmp(hdlr + 8, "text", 4) && memcmp(hdlr + 8, "subt", 4)) continue;
                stbl = Mp4Child(minf, minfE, "stbl", &stblE);
                if (!stbl) continue;
                stsd = Mp4Child(stbl, stblE, "stsd", &stsdE);
                if (!stsd || stsdE - stsd < 16) continue;
                if (!memcmp(stsd + 12, "tx3g", 4)) kind = 1;
                else if (!memcmp(stsd + 12, "wvtt", 4)) kind = 2;
                else continue;                                   /* other kinds (picture, TTML, QuickTime text) are not read */
                memset(&c, 0, sizeof(c));
                c.stbl = stbl; c.stblEnd = stblE; c.kind = kind;
                if (mdhd[0] == 1 && mdhdE - mdhd >= 34) { c.timescale = B32(mdhd + 20); }
                else if (mdhdE - mdhd >= 22) { c.timescale = B32(mdhd + 12); }
                if (!c.timescale) continue;
                {
                    unsigned lg = (mdhd[0] == 1) ? (((unsigned)mdhd[32] << 8) | mdhd[33]) : (((unsigned)mdhd[20] << 8) | mdhd[21]);
                    c.lang[0] = (char)(((lg >> 10) & 31) + 0x60);
                    c.lang[1] = (char)(((lg >> 5) & 31) + 0x60);
                    c.lang[2] = (char)((lg & 31) + 0x60);
                    c.lang[3] = 0;
                    if (lg == 0 || lg == 0x7FFF) strcpy(c.lang, "und");
                }
                memset(&mt, 0, sizeof(mt));
                strcpy(mt.lang, c.lang);
                if (EmbTrackScore(&mt) < bestSc) { bestSc = EmbTrackScore(&mt); best = c; have = 1; }
            }
            if (have) {
                Mp4Extract(r, &best, res, job->token);
                if (res->n > 0) EmbLabel(res, best.lang);
            }
        }
    }
    free(moov);
    EmbCloseFile(r);
    EmbFinish(job, res);
    return 0;
}

/* ---- AVI: text streams ("txts"), chunks "NNtx". Best effort: rare, and written in several ways by different tools */
typedef struct { int text; unsigned scale, rate; unsigned long count; } AviSt;

static void AviAdd(EmbRes *res, AviSt *st, wchar_t *w)
{
    wchar_t *arrow, *br, *txt = w;
    long a = -1, b = -1;
    if ((arrow = wcsstr(w, L"-->")) != NULL) {                    /* an SRT-style block */
        wchar_t *ls = arrow, *nl;
        while (ls > w && ls[-1] != L'\n') ls--;
        *arrow = 0;
        a = SubTime(ls);
        b = SubTime(arrow + 3);
        nl = wcschr(arrow + 3, L'\n');
        txt = nl ? nl + 1 : arrow + wcslen(arrow + 3) + 3;
    } else if ((br = wcschr(w, L'[')) != NULL && wcschr(br, L']') && wcschr(br, L'-')) {     /* [00:00:01.000-00:00:03.500] */
        wchar_t *dash = wcschr(br, L'-'), *close = wcschr(br, L']');
        if (dash < close) {
            *dash = 0;
            *close = 0;
            a = SubTime(br + 1);
            b = SubTime(dash + 1);
            txt = close + 1;
        }
    }
    if (a < 0) {                                                  /* no time in the text: the position of the chunk in the stream */
        a = (long)((unsigned long long)st->count * 1000ULL * st->scale / (st->rate ? st->rate : 1));
        b = 0;
    }
    SubClean(txt);
    if (txt[0]) EmbAdd(res, (DWORD)a, (DWORD)(b > a ? b : 0), txt);
}

static DWORD WINAPI AviThread(LPVOID param)
{
    EmbJob *job = (EmbJob *)param;
    EmbRes *res = (EmbRes *)calloc(1, sizeof(EmbRes));
    MkvRd *r = EmbOpenFile(job->path);
    AviSt st[100];
    int strIdx = -1, haveText = 0;
    LONGLONG pos = 0;
    memset(st, 0, sizeof(st));
    if (res) res->token = job->token;
    if (r && res) {
        while (pos + 8 <= r->size) {
            unsigned char h[12];
            unsigned sz;
            LONGLONG next;
            if (job->token != gEmbToken) break;
            if (!MkvAt(r, pos, h, 8)) break;
            sz = (unsigned)h[4] | ((unsigned)h[5] << 8) | ((unsigned)h[6] << 16) | ((unsigned)h[7] << 24);
            next = pos + 8 + (LONGLONG)sz + (LONGLONG)(sz & 1);
            if (!memcmp(h, "RIFF", 4) || !memcmp(h, "LIST", 4)) {
                if (!MkvAt(r, pos, h, 12)) break;
                if (!memcmp(h, "RIFF", 4) || !memcmp(h + 8, "hdrl", 4) || !memcmp(h + 8, "strl", 4) ||
                    !memcmp(h + 8, "movi", 4) || !memcmp(h + 8, "rec ", 4)) {
                    if (!memcmp(h + 8, "movi", 4) && !haveText) break;      /* no text stream: do not scan the pictures */
                    pos += 12;
                    continue;
                }
            } else if (!memcmp(h, "strh", 4)) {
                unsigned char sh[40];
                strIdx++;
                if (strIdx < 100 && sz >= 36 && MkvAt(r, pos + 8, sh, 36) && !memcmp(sh, "txts", 4)) {
                    st[strIdx].text = 1;
                    st[strIdx].scale = (unsigned)sh[20] | ((unsigned)sh[21] << 8) | ((unsigned)sh[22] << 16) | ((unsigned)sh[23] << 24);
                    st[strIdx].rate = (unsigned)sh[24] | ((unsigned)sh[25] << 8) | ((unsigned)sh[26] << 16) | ((unsigned)sh[27] << 24);
                    if (!st[strIdx].scale) st[strIdx].scale = 1;
                    haveText = 1;
                }
            } else if (h[2] == 't' && h[3] == 'x' && h[0] >= '0' && h[0] <= '9' && h[1] >= '0' && h[1] <= '9') {
                int idx = (h[0] - '0') * 10 + (h[1] - '0');
                if (idx < 100 && st[idx].text && sz > 0 && sz < 65536) {
                    unsigned char *buf = (unsigned char *)malloc(sz + 2);
                    if (buf && MkvAt(r, pos + 8, buf, sz)) {
                        wchar_t *w = EmbText(buf, sz);
                        if (w) { AviAdd(res, &st[idx], w); free(w); }
                    }
                    free(buf);
                    st[idx].count++;
                }
            }
            pos = next;
        }
        if (res->n > 0) EmbLabel(res, "und");
    }
    EmbCloseFile(r);
    EmbFinish(job, res);
    return 0;
}

static DWORD WINAPI EmbThread(LPVOID param)
{
    EmbJob *job = (EmbJob *)param;
    MkvRd *r = (MkvRd *)calloc(1, sizeof(MkvRd));
    MkvTr tr[32];
    int ntr = 0, chosen = -1, inTracks = 0, picked = 0, isAss = 0, lastCue = -1, i;
    LONGLONG pos = 0, scale = 1000000, clusterTc = 0, durBefore = -1;
    EmbRes *res = (EmbRes *)calloc(1, sizeof(EmbRes));
    if (!r || !res) goto done;
    res->token = job->token;
    r->h = CreateFileW(job->path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (r->h == INVALID_HANDLE_VALUE) goto done;
    {
        LARGE_INTEGER sz;
        if (!GetFileSizeEx(r->h, &sz)) goto done;
        r->size = sz.QuadPart;
    }
    memset(tr, 0, sizeof(tr));
    while (pos < r->size) {
        unsigned id;
        LONGLONG size, data;
        if (job->token != gEmbToken) goto done;                   /* another video was opened meanwhile */
        if (!MkvHdr(r, pos, &id, &size, &data)) break;
        switch (id) {
        case 0x1A45DFA3: break;                                    /* EBML header: skip */
        case 0x18538067: pos = data; continue;                     /* Segment: go inside */
        case 0x1654AE6B: inTracks = 1; pos = data; continue;       /* Tracks */
        case 0xAE:                                                 /* TrackEntry */
            if (inTracks && ntr < 32) { memset(&tr[ntr], 0, sizeof(MkvTr)); ntr++; }
            pos = data; continue;
        case 0x2AD7B1: scale = (LONGLONG)MkvUint(r, data, size); if (scale <= 0) scale = 1000000; break;
        case 0xD7: if (inTracks && ntr) tr[ntr - 1].num = (LONGLONG)MkvUint(r, data, size); break;
        case 0x83: if (inTracks && ntr) tr[ntr - 1].type = (int)MkvUint(r, data, size); break;
        case 0x86: if (inTracks && ntr) MkvStr(r, data, size, tr[ntr - 1].codec, sizeof(tr[0].codec)); break;
        case 0x22B59C: if (inTracks && ntr) MkvStr(r, data, size, tr[ntr - 1].lang, sizeof(tr[0].lang)); break;
        case 0x22B59D: if (inTracks && ntr) MkvStr(r, data, size, tr[ntr - 1].lang, sizeof(tr[0].lang)); break;
        case 0x536E: if (inTracks && ntr) MkvStr(r, data, size, tr[ntr - 1].name, sizeof(tr[0].name)); break;
        case 0x88: if (inTracks && ntr) tr[ntr - 1].def = (int)MkvUint(r, data, size); break;
        case 0x55AA: if (inTracks && ntr) tr[ntr - 1].forced = (int)MkvUint(r, data, size); break;
        case 0x1F43B675:                                           /* Cluster: go inside */
            if (!picked) {                                         /* all tracks are known now: choose the subtitle track */
                int best = 1000;
                picked = 1;
                inTracks = 0;
                for (i = 0; i < ntr; i++) {
                    if (tr[i].type != 17) continue;
                    if (strncmp(tr[i].codec, "S_TEXT/", 7)) continue;         /* picture subtitles cannot be read */
                    if (EmbTrackScore(&tr[i]) < best) { best = EmbTrackScore(&tr[i]); chosen = i; }
                }
                if (chosen < 0) goto done;                         /* no text subtitle: do not scan the whole file */
                isAss = (!strcmp(tr[chosen].codec, "S_TEXT/ASS") || !strcmp(tr[chosen].codec, "S_TEXT/SSA"));
            }
            pos = data;
            continue;
        case 0xE7: clusterTc = (LONGLONG)MkvUint(r, data, size); break;
        case 0xA0: durBefore = -1; lastCue = -1; pos = data; continue;       /* BlockGroup */
        case 0x9B:                                                           /* BlockDuration */
            if (chosen >= 0) {
                LONGLONG d = (LONGLONG)MkvUint(r, data, size);
                if (lastCue >= 0 && lastCue < res->n) res->c[lastCue].end = res->c[lastCue].start + (DWORD)(d * scale / 1000000);
                else durBefore = d;
            }
            break;
        case 0xA3:
        case 0xA1:                                                 /* SimpleBlock / Block */
            if (chosen >= 0 && size > 4) {
                unsigned char hd[4];
                if (MkvAt(r, data, hd, 4)) {
                    int tl = 1;
                    unsigned char m = 0x80;
                    LONGLONG tn;
                    while (tl <= 2 && !(hd[0] & m)) { m >>= 1; tl++; }
                    tn = hd[0] & (0xFF >> tl);
                    if (tl == 2) tn = (tn << 8) | hd[1];
                    if (tl <= 2 && tn == tr[chosen].num) {
                        unsigned char h3[3];
                        if (MkvAt(r, data + tl, h3, 3) && !(h3[2] & 0x06) && size - tl - 3 > 0 && size - tl - 3 < 65536) {
                            short rel = (short)((h3[0] << 8) | h3[1]);
                            LONGLONG t = clusterTc + rel, dl = size - tl - 3;
                            unsigned char *raw = (unsigned char *)malloc((size_t)dl + 2);
                            lastCue = -1;
                            if (raw && MkvAt(r, data + tl + 3, raw, (DWORD)dl)) {
                                int wn;
                                wchar_t *w;
                                raw[dl] = raw[dl + 1] = 0;
                                wn = MultiByteToWideChar(CP_UTF8, 0, (const char *)raw, -1, NULL, 0);
                                w = wn > 0 ? (wchar_t *)malloc((size_t)wn * sizeof(wchar_t)) : NULL;
                                if (w && MultiByteToWideChar(CP_UTF8, 0, (const char *)raw, -1, w, wn) > 0) {
                                    wchar_t *txt = w;
                                    if (isAss) {                              /* ReadOrder,Layer,Style,Name,MarginL,MarginR,MarginV,Effect,Text */
                                        int commas = 0;
                                        while (*txt && commas < 8) { if (*txt == L',') commas++; txt++; }
                                    }
                                    if (!(isAss && (wcsstr(txt, L"\\p1") || wcsstr(txt, L"\\p2")))) {
                                        size_t o = 0, k;
                                        for (k = 0; txt[k]; k++) {
                                            if (txt[k] == L'\\' && (txt[k + 1] == L'N' || txt[k + 1] == L'n' || txt[k + 1] == L'h')) { txt[o++] = L' '; k++; }
                                            else txt[o++] = txt[k];
                                        }
                                        txt[o] = 0;
                                        SubClean(txt);
                                        if (txt[0] && t >= 0) {
                                            DWORD a = (DWORD)(t * scale / 1000000), b = 0;
                                            if (durBefore >= 0) b = a + (DWORD)(durBefore * scale / 1000000);
                                            EmbAdd(res, a, b, txt);
                                            lastCue = res->n - 1;
                                        }
                                    }
                                }
                                free(w);
                            }
                            free(raw);
                            durBefore = -1;
                        }
                    }
                }
            }
            break;
        default: break;
        }
        if (size < 0) break;
        pos = data + size;
    }
    if (res->n > 0 && chosen >= 0) {
        const wchar_t *ln = EmbLangName(tr[chosen].lang);
        if (ln) Fmt(res->label, 80, L"[inside the video] %ls subtitles", ln);
        else if (tr[chosen].lang[0] && _stricmp(tr[chosen].lang, "und")) Fmt(res->label, 80, L"[inside the video] subtitles (%hs)", tr[chosen].lang);
        else Fmt(res->label, 80, L"[inside the video] subtitles");
    }
done:
    if (r && r->h && r->h != INVALID_HANDLE_VALUE) CloseHandle(r->h);
    free(r);
    EmbFinish(job, res);
    return 0;
}

static int SubEmbeddedLoad(const wchar_t *video)
{
    const wchar_t *dot = wcsrchr(video, L'.');
    LPTHREAD_START_ROUTINE proc = NULL;
    EmbJob *j;
    HANDLE th;
    if (!dot || VIsUrl(video)) return 0;
    if (!_wcsicmp(dot, L".mkv") || !_wcsicmp(dot, L".webm") || !_wcsicmp(dot, L".mk3d") || !_wcsicmp(dot, L".mka")) proc = EmbThread;
    else if (!_wcsicmp(dot, L".mp4") || !_wcsicmp(dot, L".m4v") || !_wcsicmp(dot, L".mov") || !_wcsicmp(dot, L".3gp") ||
             !_wcsicmp(dot, L".3g2") || !_wcsicmp(dot, L".m4a")) proc = Mp4Thread;
    else if (!_wcsicmp(dot, L".avi")) proc = AviThread;
    if (!proc) return 0;
    j = (EmbJob *)calloc(1, sizeof(EmbJob));
    if (!j) return 0;
    Fmt(j->path, MAX_PATH + 8, L"%ls", video);
    j->token = InterlockedIncrement(&gEmbToken);
    th = CreateThread(NULL, 0, proc, j, 0, NULL);
    if (!th) { free(j); return 0; }
    CloseHandle(th);
    return 1;
}

/* ---- finding the subtitle file of a video: as many places and names as possible */
typedef struct { wchar_t path[MAX_PATH + 8]; int score; } SubCand;
static SubCand gCand[96];
static int gCandN, gVidCount;

static int SubIsExt(const wchar_t *name)
{
    static const wchar_t *e[] = { L".srt", L".vtt", L".ass", L".ssa", L".sub", L".smi", L".sami" };
    const wchar_t *dot = wcsrchr(name, L'.');
    size_t i;
    if (!dot) return 0;
    for (i = 0; i < sizeof(e) / sizeof(e[0]); i++) if (!_wcsicmp(dot, e[i])) return 1;
    return 0;
}

static int SubLangRank(const wchar_t *name)       /* English first, "forced" and "signs" last */
{
    int r = 3;
    if (WFindI(name, L".en.") || WFindI(name, L".eng") || WFindI(name, L"english") || WFindI(name, L"_en.") ||
        WFindI(name, L"-en.") || WFindI(name, L".en-") || WFindI(name, L"_eng")) r = 0;
    if (WFindI(name, L"forced") || WFindI(name, L"signs") || WFindI(name, L"songs")) r += 6;
    return r;
}

static void SubScan(const wchar_t *dir, const wchar_t *base, int bonus, int countVideos)
{
    wchar_t pat[MAX_PATH + 8];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    size_t bl = wcslen(base);
    Fmt(pat, MAX_PATH + 8, L"%ls\\*", dir);
    h = FindFirstFileW(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        const wchar_t *dot;
        size_t nl, k;
        int sc, dup = 0;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (countVideos && IS_VID(fd.cFileName)) gVidCount++;
        if (!SubIsExt(fd.cFileName) || gCandN >= 96) continue;
        dot = wcsrchr(fd.cFileName, L'.');
        nl = (size_t)(dot - fd.cFileName);
        if (nl == bl && !_wcsnicmp(fd.cFileName, base, bl)) sc = 0;                                   /* Movie.srt */
        else if (nl > bl && !_wcsnicmp(fd.cFileName, base, bl) && wcschr(L".-_ ([", fd.cFileName[bl])) sc = 10;   /* Movie.en.srt */
        else sc = 100;                                                                                /* any subtitle file */
        sc += SubLangRank(fd.cFileName) * 3 + bonus;
        Fmt(gCand[gCandN].path, MAX_PATH + 8, L"%ls\\%ls", dir, fd.cFileName);
        for (k = 0; k < (size_t)gCandN; k++) if (!_wcsicmp(gCand[k].path, gCand[gCandN].path)) dup = 1;
        if (dup) continue;
        gCand[gCandN].score = sc;
        gCandN++;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
}

static int CandCmp(const void *x, const void *y)
{
    const SubCand *a = (const SubCand *)x, *b = (const SubCand *)y;
    if (a->score != b->score) return a->score < b->score ? -1 : 1;
    return _wcsicmp(a->path, b->path);
}

static void SubAutoLoad(const wchar_t *video)
{
    wchar_t ini[MAX_PATH + 40], key[24], saved[1024], dir[MAX_PATH + 8], base[MAX_PATH + 8], sub[MAX_PATH + 16], *sl, *dot;
    static const wchar_t *folders[] = { L"Subs", L"Subtitles", L"Subtitle", L"Sub", L"Sous-titres", L"Untertitel" };
    int i, k;
    SubIni(ini, MAX_PATH + 40);
    if (ini[0]) {
        Fmt(key, 24, L"f%08X", SubHash(video));
        GetPrivateProfileStringW(L"subfile", key, L"", saved, 1024, ini);
        if (saved[0] && GetFileAttributesW(saved) != INVALID_FILE_ATTRIBUTES && SubLoadFile(saved) > 0) return;
    }
    if (VIsUrl(video)) return;
    Fmt(dir, MAX_PATH + 8, L"%ls", video);
    sl = wcsrchr(dir, L'\\');
    if (!sl) sl = wcsrchr(dir, L'/');
    if (!sl) return;
    Fmt(base, MAX_PATH + 8, L"%ls", sl + 1);
    *sl = 0;
    dot = wcsrchr(base, L'.');
    if (dot) *dot = 0;

    gCandN = 0;
    gVidCount = 0;
    SubScan(dir, base, 0, 1);                                         /* beside the video: Movie.srt, Movie.en.srt ... */
    for (i = 0; i < (int)(sizeof(folders) / sizeof(folders[0])); i++) {
        Fmt(sub, MAX_PATH + 16, L"%ls\\%ls", dir, folders[i]);          /* Subs\\ and Subs\\Movie\\ */
        SubScan(sub, base, 5, 0);
        Fmt(sub, MAX_PATH + 16, L"%ls\\%ls\\%ls", dir, folders[i], base);
        SubScan(sub, base, 3, 0);
    }
    Fmt(sub, MAX_PATH + 16, L"%ls\\%ls", dir, base);                    /* a folder named like the video */
    SubScan(sub, base, 3, 0);
    if (gVidCount > 1) {                                              /* several videos: only files that carry this video's name */
        int o = 0;
        for (k = 0; k < gCandN; k++) if (gCand[k].score < 100 || wcsstr(gCand[k].path, base)) gCand[o++] = gCand[k];
        gCandN = o;
    }
    if (gCandN > 1) qsort(gCand, (size_t)gCandN, sizeof(SubCand), CandCmp);
    for (k = 0; k < gCandN; k++)                                      /* the best file that can really be read */
        if (SubLoadFile(gCand[k].path) > 0) return;
    SubEmbeddedLoad(video);                                           /* no file: subtitles inside the video itself */
}

/* about 4 times a second: show the line, and read it once when it starts */
static void SubTick(DWORD pos, int playing)
{
    int i, idx = -1;
    if (!gCueN) return;
    if (gSubDelay) { long long q = (long long)pos - gSubDelay; pos = q < 0 ? 0 : (DWORD)q; }
    if (pos + 1000 < gLastPosSub) gLastSpoken = -1;          /* the user jumped back */
    gLastPosSub = pos;
    for (i = 0; i < gCueN; i++) {
        if (pos >= gCue[i].start && pos < gCue[i].end) idx = i;
        if (gCue[i].start > pos) break;
    }
    if (idx != gCueShown) {
        gCueShown = idx;
        SetWindowTextW(hSubText, idx >= 0 ? gCue[idx].text : L"");
    }
    if (playing && gSubRead && idx >= 0 && idx != gLastSpoken) {
        gLastSpoken = idx;
        SubSpeak(gCue[idx].text);
    }
}

/* ---- settings */
static void SubSave(void)
{
    wchar_t ini[MAX_PATH + 40];
    SubIni(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    IniInt(L"sub", L"show", gSubShow, ini);
    IniInt(L"sub", L"read", gSubRead, ini);
    IniInt(L"sub", L"engine", gSubEngine, ini);
    IniInt(L"sub", L"rate", gSubRate, ini);
    IniInt(L"sub", L"pitch", gSubPitch, ini);
    IniInt(L"sub", L"vol", gSubVol, ini);
}

static void SubLoadSettings(void)
{
    wchar_t ini[MAX_PATH + 40];
    SubIni(ini, MAX_PATH + 40);
    if (!ini[0] || GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) return;
    gSubShow  = (int)GetPrivateProfileIntW(L"sub", L"show", 1, ini) ? 1 : 0;
    gSubRead  = (int)GetPrivateProfileIntW(L"sub", L"read", 0, ini) ? 1 : 0;
    gSubEngine = (int)GetPrivateProfileIntW(L"sub", L"engine", 0, ini) == 1 ? 1 : 0;
    gSubRate  = (int)GetPrivateProfileIntW(L"sub", L"rate", 2, ini);
    gSubPitch = (int)GetPrivateProfileIntW(L"sub", L"pitch", 2, ini);
    gSubVol   = (int)GetPrivateProfileIntW(L"sub", L"vol", 100, ini);
    if (gSubRate < 0 || gSubRate > 8) gSubRate = 2;
    if (gSubPitch < 0 || gSubPitch > 5) gSubPitch = 2;
    if (gSubVol < 0) gSubVol = 0;
    if (gSubVol > 100) gSubVol = 100;
}

/* ---- Subtitles window */
static void SubInfoText(void)
{
    wchar_t t[1300];
    if (!hSuInfo) return;
    if (gCueN > 0) Fmt(t, 1300, L"%d subtitle lines loaded from %ls", gCueN, FileName(gSubFile));
    else Fmt(t, 1300, L"No subtitles found for this video. A subtitle file (.srt, .vtt, .ass, .ssa, .sub, .smi) with the video's name, beside it or in a Subs folder, is loaded by itself. You can also use Load subtitle file.");
    if (gSubEngine == 0 && !ReaderRunning(0)) wcscat(t, L" NVDA is not running, so the backup voice will read.");
    if (gSubEngine == 1 && !ReaderRunning(1)) wcscat(t, L" Narrator is not running, so the backup voice will read.");
    SetWindowTextW(hSuInfo, t);
}

static void SubSyncUi(void)
{
    SendMessageW(hSuShow, BM_SETCHECK, gSubShow ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hSuRead, BM_SETCHECK, gSubRead ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hSuNvda, BM_SETCHECK, gSubEngine == 0 ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hSuNarr, BM_SETCHECK, gSubEngine == 1 ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(hSuRate, CB_SETCURSEL, (WPARAM)gSubRate, 0);
    SendMessageW(hSuPitch, CB_SETCURSEL, (WPARAM)gSubPitch, 0);
    SendMessageW(hSuVol, CB_SETCURSEL, (WPARAM)(gSubVol / 10), 0);
    SubInfoText();
}

/* built-in subtitles are ready (read in the background): show and read them like a subtitle file */
static void EmbInstall(EmbRes *r)
{
    int k;
    if (!r) return;
    if (r->token != gEmbToken || r->n <= 0) {
        for (k = 0; k < r->n; k++) free(r->c[k].text);
        free(r->c);
        free(r);
        return;
    }
    SubClear();
    gCue = r->c;
    gCueN = r->n;
    gCueCap = r->cap;
    Fmt(gSubFile, 1024, L"%ls", r->label);
    free(r);
    Layout();
    if (hSub) SubSyncUi();
}

static void OpenVoiceSettings(void)
{
    wchar_t sys[MAX_PATH], cpl[MAX_PATH + 60], arg[MAX_PATH + 80];
    if (GetSystemDirectoryW(sys, MAX_PATH)) {
        Fmt(cpl, MAX_PATH + 60, L"%ls\\Speech\\SpeechUX\\sapi.cpl", sys);
        if (GetFileAttributesW(cpl) != INVALID_FILE_ATTRIBUTES) {
            Fmt(arg, MAX_PATH + 80, L"\"%ls\"", cpl);
            if ((INT_PTR)ShellExecuteW(NULL, L"open", L"control.exe", arg, NULL, SW_SHOWNORMAL) > 32) return;
        }
    }
    ShellExecuteW(NULL, L"open", L"ms-settings:speech", NULL, NULL, SW_SHOWNORMAL);
}

static void DoLoadSubtitle(HWND owner)
{
    wchar_t buf[1024];
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    buf[0] = 0;
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = L"Subtitle files\0*.srt;*.vtt;*.ass;*.ssa;*.sub;*.smi;*.sami\0All files\0*.*\0";
    ofn.lpstrFile = buf;
    ofn.nMaxFile = 1024;
    ofn.lpstrTitle = L"Load subtitle file (.srt, .vtt, .ass, .ssa, .sub, .smi)";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return;
    if (SubLoadFile(buf) > 0) {
        if (gCur >= 0 && gCur < gN) SubRemember(gPl[gCur], buf);
        gSubRead = 1;                  /* same as Android: loading a file switches both on */
        gSubShow = 1;
        SubSave();
    } else {
        MessageBoxW(owner, L"Could not read subtitles from that file. Use a .srt, .vtt, .ass, .ssa, .sub or .smi file.", APP_NAME, MB_OK | MB_ICONWARNING);
    }
    if (hSub) SubSyncUi();
}

static LRESULT CALLBACK SubProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDU_SHOW:
            gSubShow = (SendMessageW(hSuShow, BM_GETCHECK, 0, 0) == BST_CHECKED);
            gCueShown = -1;
            Layout();
            SubSave();
            break;
        case IDU_READ:
            gSubRead = (SendMessageW(hSuRead, BM_GETCHECK, 0, 0) == BST_CHECKED);
            if (!gSubRead) { VoiceStop(); ReaderStop(); }
            SubSave();
            break;
        case IDU_NVDA:
        case IDU_NARR:
            gSubEngine = (SendMessageW(hSuNvda, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 0 : 1;
            SubInfoText();
            SubSave();
            break;
        case IDU_RATE:
            if (HIWORD(wp) == CBN_SELCHANGE) { gSubRate = (int)SendMessageW(hSuRate, CB_GETCURSEL, 0, 0); SubSave(); }
            break;
        case IDU_PITCH:
            if (HIWORD(wp) == CBN_SELCHANGE) { gSubPitch = (int)SendMessageW(hSuPitch, CB_GETCURSEL, 0, 0); SubSave(); }
            break;
        case IDU_VOL:
            if (HIWORD(wp) == CBN_SELCHANGE) { gSubVol = (int)SendMessageW(hSuVol, CB_GETCURSEL, 0, 0) * 10; SubSave(); }
            break;
        case IDU_TEST:
            SubSpeak(L"This is how the subtitles will sound.");
            break;
        case IDU_VOICE:
            OpenVoiceSettings();
            break;
        case IDU_LOAD:
            DoLoadSubtitle(h);
            break;
        case IDU_ONLINE:
            ShowOnline();
            break;
        case IDU_REMOVE:
            if (gCur >= 0 && gCur < gN) SubRemember(gPl[gCur], NULL);
            SubClear();
            SubInfoText();
            break;
        case IDU_CLOSE:
        case IDCANCEL:
            SendMessageW(h, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_CLOSE:
        SubSave();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        hSub = NULL;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static HWND MkSub(const wchar_t *cls, const wchar_t *txt, DWORD style, int id, int x, int y, int w, int hh)
{
    return CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | style, x, y, w, hh,
                           hSub, (HMENU)(INT_PTR)id, gInst, NULL);
}

static void ShowSubtitles(void)
{
    RECT r;
    int i;
    wchar_t t[16];
    if (hSub) { SetForegroundWindow(hSub); return; }
    r.left = 0; r.top = 0; r.right = 580; r.bottom = 490;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    hSub = CreateWindowExW(0, L"BKSubWin", L"Subtitles and voice", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                           CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                           hMain, NULL, gInst, NULL);
    if (!hSub) return;

    hSuShow = MkSub(L"BUTTON", L"&Show subtitles on the video screen", BS_AUTOCHECKBOX | WS_TABSTOP, IDU_SHOW, 12, 12, 550, 26);
    hSuRead = MkSub(L"BUTTON", L"Read subtitles &aloud", BS_AUTOCHECKBOX | WS_TABSTOP, IDU_READ, 12, 44, 550, 26);
    MkSub(L"BUTTON", L"Read the subtitles with", BS_GROUPBOX, 0, 12, 76, 550, 82);
    hSuNvda = MkSub(L"BUTTON", L"&NVDA", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, IDU_NVDA, 28, 98, 520, 24);
    hSuNarr = MkSub(L"BUTTON", L"Narrato&r", BS_AUTORADIOBUTTON | WS_TABSTOP, IDU_NARR, 28, 124, 520, 24);

    MkSub(L"STATIC", L"Backup voice &rate:", SS_LEFT | WS_GROUP, 0, 12, 176, 160, 22);
    hSuRate = MkSub(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDU_RATE, 180, 172, 200, 220);
    for (i = 0; i < 9; i++) { Fmt(t, 16, L"%gx", kRates[i]); SendMessageW(hSuRate, CB_ADDSTRING, 0, (LPARAM)t); }
    MkSub(L"STATIC", L"Backup voice &pitch:", SS_LEFT, 0, 12, 212, 160, 22);
    hSuPitch = MkSub(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDU_PITCH, 180, 208, 200, 220);
    for (i = 0; i < 6; i++) { Fmt(t, 16, L"%g", kPitches[i]); SendMessageW(hSuPitch, CB_ADDSTRING, 0, (LPARAM)t); }
    MkSub(L"STATIC", L"Backup voice vol&ume:", SS_LEFT, 0, 12, 248, 160, 22);
    hSuVol = MkSub(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDU_VOL, 180, 244, 200, 260);
    for (i = 0; i <= 10; i++) { Fmt(t, 16, L"%d%%", i * 10); SendMessageW(hSuVol, CB_ADDSTRING, 0, (LPARAM)t); }

    hSuInfo = MkSub(L"STATIC", L"", SS_LEFT | SS_NOPREFIX, IDU_INFO, 12, 288, 550, 62);
    MkSub(L"BUTTON", L"&Test the reading", BS_PUSHBUTTON | WS_TABSTOP, IDU_TEST, 12, 360, 150, 32);
    MkSub(L"BUTTON", L"Cho&ose the backup voice...", BS_PUSHBUTTON | WS_TABSTOP, IDU_VOICE, 172, 360, 220, 32);
    MkSub(L"BUTTON", L"&Load subtitle file...", BS_PUSHBUTTON | WS_TABSTOP, IDU_LOAD, 12, 404, 190, 32);
    MkSub(L"BUTTON", L"Re&move subtitles", BS_PUSHBUTTON | WS_TABSTOP, IDU_REMOVE, 212, 404, 190, 32);
    MkSub(L"BUTTON", L"Onl&ine search...", BS_PUSHBUTTON | WS_TABSTOP, IDU_ONLINE, 412, 404, 156, 32);
    MkSub(L"BUTTON", L"Close", BS_PUSHBUTTON | WS_TABSTOP, IDU_CLOSE, 12, 446, 110, 32);

    EnumChildWindows(hSub, SetFontProc, (LPARAM)gFont);
    SubSyncUi();
    SetFocus(hSuShow);
}

/* ================================================= ONLINE SUBTITLES (OpenSubtitles.com REST API v1)
 * Same as the Android app: needs a free API key from https://www.opensubtitles.com/consumers.
 * A username and password are optional and raise the daily download limit.
 * Search words are taken from the video name; language list is the same as on Android. */
#define OS_BASE      "https://api.opensubtitles.com/api/v1"
#define OS_AGENT     L"BKMultimediaPlayer v1.0.4"
#define OS_MAXRES    40
#define OS_MAXBYTES  (3 * 1024 * 1024)
#define WM_OS_SEARCH (WM_APP + 10)
#define WM_OS_DOWN   (WM_APP + 11)

enum { IDO_QUERY = 501, IDO_LANG, IDO_SEARCH, IDO_LIST, IDO_DOWN, IDO_DELETE, IDO_STATUS,
       IDO_KEY, IDO_USER, IDO_PASS, IDO_SAVEACC, IDO_GETKEY, IDO_CLEARACC, IDO_CLOSE };

static const wchar_t *kLangCode[] = { L"en", L"es", L"fr", L"de", L"it", L"pt-pt", L"pt-br", L"ru", L"ar",
    L"hi", L"ur", L"bn", L"ta", L"te", L"ml", L"kn", L"mr", L"gu", L"pa", L"tr", L"fa", L"id", L"ms",
    L"zh-cn", L"zh-tw", L"ja", L"ko", L"th", L"vi", L"nl", L"pl", L"sv", L"he", L"el", L"uk" };
static const wchar_t *kLangName[] = { L"English", L"Spanish", L"French", L"German", L"Italian", L"Portuguese",
    L"Portuguese, Brazil", L"Russian", L"Arabic", L"Hindi", L"Urdu", L"Bengali", L"Tamil", L"Telugu",
    L"Malayalam", L"Kannada", L"Marathi", L"Gujarati", L"Punjabi", L"Turkish", L"Persian", L"Indonesian",
    L"Malay", L"Chinese, simplified", L"Chinese, traditional", L"Japanese", L"Korean", L"Thai",
    L"Vietnamese", L"Dutch", L"Polish", L"Swedish", L"Hebrew", L"Greek", L"Ukrainian" };
#define OS_NLANG ((int)(sizeof(kLangCode) / sizeof(kLangCode[0])))

typedef struct {
    long long fileId;
    wchar_t title[200], release[100], lang[16];
    int year, season, episode, downloads, hearing;
} OsResult;

static wchar_t gOsKey[256], gOsUser[128], gOsPass[128], gOsLang[16] = L"en";
static char gOsToken[2048], gOsHost[160];
static OsResult gOsRes[OS_MAXRES];
static int gOsResN, gOnBusy, gPausedForSearch;
static HWND hOn, hOnQuery, hOnLang, hOnSearch, hOnList, hOnDown, hOnStatus, hOnKey, hOnUser, hOnPass;

/* ---------------------------------------------------------------- small JSON reader */
typedef struct Jv { int t; double num; char *s; struct Jv **v; char **k; int n, cap; } Jv;
enum { J_NULL, J_BOOL, J_NUM, J_STR, J_ARR, J_OBJ };

static Jv *JNew(int t)
{
    Jv *j = (Jv *)calloc(1, sizeof(Jv));
    if (j) j->t = t;
    return j;
}

static void JFree(Jv *j)
{
    int i;
    if (!j) return;
    for (i = 0; i < j->n; i++) { JFree(j->v ? j->v[i] : NULL); if (j->k) free(j->k[i]); }
    free(j->v); free(j->k); free(j->s); free(j);
}

static const char *JWs(const char *p) { while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++; return p; }

static void JPutUtf8(char **buf, size_t *len, size_t *cap, unsigned cp)
{
    char tmp[4];
    int n, i;
    if (cp < 0x80) { tmp[0] = (char)cp; n = 1; }
    else if (cp < 0x800) { tmp[0] = (char)(0xC0 | (cp >> 6)); tmp[1] = (char)(0x80 | (cp & 0x3F)); n = 2; }
    else if (cp < 0x10000) { tmp[0] = (char)(0xE0 | (cp >> 12)); tmp[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); tmp[2] = (char)(0x80 | (cp & 0x3F)); n = 3; }
    else { tmp[0] = (char)(0xF0 | (cp >> 18)); tmp[1] = (char)(0x80 | ((cp >> 12) & 0x3F)); tmp[2] = (char)(0x80 | ((cp >> 6) & 0x3F)); tmp[3] = (char)(0x80 | (cp & 0x3F)); n = 4; }
    if (*len + (size_t)n + 1 > *cap) {
        char *nb;
        *cap = (*cap + (size_t)n + 16) * 2;
        nb = (char *)realloc(*buf, *cap);
        if (!nb) return;
        *buf = nb;
    }
    for (i = 0; i < n; i++) (*buf)[(*len)++] = tmp[i];
    (*buf)[*len] = 0;
}

static unsigned JHex4(const char *p)
{
    unsigned v = 0;
    int i;
    for (i = 0; i < 4; i++) {
        char c = p[i];
        v <<= 4;
        if (c >= '0' && c <= '9') v |= (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') v |= (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') v |= (unsigned)(c - 'A' + 10);
        else return 0xFFFFFFFFu;
    }
    return v;
}

static char *JString(const char **pp)            /* *pp at the opening quote */
{
    const char *p = *pp + 1;
    char *buf = (char *)malloc(32);
    size_t len = 0, cap = 32;
    if (!buf) return NULL;
    buf[0] = 0;
    while (*p && *p != '"') {
        if (*p == '\\') {
            p++;
            switch (*p) {
            case 'n': JPutUtf8(&buf, &len, &cap, '\n'); p++; break;
            case 't': JPutUtf8(&buf, &len, &cap, '\t'); p++; break;
            case 'r': JPutUtf8(&buf, &len, &cap, '\r'); p++; break;
            case 'b': JPutUtf8(&buf, &len, &cap, '\b'); p++; break;
            case 'f': JPutUtf8(&buf, &len, &cap, '\f'); p++; break;
            case 'u': {
                unsigned cp = JHex4(p + 1);
                if (cp == 0xFFFFFFFFu) { free(buf); return NULL; }
                p += 5;
                if (cp >= 0xD800 && cp < 0xDC00 && p[0] == '\\' && p[1] == 'u') {
                    unsigned lo = JHex4(p + 2);
                    if (lo >= 0xDC00 && lo < 0xE000) { cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00); p += 6; }
                }
                JPutUtf8(&buf, &len, &cap, cp);
                break;
            }
            case 0: free(buf); return NULL;
            default: JPutUtf8(&buf, &len, &cap, (unsigned char)*p); p++; break;
            }
        } else {
            JPutUtf8(&buf, &len, &cap, (unsigned char)*p);
            p++;
        }
    }
    if (*p != '"') { free(buf); return NULL; }
    *pp = p + 1;
    return buf;
}

static int JAdd(Jv *c, char *key, Jv *val)
{
    if (c->n >= c->cap) {
        int nc = c->cap ? c->cap * 2 : 8;
        Jv **nv = (Jv **)realloc(c->v, (size_t)nc * sizeof(Jv *));
        char **nk;
        if (!nv) return 0;
        c->v = nv;
        nk = (char **)realloc(c->k, (size_t)nc * sizeof(char *));
        if (!nk) return 0;
        c->k = nk;
        c->cap = nc;
    }
    c->v[c->n] = val;
    c->k[c->n] = key;
    c->n++;
    return 1;
}

static Jv *JParse(const char **pp, int depth)
{
    const char *p = JWs(*pp);
    Jv *j = NULL;
    if (depth > 40) return NULL;
    if (*p == '{' || *p == '[') {
        int obj = (*p == '{');
        char close = obj ? '}' : ']';
        j = JNew(obj ? J_OBJ : J_ARR);
        if (!j) return NULL;
        p = JWs(p + 1);
        while (*p && *p != close) {
            char *key = NULL;
            Jv *val;
            if (obj) {
                if (*p != '"') { JFree(j); return NULL; }
                key = JString(&p);
                if (!key) { JFree(j); return NULL; }
                p = JWs(p);
                if (*p != ':') { free(key); JFree(j); return NULL; }
                p = JWs(p + 1);
            }
            val = JParse(&p, depth + 1);
            if (!val || !JAdd(j, key, val)) { free(key); JFree(val); JFree(j); return NULL; }
            p = JWs(p);
            if (*p == ',') p = JWs(p + 1);
            else if (*p != close) { JFree(j); return NULL; }
        }
        if (*p != close) { JFree(j); return NULL; }
        p++;
    } else if (*p == '"') {
        j = JNew(J_STR);
        if (!j) return NULL;
        j->s = JString(&p);
        if (!j->s) { JFree(j); return NULL; }
    } else if (!strncmp(p, "true", 4))  { j = JNew(J_BOOL); if (!j) return NULL; j->num = 1; p += 4; }
    else if (!strncmp(p, "false", 5)) { j = JNew(J_BOOL); if (!j) return NULL; p += 5; }
    else if (!strncmp(p, "null", 4))  { j = JNew(J_NULL); if (!j) return NULL; p += 4; }
    else if (*p == '-' || (*p >= '0' && *p <= '9')) {
        char *e;
        j = JNew(J_NUM);
        if (!j) return NULL;
        j->num = strtod(p, &e);
        if (e == p) { JFree(j); return NULL; }
        p = e;
    } else return NULL;
    *pp = p;
    return j;
}

static Jv *JGet(const Jv *o, const char *key)
{
    int i;
    if (!o || o->t != J_OBJ) return NULL;
    for (i = 0; i < o->n; i++) if (o->k[i] && !strcmp(o->k[i], key)) return o->v[i];
    return NULL;
}
static const char *JStr(const Jv *o, const char *key)
{
    Jv *x = JGet(o, key);
    return (x && x->t == J_STR && x->s) ? x->s : "";
}
static long long JInt(const Jv *o, const char *key, long long def)
{
    Jv *x = JGet(o, key);
    return (x && x->t == J_NUM) ? (long long)x->num : def;
}
static int JBool(const Jv *o, const char *key)
{
    Jv *x = JGet(o, key);
    return x && x->t == J_BOOL && x->num != 0;
}

/* ---------------------------------------------------------------- text helpers */
static char *ToUtf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL);
    char *s;
    if (n <= 0) return NULL;
    s = (char *)malloc((size_t)n);
    if (s) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}

static void FromUtf8(const char *s, wchar_t *out, size_t n)
{
    out[0] = 0;
    if (n == 0) return;
    if (MultiByteToWideChar(CP_UTF8, 0, s, -1, out, (int)n) == 0) out[0] = 0;
    out[n - 1] = 0;
}

static char *UrlEnc(const char *s)
{
    size_t n = strlen(s), i, o = 0;
    char *r = (char *)malloc(n * 3 + 1);
    static const char hx[] = "0123456789ABCDEF";
    if (!r) return NULL;
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
            r[o++] = (char)c;
        else { r[o++] = '%'; r[o++] = hx[c >> 4]; r[o++] = hx[c & 15]; }
    }
    r[o] = 0;
    return r;
}

static char *JsonEsc(const char *s)              /* escape for a JSON string value */
{
    size_t n = strlen(s), i, o = 0;
    char *r = (char *)malloc(n * 6 + 1);
    if (!r) return NULL;
    for (i = 0; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '"' || c == '\\') { r[o++] = '\\'; r[o++] = (char)c; }
        else if (c < 0x20) o += (size_t)sprintf(r + o, "\\u%04x", c);
        else r[o++] = (char)c;
    }
    r[o] = 0;
    return r;
}

/* "Movie.Name.2019.1080p.BluRay.x264" becomes "Movie Name 2019" */
static int IsAl(wchar_t c) { return (c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || c > 127; }

static void SearchWords(const wchar_t *path, wchar_t *out, size_t outN)
{
    static const wchar_t *tok[] = { L"480p", L"576p", L"720p", L"1080p", L"2160p", L"4k", L"bluray", L"bdrip",
        L"brrip", L"webrip", L"web-dl", L"webdl", L"hdrip", L"dvdrip", L"hdtv", L"x264", L"x265", L"h264",
        L"h265", L"hevc", L"aac", L"ac3", L"dts" };
    wchar_t t[1024], u[1024];
    const wchar_t *f = FileName(path);
    wchar_t *dot;
    size_t i, o = 0, j;
    int depth = 0, space = 1;
    wcsncpy(t, f, 1023);
    t[1023] = 0;
    dot = wcsrchr(t, L'.');
    if (dot && dot != t && wcslen(dot) <= 5) *dot = 0;
    for (i = 0; t[i]; i++) {                       /* [brackets] out, dots and underscores to spaces */
        if (t[i] == L'[') { depth++; continue; }
        if (t[i] == L']') { if (depth) depth--; u[o++] = L' '; continue; }
        if (depth) continue;
        u[o++] = (t[i] == L'.' || t[i] == L'_') ? L' ' : t[i];
    }
    u[o] = 0;
    for (i = 0; u[i]; i++) {                       /* cut at the first quality word */
        if (i > 0 && IsAl(u[i - 1])) continue;
        for (j = 0; j < sizeof(tok) / sizeof(tok[0]); j++) {
            size_t ln = wcslen(tok[j]);
            if (_wcsnicmp(u + i, tok[j], ln) == 0 && !IsAl(u[i + ln])) { u[i] = 0; goto cut; }
        }
    }
cut:
    o = 0;
    for (i = 0; u[i] && o + 1 < outN; i++) {      /* collapse spaces */
        if (u[i] == L' ' || u[i] == L'\t') { if (!space) out[o++] = L' '; space = 1; }
        else { out[o++] = u[i]; space = 0; }
    }
    while (o && out[o - 1] == L' ') o--;
    out[o] = 0;
}

/* ---------------------------------------------------------------- HTTP (WinHTTP) */
typedef struct { int status; char *data; size_t len; wchar_t err[300]; } HttpOut;

static void NetErr(DWORD e, wchar_t *err)
{
    if (e == ERROR_WINHTTP_NAME_NOT_RESOLVED || e == ERROR_WINHTTP_CANNOT_CONNECT)
        wcscpy(err, L"No internet connection. Check your connection and try again.");
    else if (e == ERROR_WINHTTP_TIMEOUT)
        wcscpy(err, L"The server took too long to answer. Try again.");
    else
        wcscpy(err, L"Network problem. Check your connection and try again.");
}

/* 1 = an HTTP answer arrived (see o->status); 0 = network problem (o->err) */
static int HttpCall(const wchar_t *method, const wchar_t *url, const char *key, const char *body,
                    const char *bearer, HttpOut *o)
{
    URL_COMPONENTS uc;
    wchar_t host[256], path[2048], extra[2048], obj[4200], hdr[2600], wkey[400], wbear[2100];
    HINTERNET ses = NULL, con = NULL, req = NULL;
    DWORD code = 0, sz = sizeof(code), avail, got, bodyLen = body ? (DWORD)strlen(body) : 0;
    int ok = 0;
    size_t cap = 8192;

    memset(o, 0, sizeof(*o));
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;   uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;    uc.dwUrlPathLength = 2048;
    uc.lpszExtraInfo = extra; uc.dwExtraInfoLength = 2048;
    if (!WinHttpCrackUrl(url, 0, 0, &uc)) { wcscpy(o->err, L"The web address is not valid."); return 0; }
    Fmt(obj, 4200, L"%ls%ls", path, extra);

    wkey[0] = 0; wbear[0] = 0;
    if (key) MultiByteToWideChar(CP_UTF8, 0, key, -1, wkey, 400);
    if (bearer) MultiByteToWideChar(CP_UTF8, 0, bearer, -1, wbear, 2100);
    hdr[0] = 0;
    if (key) Fmt(hdr + wcslen(hdr), 2600 - wcslen(hdr), L"Api-Key: %ls\r\n", wkey);
    Fmt(hdr + wcslen(hdr), 2600 - wcslen(hdr), L"Accept: application/json\r\n");
    if (body) Fmt(hdr + wcslen(hdr), 2600 - wcslen(hdr), L"Content-Type: application/json\r\n");
    if (bearer) Fmt(hdr + wcslen(hdr), 2600 - wcslen(hdr), L"Authorization: Bearer %ls\r\n", wbear);

    ses = WinHttpOpen(OS_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) { NetErr(GetLastError(), o->err); goto done; }
    WinHttpSetTimeouts(ses, 15000, 15000, 20000, 20000);
    con = WinHttpConnect(ses, host, uc.nPort, 0);
    if (!con) { NetErr(GetLastError(), o->err); goto done; }
    req = WinHttpOpenRequest(con, method, obj, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                             uc.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
    if (!req) { NetErr(GetLastError(), o->err); goto done; }
    if (!WinHttpSendRequest(req, hdr, (DWORD)-1, (LPVOID)body, bodyLen, bodyLen, 0) ||
        !WinHttpReceiveResponse(req, NULL)) { NetErr(GetLastError(), o->err); goto done; }
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX)) code = 0;
    o->status = (int)code;
    o->data = (char *)malloc(cap);
    if (!o->data) goto done;
    for (;;) {
        avail = 0;
        if (!WinHttpQueryDataAvailable(req, &avail)) { NetErr(GetLastError(), o->err); goto done; }
        if (avail == 0) break;
        if (o->len + avail + 1 > cap) {
            char *nb;
            cap = (o->len + avail + 1) * 2;
            nb = (char *)realloc(o->data, cap);
            if (!nb) goto done;
            o->data = nb;
        }
        got = 0;
        if (!WinHttpReadData(req, o->data + o->len, avail, &got)) { NetErr(GetLastError(), o->err); goto done; }
        o->len += got;
        if (o->len > OS_MAXBYTES) { wcscpy(o->err, L"The subtitle file is too large."); goto done; }
    }
    o->data[o->len] = 0;
    ok = 1;
done:
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    if (ses) WinHttpCloseHandle(ses);
    if (!ok && !o->err[0]) wcscpy(o->err, L"Network problem. Check your connection and try again.");
    if (!ok) { free(o->data); o->data = NULL; o->len = 0; }
    return ok;
}

/* message for a failed HTTP status; "AUTH" = key or login not accepted */
static void OsFail(int code, const char *text, wchar_t *err)
{
    if (code == 401) { wcscpy(err, L"AUTH"); return; }
    if (code == 403) { wcscpy(err, L"The server refused the request. Check the API key in Account and API key."); return; }
    if (code == 406) { wcscpy(err, L"The daily download limit is reached. Add your OpenSubtitles username and password in Account and API key, or try again tomorrow."); return; }
    if (code == 429) { wcscpy(err, L"Too many requests. Wait a moment and try again."); return; }
    if (code >= 500) { wcscpy(err, L"The subtitle server is busy. Try again later."); return; }
    {
        wchar_t m[200];
        const char *s = "";
        Jv *j = NULL;
        const char *p = text;
        m[0] = 0;
        if (text) j = JParse(&p, 0);
        if (j) s = JStr(j, "message");
        if (s[0]) FromUtf8(s, m, 200);
        Fmt(err, 300, L"The subtitle server answered with error %d%ls%ls", code, m[0] ? L": " : L".", m);
        JFree(j);
    }
}

static const char *OsApi(char *buf, size_t n)
{
    if (gOsHost[0]) { _snprintf(buf, n, "https://%s/api/v1", gOsHost); buf[n - 1] = 0; }
    else { strncpy(buf, OS_BASE, n); buf[n - 1] = 0; }
    return buf;
}

static int OsLogin(const char *key, wchar_t *err)
{
    char *u8 = ToUtf8(gOsUser), *p8 = ToUtf8(gOsPass), *ue, *pe, body[1200];
    HttpOut o;
    Jv *j;
    const char *p;
    int ok = 0;
    if (!u8 || !p8) { free(u8); free(p8); wcscpy(err, L"Could not log in to OpenSubtitles."); return 0; }
    ue = JsonEsc(u8); pe = JsonEsc(p8);
    free(u8); free(p8);
    if (!ue || !pe) { free(ue); free(pe); wcscpy(err, L"Could not log in to OpenSubtitles."); return 0; }
    _snprintf(body, sizeof(body), "{\"username\":\"%s\",\"password\":\"%s\"}", ue, pe);
    body[sizeof(body) - 1] = 0;
    free(ue); free(pe);
    if (!HttpCall(L"POST", L"https://api.opensubtitles.com/api/v1/login", key, body, NULL, &o)) { wcscpy(err, o.err); return 0; }
    if (o.status < 200 || o.status >= 300) {
        OsFail(o.status, o.data, err);
        if (!wcscmp(err, L"AUTH")) wcscpy(err, L"The OpenSubtitles username or password was not accepted. Check them in Account and API key.");
        free(o.data);
        return 0;
    }
    p = o.data;
    j = JParse(&p, 0);
    if (j) {
        const char *tk = JStr(j, "token"), *bu = JStr(j, "base_url");
        if (tk[0]) {
            strncpy(gOsToken, tk, sizeof(gOsToken) - 1);
            gOsToken[sizeof(gOsToken) - 1] = 0;
            gOsHost[0] = 0;
            if (bu[0] && strcmp(bu, "null")) {
                const char *h = bu;
                size_t k = 0;
                if (!strncmp(h, "https://", 8)) h += 8;
                while (*h && *h != '/' && k < sizeof(gOsHost) - 1) gOsHost[k++] = *h++;
                gOsHost[k] = 0;
            }
            ok = 1;
        }
        JFree(j);
    }
    free(o.data);
    if (!ok) wcscpy(err, L"Could not log in to OpenSubtitles.");
    return ok;
}

static int OsSearch(const wchar_t *query, const wchar_t *lang, OsResult *out, int *n, wchar_t *err)
{
    wchar_t q[300], lo[16], url[1800];
    char *q8, *qe, *key = ToUtf8(gOsKey);
    HttpOut o;
    Jv *j, *data;
    const char *p;
    int i;
    *n = 0;
    if (!key || !key[0]) { free(key); wcscpy(err, L"Add your OpenSubtitles API key first."); return 0; }
    wcsncpy(q, query, 299); q[299] = 0;
    CharLowerBuffW(q, (DWORD)wcslen(q));
    { size_t ln = wcslen(q); while (ln && q[ln - 1] == L' ') q[--ln] = 0; }
    wcsncpy(lo, lang, 15); lo[15] = 0;
    CharLowerBuffW(lo, (DWORD)wcslen(lo));
    q8 = ToUtf8(q);
    qe = q8 ? UrlEnc(q8) : NULL;
    free(q8);
    if (!qe) { free(key); wcscpy(err, L"Search failed."); return 0; }
    {
        wchar_t wq[1200];
        MultiByteToWideChar(CP_UTF8, 0, qe, -1, wq, 1200);
        Fmt(url, 1800, L"https://api.opensubtitles.com/api/v1/subtitles?languages=%ls&query=%ls", lo, wq);
    }
    free(qe);
    if (!HttpCall(L"GET", url, key, NULL, NULL, &o)) { wcscpy(err, o.err); free(key); return 0; }
    free(key);
    if (o.status < 200 || o.status >= 300) {
        OsFail(o.status, o.data, err);
        if (!wcscmp(err, L"AUTH")) wcscpy(err, L"The API key was not accepted. Check it in Account and API key.");
        free(o.data);
        return 0;
    }
    p = o.data;
    j = JParse(&p, 0);
    free(o.data);
    data = j ? JGet(j, "data") : NULL;
    if (!j) { wcscpy(err, L"The subtitle server sent an answer the app could not read."); return 0; }
    for (i = 0; data && data->t == J_ARR && i < data->n && *n < OS_MAXRES; i++) {
        Jv *a = JGet(data->v[i], "attributes"), *files, *f;
        OsResult *r;
        if (!a) continue;
        files = JGet(a, "files");
        if (!files || files->t != J_ARR || files->n == 0) continue;
        r = &out[*n];
        memset(r, 0, sizeof(*r));
        r->fileId = JInt(files->v[0], "file_id", 0);
        if (r->fileId == 0) continue;
        FromUtf8(JStr(a, "release"), r->release, 100);
        FromUtf8(JStr(a, "language"), r->lang, 16);
        r->downloads = (int)JInt(a, "download_count", 0);
        r->hearing = JBool(a, "hearing_impaired");
        f = JGet(a, "feature_details");
        if (f) {
            const char *t = JStr(f, "movie_name");
            if (!t[0]) t = JStr(f, "title");
            FromUtf8(t, r->title, 200);
            r->year = (int)JInt(f, "year", 0);
            r->season = (int)JInt(f, "season_number", 0);
            r->episode = (int)JInt(f, "episode_number", 0);
        }
        (*n)++;
    }
    JFree(j);
    return 1;
}

static void MakeDirs(const wchar_t *dir) { SHCreateDirectoryExW(NULL, dir, NULL); }

/* downloads one subtitle (as .srt) into dest */
static int OsDownload(long long fileId, const wchar_t *dest, wchar_t *err)
{
    char *key = ToUtf8(gOsKey), body[200], api[200], urlA[300];
    wchar_t url[400];
    int account = gOsUser[0] && gOsPass[0], tries;
    HttpOut o;
    Jv *j = NULL;
    const char *p, *link = "";
    wchar_t dir[1100], *sl;
    HANDLE f;
    DWORD wr;
    if (!key || !key[0]) { free(key); wcscpy(err, L"Add your OpenSubtitles API key first."); return 0; }
    _snprintf(body, sizeof(body), "{\"file_id\":%lld,\"sub_format\":\"srt\"}", fileId);
    body[sizeof(body) - 1] = 0;
    if (account && !gOsToken[0] && !OsLogin(key, err)) { free(key); return 0; }
    for (tries = 0; tries < 2; tries++) {
        OsApi(api, sizeof(api));
        _snprintf(urlA, sizeof(urlA), "%s/download", api);
        urlA[sizeof(urlA) - 1] = 0;
        MultiByteToWideChar(CP_UTF8, 0, urlA, -1, url, 400);
        if (!HttpCall(L"POST", url, key, body, gOsToken[0] ? gOsToken : NULL, &o)) { wcscpy(err, o.err); free(key); return 0; }
        if (o.status >= 200 && o.status < 300) break;
        OsFail(o.status, o.data, err);
        free(o.data);
        if (!wcscmp(err, L"AUTH")) {
            if (account && gOsToken[0] && tries == 0) {          /* token expired: log in again once */
                gOsToken[0] = 0; gOsHost[0] = 0;
                if (!OsLogin(key, err)) { free(key); return 0; }
                continue;
            }
            wcscpy(err, L"The API key was not accepted. Check it in Account and API key.");
        }
        free(key);
        return 0;
    }
    free(key);
    p = o.data;
    j = JParse(&p, 0);
    free(o.data);
    if (j) link = JStr(j, "link");
    if (!link[0]) { JFree(j); wcscpy(err, L"The server did not give a download link."); return 0; }
    {
        wchar_t wl[1600];
        MultiByteToWideChar(CP_UTF8, 0, link, -1, wl, 1600);
        JFree(j);
        if (!HttpCall(L"GET", wl, NULL, NULL, NULL, &o)) { wcscpy(err, o.err); return 0; }
    }
    if (o.status != 200 || !o.len) { free(o.data); wcscpy(err, L"The subtitle file could not be downloaded."); return 0; }
    wcsncpy(dir, dest, 1099); dir[1099] = 0;
    sl = wcsrchr(dir, L'\\');
    if (sl) { *sl = 0; MakeDirs(dir); }
    f = CreateFileW(dest, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { free(o.data); wcscpy(err, L"Download failed. Could not save the subtitle file."); return 0; }
    WriteFile(f, o.data, (DWORD)o.len, &wr, NULL);
    CloseHandle(f);
    free(o.data);
    return 1;
}

/* ---------------------------------------------------------------- saved account (password encrypted for this Windows user) */
static void HexOf(const BYTE *d, DWORD n, wchar_t *out)
{
    static const wchar_t hx[] = L"0123456789ABCDEF";
    DWORD i;
    for (i = 0; i < n; i++) { out[2 * i] = hx[d[i] >> 4]; out[2 * i + 1] = hx[d[i] & 15]; }
    out[2 * n] = 0;
}

static int FromHex(const wchar_t *s, BYTE *out, DWORD max)
{
    DWORD n = 0;
    while (s[0] && s[1] && n < max) {
        int a, b;
        a = (s[0] >= L'0' && s[0] <= L'9') ? s[0] - L'0' : (s[0] >= L'A' && s[0] <= L'F') ? s[0] - L'A' + 10 : -1;
        b = (s[1] >= L'0' && s[1] <= L'9') ? s[1] - L'0' : (s[1] >= L'A' && s[1] <= L'F') ? s[1] - L'A' + 10 : -1;
        if (a < 0 || b < 0) return -1;
        out[n++] = (BYTE)(a * 16 + b);
        s += 2;
    }
    return (int)n;
}

static void OnlineSave(void)
{
    wchar_t ini[MAX_PATH + 40], hex[2400];
    DATA_BLOB in, out;
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0]) return;
    WritePrivateProfileStringW(L"online", L"key", gOsKey, ini);
    WritePrivateProfileStringW(L"online", L"user", gOsUser, ini);
    WritePrivateProfileStringW(L"online", L"lang", gOsLang, ini);
    hex[0] = 0;
    if (gOsPass[0]) {
        in.pbData = (BYTE *)gOsPass;
        in.cbData = (DWORD)((wcslen(gOsPass) + 1) * sizeof(wchar_t));
        if (CryptProtectData(&in, L"BK", NULL, NULL, NULL, 0, &out)) {
            if (out.cbData < 1100) HexOf(out.pbData, out.cbData, hex);
            LocalFree(out.pbData);
        }
    }
    WritePrivateProfileStringW(L"online", L"pass", hex, ini);
}

static void OnlineLoad(void)
{
    wchar_t ini[MAX_PATH + 40], hex[2400], loc[90];
    int i;
    IniPath(ini, MAX_PATH + 40);
    /* default language = the Windows language, if it is in the list */
    wcscpy(gOsLang, L"en");
    if (GetUserDefaultLocaleName(loc, 90) > 0) {
        wchar_t two[3];
        two[0] = (wchar_t)((loc[0] >= L'A' && loc[0] <= L'Z') ? loc[0] + 32 : loc[0]);
        two[1] = (wchar_t)((loc[1] >= L'A' && loc[1] <= L'Z') ? loc[1] + 32 : loc[1]);
        two[2] = 0;
        if (!wcscmp(two, L"pt")) wcscpy(two, L"pt-pt");
        if (!wcscmp(two, L"zh")) wcscpy(two, L"zh-cn");
        for (i = 0; i < OS_NLANG; i++) if (!_wcsicmp(kLangCode[i], two)) { wcscpy(gOsLang, kLangCode[i]); break; }
    }
    if (!ini[0] || GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) return;
    GetPrivateProfileStringW(L"online", L"key", L"", gOsKey, 256, ini);
    GetPrivateProfileStringW(L"online", L"user", L"", gOsUser, 128, ini);
    GetPrivateProfileStringW(L"online", L"lang", gOsLang, gOsLang, 16, ini);
    GetPrivateProfileStringW(L"online", L"pass", L"", hex, 2400, ini);
    if (hex[0]) {
        static BYTE raw[1200];
        int n = FromHex(hex, raw, 1200);
        if (n > 0) {
            DATA_BLOB in, out;
            in.pbData = raw;
            in.cbData = (DWORD)n;
            if (CryptUnprotectData(&in, NULL, NULL, NULL, NULL, 0, &out)) {
                if (out.cbData >= sizeof(wchar_t) && out.cbData < sizeof(gOsPass)) {
                    memcpy(gOsPass, out.pbData, out.cbData);
                    gOsPass[127] = 0;
                }
                LocalFree(out.pbData);
            }
        }
    }
}

/* ---------------------------------------------------------------- window */
static void OnTell(const wchar_t *msg)            /* status line + screen reader announcement */
{
    if (hOnStatus) SetWindowTextW(hOnStatus, msg);
    SpeakViaReader(msg);
}

static void OnResume(void)
{
    if (gPausedForSearch) {
        gPausedForSearch = 0;
        if (MediaOpen() && gState == ST_PAUSE) TogglePlay();
    }
}

static int OnLangIndex(void)
{
    int i;
    for (i = 0; i < OS_NLANG; i++) if (!_wcsicmp(kLangCode[i], gOsLang)) return i;
    return 0;
}

static const wchar_t *OnLangName(const wchar_t *code)
{
    int i;
    for (i = 0; i < OS_NLANG; i++) if (!_wcsicmp(kLangCode[i], code)) return kLangName[i];
    return code;
}

static void OnBusy(int b)
{
    gOnBusy = b;
    if (hOnSearch) EnableWindow(hOnSearch, !b);
    if (hOnDown) EnableWindow(hOnDown, !b);
}

typedef struct { wchar_t query[300], lang[16]; } OsSearchJob;
typedef struct { int ok, n; wchar_t err[300], query[300], lang[16]; OsResult res[OS_MAXRES]; } OsSearchOut;
typedef struct { long long fileId; wchar_t dest[1100], video[1100], lang[16]; } OsDownJob;
typedef struct { int ok; wchar_t err[300], dest[1100], video[1100]; } OsDownOut;

static DWORD WINAPI OsSearchThread(LPVOID p)
{
    OsSearchJob *job = (OsSearchJob *)p;
    OsSearchOut *out = (OsSearchOut *)calloc(1, sizeof(OsSearchOut));
    if (out) {
        wcscpy(out->query, job->query);
        wcscpy(out->lang, job->lang);
        out->ok = OsSearch(job->query, job->lang, out->res, &out->n, out->err);
        if (!PostMessageW(hMain, WM_OS_SEARCH, 0, (LPARAM)out)) free(out);
    }
    free(job);
    return 0;
}

static DWORD WINAPI OsDownThread(LPVOID p)
{
    OsDownJob *job = (OsDownJob *)p;
    OsDownOut *out = (OsDownOut *)calloc(1, sizeof(OsDownOut));
    if (out) {
        wcscpy(out->dest, job->dest);
        wcscpy(out->video, job->video);
        out->ok = OsDownload(job->fileId, job->dest, out->err);
        if (!PostMessageW(hMain, WM_OS_DOWN, 0, (LPARAM)out)) free(out);
    }
    free(job);
    return 0;
}

static void OsFolder(wchar_t *out, size_t n)       /* Documents\BK Multimedia Player\Subtitles */
{
    wchar_t d[MAX_PATH];
    out[0] = 0;
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PERSONAL, NULL, 0, d)))
        Fmt(out, n, L"%ls\\BK Multimedia Player\\Subtitles", d);
}

/* "My Movie.en.srt": a safe name from the video name and the language */
static void OsFileName(const wchar_t *video, const wchar_t *lang, wchar_t *out, size_t n)
{
    wchar_t b[300], l[20];
    const wchar_t *f = FileName(video);
    wchar_t *dot;
    size_t i, o = 0;
    for (i = 0; f[i] && o < 299; i++) {
        wchar_t c = f[i];
        b[o++] = (c < 32 || wcschr(L"\\/:*?\"<>|", c)) ? L'_' : c;
    }
    b[o] = 0;
    dot = wcsrchr(b, L'.');
    if (dot && dot != b && wcslen(dot) <= 5) *dot = 0;
    while (b[0] == L' ') memmove(b, b + 1, wcslen(b) * sizeof(wchar_t));
    if (!b[0]) wcscpy(b, L"subtitle");
    if (wcslen(b) > 80) b[80] = 0;
    o = 0;
    for (i = 0; lang[i] && o < 18; i++) if (IsAl(lang[i]) || lang[i] == L'-') l[o++] = lang[i];
    l[o] = 0;
    if (l[0]) Fmt(out, n, L"%ls.%ls.srt", b, l);
    else Fmt(out, n, L"%ls.srt", b);
}

static void OnLabel(int num, const OsResult *r, wchar_t *out, size_t n)
{
    wchar_t t[600], part[200];
    Fmt(t, 600, L"%d. %ls", num, r->title[0] ? r->title : L"Subtitle");
    if (r->year > 0) { Fmt(part, 200, L" (%d)", r->year); wcscat(t, part); }
    if (r->season > 0) { Fmt(part, 200, L", season %d episode %d", r->season, r->episode); wcscat(t, part); }
    if (r->release[0]) {
        wchar_t rel[70];
        wcsncpy(rel, r->release, 60); rel[60] = 0;
        Fmt(part, 200, L", %ls", rel); wcscat(t, part);
    }
    {
        wchar_t lc[16];
        wcsncpy(lc, r->lang, 15); lc[15] = 0;
        CharLowerBuffW(lc, (DWORD)wcslen(lc));
        Fmt(part, 200, L", %ls", OnLangName(lc)); wcscat(t, part);
    }
    if (r->downloads > 0) { Fmt(part, 200, L", %d downloads", r->downloads); wcscat(t, part); }
    if (r->hearing) wcscat(t, L", for hearing impaired");
    Fmt(out, n, L"%ls", t);
}

static int VideoIsOpen(void) { return MediaOpen() && gCur >= 0 && gCur < gN; }

static void DoOnlineSearch(void)
{
    OsSearchJob *job;
    wchar_t q[300];
    int li;
    if (gOnBusy) return;
    if (!VideoIsOpen()) {
        MessageBoxW(hOn, L"Play a video first, then search for its subtitles.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        return;
    }
    GetWindowTextW(hOnKey, gOsKey, 256);
    if (!gOsKey[0]) {
        MessageBoxW(hOn, L"To search online you need a free OpenSubtitles API key. Use \"Get a free API key\", then paste the key in the API key box and press Save account.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        SetFocus(hOnKey);
        return;
    }
    GetWindowTextW(hOnQuery, q, 300);
    { size_t ln = wcslen(q); while (ln && q[ln - 1] == L' ') q[--ln] = 0; }
    if (!q[0]) {
        MessageBoxW(hOn, L"Type some words to search for.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        SetFocus(hOnQuery);
        return;
    }
    li = (int)SendMessageW(hOnLang, CB_GETCURSEL, 0, 0);
    if (li < 0 || li >= OS_NLANG) li = 0;
    wcscpy(gOsLang, kLangCode[li]);
    OnlineSave();
    job = (OsSearchJob *)calloc(1, sizeof(OsSearchJob));
    if (!job) return;
    wcscpy(job->query, q);
    wcscpy(job->lang, gOsLang);
    if (gState == ST_PLAY && !gPausedForSearch) { TogglePlay(); gPausedForSearch = 1; }   /* pause while searching */
    OnBusy(1);
    OnTell(L"Searching for subtitles. Please wait.");
    { HANDLE t = CreateThread(NULL, 0, OsSearchThread, job, 0, NULL); if (t) CloseHandle(t); else { free(job); OnBusy(0); } }
}

static void DoOnlineDownload(void)
{
    OsDownJob *job;
    int sel;
    wchar_t folder[MAX_PATH + 40], name[300];
    if (gOnBusy) return;
    sel = (int)SendMessageW(hOnList, LB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= gOsResN) {
        MessageBoxW(hOn, L"Choose a subtitle from the results first.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!VideoIsOpen()) {
        MessageBoxW(hOn, L"Play a video first.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        return;
    }
    job = (OsDownJob *)calloc(1, sizeof(OsDownJob));
    if (!job) return;
    OsFolder(folder, MAX_PATH + 40);
    OsFileName(gPl[gCur], gOsRes[sel].lang, name, 300);
    job->fileId = gOsRes[sel].fileId;
    Fmt(job->dest, 1100, L"%ls\\%ls", folder, name);
    Fmt(job->video, 1100, L"%ls", gPl[gCur]);
    wcscpy(job->lang, gOsRes[sel].lang);
    OnBusy(1);
    OnTell(L"Downloading subtitle. Please wait.");
    { HANDLE t = CreateThread(NULL, 0, OsDownThread, job, 0, NULL); if (t) CloseHandle(t); else { free(job); OnBusy(0); } }
}

/* called from the main window when the search thread finishes */
static void OnSearchDone(OsSearchOut *o)
{
    OnBusy(0);
    if (!hOn) { OnResume(); return; }
    if (!o->ok) {
        OnTell(o->err);
        MessageBoxW(hOn, o->err, APP_NAME, MB_OK | MB_ICONWARNING);
        OnResume();
        return;
    }
    SendMessageW(hOnList, LB_RESETCONTENT, 0, 0);
    gOsResN = o->n;
    memcpy(gOsRes, o->res, sizeof(OsResult) * (size_t)o->n);
    if (o->n == 0) {
        wchar_t m[500];
        Fmt(m, 500, L"No subtitles found for %ls in %ls. Try fewer words or another language.", o->query, OnLangName(o->lang));
        OnTell(m);
        MessageBoxW(hOn, m, APP_NAME, MB_OK | MB_ICONINFORMATION);
        SetFocus(hOnQuery);
        return;
    }
    {
        int i;
        wchar_t lab[800], m[100];
        for (i = 0; i < o->n; i++) {
            OnLabel(i + 1, &o->res[i], lab, 800);
            SendMessageW(hOnList, LB_ADDSTRING, 0, (LPARAM)lab);
        }
        SendMessageW(hOnList, LB_SETCURSEL, 0, 0);
        Fmt(m, 100, L"%d subtitles found. Choose one to download.", o->n);
        OnTell(m);
    }
    SetFocus(hOnList);
}

static void OnDownloadDone(OsDownOut *o)
{
    wchar_t m[800];
    OnBusy(0);
    if (!o->ok) {
        OnTell(o->err);
        MessageBoxW(hOn ? hOn : hMain, o->err, APP_NAME, MB_OK | MB_ICONWARNING);
        OnResume();
        return;
    }
    {
        int here = VideoIsOpen() && !_wcsicmp(gPl[gCur], o->video);
        wchar_t folder[MAX_PATH + 40], ini[MAX_PATH + 40], key[24], old[1100];
        int n = 1;
        OsFolder(folder, MAX_PATH + 40);
        if (here) n = SubLoadFile(o->dest);
        if (n == 0) {
            DeleteFileW(o->dest);
            Fmt(m, 800, L"The downloaded file has no readable subtitles. Try another one.");
            OnTell(m);
            MessageBoxW(hOn ? hOn : hMain, m, APP_NAME, MB_OK | MB_ICONWARNING);
            OnResume();
            return;
        }
        IniPath(ini, MAX_PATH + 40);
        old[0] = 0;
        if (ini[0]) {                                   /* an older downloaded file for this video is replaced */
            Fmt(key, 24, L"f%08X", SubHash(o->video));
            GetPrivateProfileStringW(L"subfile", key, L"", old, 1100, ini);
            if (old[0] && _wcsicmp(old, o->dest) && !_wcsnicmp(old, folder, wcslen(folder))) DeleteFileW(old);
        }
        SubRemember(o->video, o->dest);
        if (here) {
            gSubRead = 1;
            gSubShow = 1;
            SubSave();
            if (hSub) SubSyncUi();
            Fmt(m, 800, L"Subtitle downloaded and loaded, %d lines. Saved in Documents, BK Multimedia Player, Subtitles. Read subtitles aloud is on.", gCueN);
        } else {
            Fmt(m, 800, L"Subtitle downloaded and saved in Documents, BK Multimedia Player, Subtitles. It loads when you play this video.");
        }
    }
    OnTell(m);
    MessageBoxW(hOn ? hOn : hMain, m, APP_NAME, MB_OK | MB_ICONINFORMATION);
    OnResume();
}

static void DoDeleteDownloaded(void)
{
    wchar_t ini[MAX_PATH + 40], key[24], saved[1100];
    if (!VideoIsOpen()) { MessageBoxW(hOn, L"Play a video first.", APP_NAME, MB_OK | MB_ICONINFORMATION); return; }
    IniPath(ini, MAX_PATH + 40);
    saved[0] = 0;
    if (ini[0]) {
        Fmt(key, 24, L"f%08X", SubHash(gPl[gCur]));
        GetPrivateProfileStringW(L"subfile", key, L"", saved, 1100, ini);
    }
    if (!saved[0]) { OnTell(L"No downloaded subtitle for this video."); MessageBoxW(hOn, L"No downloaded subtitle for this video.", APP_NAME, MB_OK | MB_ICONINFORMATION); return; }
    DeleteFileW(saved);
    SubRemember(gPl[gCur], NULL);
    SubClear();
    if (hSub) SubSyncUi();
    OnTell(L"Downloaded subtitle deleted.");
    MessageBoxW(hOn, L"Downloaded subtitle deleted.", APP_NAME, MB_OK | MB_ICONINFORMATION);
}

static void OnSaveAccount(void)
{
    GetWindowTextW(hOnKey, gOsKey, 256);
    GetWindowTextW(hOnUser, gOsUser, 128);
    GetWindowTextW(hOnPass, gOsPass, 128);
    gOsToken[0] = 0;
    gOsHost[0] = 0;
    OnlineSave();
    OnTell(L"Account and API key saved.");
}

static LRESULT CALLBACK OnProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDO_SEARCH: DoOnlineSearch(); break;
        case IDO_DOWN:   DoOnlineDownload(); break;
        case IDO_DELETE: DoDeleteDownloaded(); break;
        case IDO_LANG:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int li = (int)SendMessageW(hOnLang, CB_GETCURSEL, 0, 0);
                if (li >= 0 && li < OS_NLANG) { wcscpy(gOsLang, kLangCode[li]); OnlineSave(); }
            }
            break;
        case IDO_LIST:
            if (HIWORD(wp) == LBN_DBLCLK) DoOnlineDownload();
            break;
        case IDOK:                                   /* Enter */
            if (GetFocus() == hOnList) DoOnlineDownload();
            else if (GetFocus() == hOnQuery) DoOnlineSearch();
            break;
        case IDO_SAVEACC: OnSaveAccount(); break;
        case IDO_GETKEY:
            OnTell(L"Opening the OpenSubtitles website. Sign in, create a consumer, and copy its API key.");
            ShellExecuteW(NULL, L"open", L"https://www.opensubtitles.com/consumers", NULL, NULL, SW_SHOWNORMAL);
            break;
        case IDO_CLEARACC:
            gOsKey[0] = gOsUser[0] = gOsPass[0] = 0;
            gOsToken[0] = 0; gOsHost[0] = 0;
            SetWindowTextW(hOnKey, L""); SetWindowTextW(hOnUser, L""); SetWindowTextW(hOnPass, L"");
            OnlineSave();
            OnTell(L"Key, username and password cleared.");
            break;
        case IDO_CLOSE:
        case IDCANCEL:
            SendMessageW(h, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_CLOSE:
        OnSaveAccount();
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        hOn = NULL; hOnStatus = NULL; hOnList = NULL; hOnSearch = NULL; hOnDown = NULL;
        OnResume();
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static HWND MkOn(const wchar_t *cls, const wchar_t *txt, DWORD ex, DWORD style, int id, int x, int y, int w, int hh)
{
    return CreateWindowExW(ex, cls, txt, WS_CHILD | WS_VISIBLE | style, x, y, w, hh,
                           hOn, (HMENU)(INT_PTR)id, gInst, NULL);
}

static void ShowOnline(void)
{
    RECT r;
    int i;
    wchar_t q[300];
    if (hOn) { SetForegroundWindow(hOn); return; }
    r.left = 0; r.top = 0; r.right = 620; r.bottom = 650;
    AdjustWindowRectEx(&r, WS_CAPTION | WS_SYSMENU, FALSE, 0);
    hOn = CreateWindowExW(0, L"BKOnWin", L"Online subtitles", WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                          CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
                          hMain, NULL, gInst, NULL);
    if (!hOn) return;
    gOsResN = 0;
    MkOn(L"STATIC", L"Search &words:", 0, SS_LEFT, 0, 12, 14, 140, 22);
    hOnQuery = MkOn(L"EDIT", L"", WS_EX_CLIENTEDGE, ES_AUTOHSCROLL | WS_TABSTOP, IDO_QUERY, 160, 10, 448, 26);
    MkOn(L"STATIC", L"Subtitle &language:", 0, SS_LEFT, 0, 12, 52, 146, 22);
    hOnLang = MkOn(L"COMBOBOX", L"", 0, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDO_LANG, 160, 48, 300, 320);
    for (i = 0; i < OS_NLANG; i++) SendMessageW(hOnLang, CB_ADDSTRING, 0, (LPARAM)kLangName[i]);
    SendMessageW(hOnLang, CB_SETCURSEL, (WPARAM)OnLangIndex(), 0);
    hOnSearch = MkOn(L"BUTTON", L"&Search", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_SEARCH, 12, 90, 130, 32);
    hOnStatus = MkOn(L"STATIC", L"", 0, SS_LEFT | SS_NOPREFIX, IDO_STATUS, 12, 130, 596, 40);
    MkOn(L"STATIC", L"&Results:", 0, SS_LEFT, 0, 12, 174, 100, 20);
    hOnList = MkOn(L"LISTBOX", L"Results", WS_EX_CLIENTEDGE, LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_TABSTOP, IDO_LIST, 12, 196, 596, 160);
    hOnDown = MkOn(L"BUTTON", L"&Download selected subtitle", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_DOWN, 12, 364, 230, 32);
    MkOn(L"BUTTON", L"D&elete the downloaded subtitle for this video", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_DELETE, 250, 364, 358, 32);

    MkOn(L"STATIC", L"Account and API key (a free API key is needed; username and password are optional)", 0, SS_LEFT, 0, 12, 412, 596, 22);
    MkOn(L"STATIC", L"API &key:", 0, SS_LEFT, 0, 12, 444, 200, 22);
    hOnKey = MkOn(L"EDIT", L"", WS_EX_CLIENTEDGE, ES_AUTOHSCROLL | WS_TABSTOP, IDO_KEY, 260, 440, 348, 26);
    MkOn(L"STATIC", L"OpenSubtitles user&name:", 0, SS_LEFT, 0, 12, 480, 240, 22);
    hOnUser = MkOn(L"EDIT", L"", WS_EX_CLIENTEDGE, ES_AUTOHSCROLL | WS_TABSTOP, IDO_USER, 260, 476, 348, 26);
    MkOn(L"STATIC", L"OpenSubtitles &password:", 0, SS_LEFT, 0, 12, 516, 240, 22);
    hOnPass = MkOn(L"EDIT", L"", WS_EX_CLIENTEDGE, ES_AUTOHSCROLL | ES_PASSWORD | WS_TABSTOP, IDO_PASS, 260, 512, 348, 26);
    MkOn(L"BUTTON", L"Sa&ve account", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_SAVEACC, 12, 556, 140, 32);
    MkOn(L"BUTTON", L"&Get a free API key", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_GETKEY, 160, 556, 190, 32);
    MkOn(L"BUTTON", L"Cle&ar all", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_CLEARACC, 358, 556, 130, 32);
    MkOn(L"BUTTON", L"&Close", 0, BS_PUSHBUTTON | WS_TABSTOP, IDO_CLOSE, 12, 600, 110, 32);

    EnumChildWindows(hOn, SetFontProc, (LPARAM)gFont);
    SetWindowTextW(hOnKey, gOsKey);
    SetWindowTextW(hOnUser, gOsUser);
    SetWindowTextW(hOnPass, gOsPass);
    q[0] = 0;
    if (VideoIsOpen()) SearchWords(gPl[gCur], q, 300);
    SetWindowTextW(hOnQuery, q);
    if (!VideoIsOpen()) OnTell(L"Play a video first, then search for its subtitles.");
    else {
        wchar_t m[300];
        Fmt(m, 300, L"Searching in %ls. Edit the words if needed, then press Search.", OnLangName(gOsLang));
        OnTell(m);
    }
    SetFocus(hOnQuery);
}

/* ------------------------------------------- video mode, full screen, menu */
static void ShowControlsAll(int show)
{
    HWND a[] = { hOpen, hFolder, hRemove, hClear, hShuffle, hRepeat, hTutBtn, hUpdBtn, hList, hStatus,
                 hPrev, hPlay, hStop, hNext, hEqBtn, hSubBtn, hPosLbl, hPos, hTime, hVolLbl, hVol, hVolTxt };
    size_t i;
    for (i = 0; i < sizeof(a) / sizeof(a[0]); i++) {
        if (!a[i]) continue;
        if (show) { EnableWindow(a[i], TRUE); ShowWindow(a[i], SW_SHOW); }
        else      { ShowWindow(a[i], SW_HIDE); EnableWindow(a[i], FALSE); }   /* gone from the screen, Tab and screen readers */
    }
    if (show) EnableWindow(hPos, MediaOpen());
    if (show && !gAudioCtl) AudioCtlApply();
}

static void ToggleFull(void)
{
    if (!gFull) {
        MONITORINFO mi;
        if (!gHasVideo) return;
        gSaveStyle = (LONG)GetWindowLongW(hMain, GWL_STYLE);
        gSavePl.length = sizeof(gSavePl);
        GetWindowPlacement(hMain, &gSavePl);
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(MonitorFromWindow(hMain, MONITOR_DEFAULTTONEAREST), &mi);
        SetMenu(hMain, NULL);                      /* full screen: no menu bar (Applications key still opens the menus) */
        SetWindowLongW(hMain, GWL_STYLE, (LONG)(gSaveStyle & ~WS_OVERLAPPEDWINDOW));
        gFull = 1;
        SetWindowPos(hMain, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        gFull = 0;
        SetMenu(hMain, gVideoUi ? NULL : gMenuBar);
        SetWindowLongW(hMain, GWL_STYLE, gSaveStyle);
        SetWindowPlacement(hMain, &gSavePl);
        SetWindowPos(hMain, NULL, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
}

/* video playing => only the video; audio / nothing => everything */
static void UpdateMode(void)
{
    int v = ((gPlayer || gVlc) && gHasVideo && !gShowControls) ? 1 : 0;
    int changed;
    if (gFull && !gHasVideo && !v) {
        /* leaving video: leave full screen too */
        gFull = 1;
        ToggleFull();
    }
    changed = (v != gVideoUi);
    if (changed) {
        gVideoUi = v;
        if (!gFull) SetMenu(hMain, v ? NULL : gMenuBar);   /* video only: no menu bar on the screen */
        ShowControlsAll(!v);
        ShowWindow(hVideo, SW_SHOW);
        SetFocus(v ? hMain : hList);
    }
    Layout();
    if (changed)       /* wipe whatever the hidden buttons left behind and redraw the picture */
        RedrawWindow(hMain, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
}

static const wchar_t *kMenuNames[5] = { L"&File", L"&Audio", L"&Video", L"&Subtitle", L"&Help" };

/* the four menus: 0 File, 1 Audio, 2 Video, 3 Subtitle (check marks and Play/Pause are set when one opens) */

/* ====================================================================== BACKUP AND RESTORE
 * Everything the player remembers (sound effects, equaliser presets, subtitle and voice settings, video settings, where you
 * stopped in each video, saved subtitle files, accounts of online subtitles) lives in one file: settings.ini.
 * Backup copies it to a file you choose.  Restore puts a backup back: the current settings are first kept as
 * settings.before-restore.ini, then the player restarts itself and starts with the restored settings. */
static void SettingsDir(wchar_t *dir, size_t n)
{
    wchar_t ini[MAX_PATH + 40], *sl;
    IniPath(ini, MAX_PATH + 40);
    Fmt(dir, n, L"%ls", ini);
    sl = wcsrchr(dir, L'\\');
    if (sl) *sl = 0; else dir[0] = 0;
}

static void SaveEverythingNow(void)           /* flush what is only kept in memory until now */
{
    EqSave();
    SubSave();
    VlcSaveSettings();
    OnlineSave();
}

static void DoBackup(void)
{
    wchar_t ini[MAX_PATH + 40], dst[MAX_PATH] = L"";
    OPENFILENAMEW ofn;
    SYSTEMTIME st;
    SaveEverythingNow();
    IniPath(ini, MAX_PATH + 40);
    if (!ini[0] || GetFileAttributesW(ini) == INVALID_FILE_ATTRIBUTES) {
        MessageBoxW(hMain, L"There are no saved settings yet. Change a setting first, then make the backup.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        return;
    }
    GetLocalTime(&st);
    Fmt(dst, MAX_PATH, L"BK Player backup %04d-%02d-%02d.bkbackup", st.wYear, st.wMonth, st.wDay);
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMain;
    ofn.lpstrFilter = L"BK Player backup (*.bkbackup)\0*.bkbackup\0All files\0*.*\0";
    ofn.lpstrFile = dst;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = L"bkbackup";
    ofn.lpstrTitle = L"Backup all settings";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetSaveFileNameW(&ofn)) return;
    if (CopyFileW(ini, dst, FALSE)) {
        wchar_t msg[MAX_PATH + 80];
        Fmt(msg, MAX_PATH + 80, L"Backup saved: %ls", dst);
        MessageBoxW(hMain, msg, APP_NAME, MB_OK | MB_ICONINFORMATION);
    } else {
        MessageBoxW(hMain, L"The backup could not be saved. Choose another folder.", APP_NAME, MB_OK | MB_ICONWARNING);
    }
}

static int LooksLikeSettings(const wchar_t *path)
{
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    char buf[4096];
    DWORD got = 0, i;
    int ok = 0;
    if (f == INVALID_HANDLE_VALUE) return 0;
    if (GetFileSize(f, NULL) > 20u * 1024u * 1024u) { CloseHandle(f); return 0; }
    if (ReadFile(f, buf, sizeof(buf) - 1, &got, NULL)) {
        buf[got] = 0;
        for (i = 0; i < got; i++)
            if (buf[i] == '[' && (i == 0 || buf[i - 1] == '\n')) { ok = 1; break; }      /* an ini section */
        if (got >= 2 && (unsigned char)buf[0] == 0xFF && (unsigned char)buf[1] == 0xFE) ok = 1;   /* UTF-16 ini */
    }
    CloseHandle(f);
    return ok;
}

static void DoRestore(void)
{
    wchar_t src[MAX_PATH] = L"", dir[MAX_PATH], ini[MAX_PATH + 40], keep[MAX_PATH + 60], pend[MAX_PATH + 60], q[MAX_PATH + 300];
    wchar_t exe[MAX_PATH], cmd[MAX_PATH * 2 + 80];
    OPENFILENAMEW ofn;
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMain;
    ofn.lpstrFilter = L"BK Player backup (*.bkbackup;*.ini)\0*.bkbackup;*.ini\0All files\0*.*\0";
    ofn.lpstrFile = src;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrTitle = L"Restore settings from a backup";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY;
    if (!GetOpenFileNameW(&ofn)) return;
    if (!LooksLikeSettings(src)) {
        MessageBoxW(hMain, L"That file is not a BK Player backup.", APP_NAME, MB_OK | MB_ICONWARNING);
        return;
    }
    Fmt(q, MAX_PATH + 300, L"Restore the settings from %ls?\n\nYour current settings are kept as settings.before-restore.ini. The player restarts itself to use the restored settings.", FileName(src));
    if (MessageBoxW(hMain, q, APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES) return;

    SaveEverythingNow();
    SettingsDir(dir, MAX_PATH);
    IniPath(ini, MAX_PATH + 40);
    Fmt(keep, MAX_PATH + 60, L"%ls\\settings.before-restore.ini", dir);
    Fmt(pend, MAX_PATH + 60, L"%ls\\settings.restore", dir);
    if (GetFileAttributesW(ini) != INVALID_FILE_ATTRIBUTES) CopyFileW(ini, keep, FALSE);
    if (!CopyFileW(src, pend, FALSE)) {
        MessageBoxW(hMain, L"The backup could not be read. Nothing was changed.", APP_NAME, MB_OK | MB_ICONWARNING);
        return;
    }
    /* the new copy of the player starts a moment after this one has closed, and swaps the files at its start */
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    Fmt(cmd, MAX_PATH * 2 + 80, L"cmd.exe /c ping -n 3 127.0.0.1 >nul & start \"\" \"%ls\"", exe);
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    memset(&pi, 0, sizeof(pi));
    if (CreateProcessW(NULL, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        DestroyWindow(hMain);
    } else {
        MessageBoxW(hMain, L"The settings are ready. Close the player and open it again to use them.", APP_NAME, MB_OK | MB_ICONINFORMATION);
    }
}

/* first thing at start: a restore that was prepared by the previous run replaces settings.ini */
static void ApplyPendingRestore(void)
{
    wchar_t dir[MAX_PATH], ini[MAX_PATH + 40], pend[MAX_PATH + 60];
    SettingsDir(dir, MAX_PATH);
    if (!dir[0]) return;
    IniPath(ini, MAX_PATH + 40);
    Fmt(pend, MAX_PATH + 60, L"%ls\\settings.restore", dir);
    if (GetFileAttributesW(pend) == INVALID_FILE_ATTRIBUTES) return;
    MoveFileExW(pend, ini, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED);
}

static HMENU BuildSub(int which)
{
    HMENU m = CreatePopupMenu();
    if (!m) return NULL;
    switch (which) {
    case 0:
        AppendMenuW(m, MF_STRING, IDC_OPEN, L"&Open files...\tCtrl+O");
        AppendMenuW(m, MF_STRING, IDC_FOLDER, L"Add fol&der...");
        AppendMenuW(m, MF_STRING, IDM_NETCLIP, L"Play network &stream from the clipboard");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_SHELL, L"Pla&y with BK Multimedia Player in the Explorer menu");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_BACKUP, L"&Backup all settings...");
        AppendMenuW(m, MF_STRING, ID_RESTORE, L"&Restore settings from a backup...");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_EXIT, L"E&xit");
        break;
    case 1:
        AppendMenuW(m, MF_STRING, ID_SHOWPLAY, L"Show player &controls and song list\tF2");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDC_PLAY, L"&Play\tSpace");
        AppendMenuW(m, MF_STRING, IDC_STOP, L"&Stop\tS");
        AppendMenuW(m, MF_STRING, IDC_NEXT, L"&Next\tN");
        AppendMenuW(m, MF_STRING, IDC_PREV, L"Pre&vious\tP");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_VOLUP, L"Volume &up\tUp arrow");
        AppendMenuW(m, MF_STRING, ID_VOLDN, L"Volume &down\tDown arrow");
        AppendMenuW(m, MF_STRING, ID_BACK, L"Bac&k 10 seconds\tShift+Left");
        AppendMenuW(m, MF_STRING, ID_FWD, L"For&ward 10 seconds\tShift+Right");
        AppendMenuW(m, MF_STRING, IDM_AUDEARLY, L"Sound earlier (audio dela&y -50 ms)\tJ");
        AppendMenuW(m, MF_STRING, IDM_AUDLATE, L"Sound later (audio delay +50 &ms)\tK");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_EQ, L"E&qualiser...\tE");
        AppendMenuW(m, MF_STRING, ID_RV, L"Rever&b...\tR");
        AppendMenuW(m, MF_STRING, ID_ECHO, L"E&cho and surround echo...\tC");
        AppendMenuW(m, MF_STRING, ID_SUBW, L"Subw&oofer...\tW");
        AppendMenuW(m, MF_STRING, ID_FX, L"Special e&ffects...\tX");
        AppendMenuW(m, MF_STRING, ID_STEREO, L"S&tereo options...\tB");
        {
            HMENU more = CreatePopupMenu();
            AppendMenuW(more, MF_STRING, ID_GP0, L"&Virtualizer 3D...\tV");
            AppendMenuW(more, MF_STRING, ID_GP1, L"&Bass boost...\tL");
            AppendMenuW(more, MF_STRING, ID_GP2, L"&Amplifier...\tA");
            AppendMenuW(more, MF_STRING, ID_GP3, L"Speaker &delay...\tD");
            AppendMenuW(more, MF_STRING, ID_GP4, L"&Surround 5.1, 7.1, 9.1...\tZ");
            AppendMenuW(more, MF_STRING, ID_GP5, L"Sound &mastering...\tM");
            AppendMenuW(m, MF_POPUP, (UINT_PTR)more, L"&More sound effects");
        }
        AppendMenuW(m, MF_STRING, ID_INSTR, L"&Instruments: piano, tabla, violin, flute, drum set, mridangam...\tCtrl+I");
        AppendMenuW(m, MF_STRING, ID_RECSTUDIO, L"Studio &recording: record yourself with the song...\tCtrl+Shift+R");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_SHUF, L"S&huffle");
        AppendMenuW(m, MF_STRING, ID_REP, L"Rep&eat all");
        break;
    case 2:
        AppendMenuW(m, MF_STRING, ID_FULL, L"&Full screen\tF");
        AppendMenuW(m, MF_STRING, ID_SHOWCTRL, L"Show &controls on screen\tF2");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        {
            HMENU at = CreatePopupMenu();
            AppendMenuW(at, MF_STRING | MF_GRAYED, IDM_ATRK, L"...");
            AppendMenuW(m, MF_POPUP, (UINT_PTR)at, L"&Audio track of the video");
        }
        AppendMenuW(m, MF_STRING, IDM_ANEXT, L"Next audio trac&k\tF3");
        AppendMenuW(m, MF_STRING, IDM_APREV, L"Previous audio trac&k\tShift+F3");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kSpeedName, 9, IDM_SPEED), L"Playback &speed\t[  ]  =");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kAspName, 9, IDM_ASPECT), L"Aspect ra&tio\tQ");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kCropName, 9, IDM_CROP), L"C&rop");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kZoomName, 5, IDM_ZOOM), L"&Zoom");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kDeintName, 10, IDM_DEINT), L"&Deinterlace");
        AppendMenuW(m, MF_POPUP, (UINT_PTR)MkRadio(kRotName, 8, IDM_ROT), L"Rotate and &flip");
        AppendMenuW(m, MF_STRING, IDM_ADJ, L"Video &adjustments and delays...\tI");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_SNAP, L"Take s&napshot\tShift+S");
        AppendMenuW(m, MF_STRING, IDM_FRAME, L"Frame b&y frame\t.");
        AppendMenuW(m, MF_STRING, IDM_ABLOOP, L"A-B &loop\tU");
        AppendMenuW(m, MF_STRING, IDM_CHNEXT, L"Ne&xt chapter\tPage Down");
        AppendMenuW(m, MF_STRING, IDM_CHPREV, L"Previous c&hapter\tPage Up");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_HWDEC, L"&Hardware decoding (VLC engine)");
        AppendMenuW(m, MF_STRING, IDM_RESUME, L"Continue where I &stopped");
        AppendMenuW(m, MF_STRING, IDM_ONTOP, L"Always on &top");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_YT, L"&YouTube...\tY");
        AppendMenuW(m, MF_STRING, ID_CODECS, L"Video c&odecs...");
        break;
    case 4:
        AppendMenuW(m, MF_STRING, ID_TUTORIAL, L"&Show tutorial");
        AppendMenuW(m, MF_STRING, ID_UPDATE, L"Check for &updates...");
        break;
    default:
        AppendMenuW(m, MF_STRING, ID_SUB, L"Subtit&les...\tT");
        AppendMenuW(m, MF_STRING, ID_ONLINE, L"Onl&ine subtitles...\tO");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, ID_SUBSHOW, L"&Show subtitles on screen");
        AppendMenuW(m, MF_STRING, ID_SUBREAD, L"&Read subtitles aloud");
        AppendMenuW(m, MF_SEPARATOR, 0, NULL);
        AppendMenuW(m, MF_STRING, IDM_SUBEARLY, L"Subtitles earl&ier (-50 ms)\tG");
        AppendMenuW(m, MF_STRING, IDM_SUBLATE, L"Subtitles &later (+50 ms)\tH");
        break;
    }
    return m;
}

/* the menu bar: File, Audio, Video, Subtitle. Press Alt (or F10) to move into it. */
static HMENU BuildMenuBar(void)
{
    HMENU bar = CreateMenu();
    int i;
    if (!bar) return NULL;
    for (i = 0; i < 5; i++) AppendMenuW(bar, MF_POPUP | MF_STRING, (UINT_PTR)BuildSub(i), kMenuNames[i]);
    return bar;
}

/* set check marks and the Play / Pause and Full screen wording just before a menu opens */
static void MenuRefresh(HMENU hm)
{
    CheckMenuItem(hm, ID_SHUF, MF_BYCOMMAND | (SendMessageW(hShuffle, BM_GETCHECK, 0, 0) == BST_CHECKED ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_REP, MF_BYCOMMAND | (SendMessageW(hRepeat, BM_GETCHECK, 0, 0) == BST_CHECKED ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_SHELL, MF_BYCOMMAND | (ShellIsOn() ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_SHOWPLAY, MF_BYCOMMAND | (gAudioCtl ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_SHOWCTRL, MF_BYCOMMAND | (gShowControls ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_SUBSHOW, MF_BYCOMMAND | (gSubShow ? MF_CHECKED : MF_UNCHECKED));
    CheckMenuItem(hm, ID_SUBREAD, MF_BYCOMMAND | (gSubRead ? MF_CHECKED : MF_UNCHECKED));
    VlcMenuRefresh(hm);
    ModifyMenuW(hm, IDC_PLAY, MF_BYCOMMAND | MF_STRING, IDC_PLAY, gState == ST_PLAY ? L"&Pause\tSpace" : L"&Play\tSpace");
    ModifyMenuW(hm, ID_FULL, MF_BYCOMMAND | MF_STRING, ID_FULL, gFull ? L"Exit &full screen\tF" : L"&Full screen\tF");
}

/* the Applications key / right click: the same four menus in one pop-up */
static void ShowMenu(void)
{
    HMENU m = CreatePopupMenu();
    RECT r;
    int i;
    if (!m) return;
    for (i = 0; i < 5; i++) AppendMenuW(m, MF_POPUP | MF_STRING, (UINT_PTR)BuildSub(i), kMenuNames[i]);

    GetWindowRect(hMain, &r);
    SetForegroundWindow(hMain);
    TrackPopupMenu(m, TPM_CENTERALIGN | TPM_VCENTERALIGN | TPM_RIGHTBUTTON,
                   (r.left + r.right) / 2, (r.top + r.bottom) / 2, 0, hMain, NULL);
    PostMessageW(hMain, WM_NULL, 0, 0);
    DestroyMenu(m);
}

static int ClassIs(HWND h, const wchar_t *c)
{
    wchar_t b[32];
    if (!h) return 0;
    if (!GetClassNameW(h, b, 32)) return 0;
    return _wcsicmp(b, c) == 0;
}

/* global keys; returns 1 when the key was used */
static int HandleKey(const MSG *m)
{
    int vk = (int)m->wParam;
    int ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    int shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    int alt   = (GetKeyState(VK_MENU) & 0x8000) != 0;
    int mods  = ctrl || shift || alt;
    HWND f = GetFocus();
    int inList  = (f == hList);
    int inTrack = (f == hPos || f == hVol);
    int inBtn   = ClassIs(f, L"Button");
    int v = gVideoUi;

    if (vk == VK_APPS || (vk == VK_F10 && !ctrl && !alt && (shift || gVideoUi || gFull))) {
        ShowMenu();
        return 1;
    }

    if (vk == VK_F3 && !alt && !ctrl) {
        VlcCommand(shift ? IDM_APREV : IDM_ANEXT);
        return 1;
    }
    if (vk == VK_F2 && !mods) {
        SendMessageW(hMain, WM_COMMAND, (WPARAM)((gHasVideo && (gPlayer || gVlc)) ? ID_SHOWCTRL : ID_SHOWPLAY), 0);
        return 1;
    }

    if (vk == 'S' && shift && !ctrl && !alt && (v || !inList)) { VlcCommand(IDM_SNAP); return 1; }

    switch (vk) {
    case VK_OEM_4:
    case VK_OEM_6:
    case VK_OEM_PLUS:
    case VK_OEM_PERIOD:
        if (mods || !MediaOpen()) return 0;
        if (vk == VK_OEM_4) VlcSpeedStep(-1);
        else if (vk == VK_OEM_6) VlcSpeedStep(1);
        else if (vk == VK_OEM_PLUS) SetRateIdx(3);
        else VlcFrameStep();
        return 1;
    case VK_NEXT:
    case VK_PRIOR:
        if (!v || mods) return 0;
        VlcChapter(vk == VK_NEXT ? 1 : -1);
        return 1;
    case VK_LEFT:
    case VK_RIGHT: {
        long secs;
        if (!v && !mods && inTrack) return 0;      /* sliders keep their own arrows */
        secs = ctrl ? 300 : alt ? 60 : shift ? 10 : 5;
        SeekRel(vk == VK_LEFT ? -secs * 1000 : secs * 1000);
        return 1;
    }
    case VK_UP:
    case VK_DOWN:
        if (!v && !mods && (inList || inTrack)) return 0;
        ChangeVol(vk == VK_UP ? 5 : -5);
        return 1;
    case VK_SPACE:
        if (ctrl || alt || shift) return 0;
        if (!v && inBtn) return 0;                 /* Space presses a focused button */
        TogglePlay();
        return 1;
    case VK_ESCAPE:
        if (gFull) { ToggleFull(); return 1; }
        return 0;
    case 'F':
    case 'S':
    case 'N':
    case 'P':
    case 'E':
    case 'R':
    case 'C':
    case 'W':
    case 'X':
    case 'B':
    case 'V':
    case 'L':
    case 'A':
    case 'D':
    case 'Z':
    case 'M':
    case 'T':
    case 'Y':
    case 'O':
    case 'G':
    case 'H':
    case 'J':
    case 'K':
    case 'U':
    case 'I':
    case 'Q':
        if (mods) return 0;
        if (!v && inList) return 0;                /* list type-ahead */
        if (vk == 'E') ShowStudio(0);
        else if (vk == 'R') ShowStudio(1);
        else if (vk == 'C') ShowStudio(2);
        else if (vk == 'W') ShowStudio(3);
        else if (vk == 'X') ShowStudio(4);
        else if (vk == 'B') ShowStudio(5);
        else if (vk == 'V') ShowStudio(6);
        else if (vk == 'L') ShowStudio(7);
        else if (vk == 'A') ShowStudio(8);
        else if (vk == 'D') ShowStudio(9);
        else if (vk == 'Z') ShowStudio(10);
        else if (vk == 'M') ShowStudio(11);
        else if (vk == 'T') ShowSubtitles();
        else if (vk == 'Y') ShowYoutube();
        else if (vk == 'O') ShowOnline();
        else if (vk == 'G') ChangeSubDelay(-50);
        else if (vk == 'H') ChangeSubDelay(50);
        else if (vk == 'J') ChangeAudDelay(-50);
        else if (vk == 'K') ChangeAudDelay(50);
        else if (vk == 'U') AbLoopStep();
        else if (vk == 'I') ShowVideoTools();
        else if (vk == 'Q') VlcCommand(IDM_ASPNEXT);
        else if (vk == 'F') { if (gHasVideo) ToggleFull(); }
        else if (vk == 'S') StopMedia();
        else if (vk == 'N') { int n = PickNext(1, 0); if (n >= 0) PlayIndex(n); }
        else { int n = PickNext(-1, 0); if (n >= 0) PlayIndex(n); }
        return 1;
    }
    return 0;
}

/* ---- which video codecs this Windows can decode (HD videos are usually H.264 or H.265 / HEVC) */
static int CountDecoders(DWORD fourcc, int hardwareOnly)
{
    static const BYTE d4[8] = { 0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71 };
    MFT_REGISTER_TYPE_INFO in;
    IMFActivate **pp = NULL;
    UINT32 n = 0, i;
    UINT32 flags = hardwareOnly ? MFT_ENUM_FLAG_HARDWARE
                                : (MFT_ENUM_FLAG_SYNCMFT | MFT_ENUM_FLAG_ASYNCMFT | MFT_ENUM_FLAG_HARDWARE);
    memset(&in, 0, sizeof(in));
    in.guidMajorType = MFMediaType_Video;
    in.guidSubtype.Data1 = fourcc;
    in.guidSubtype.Data2 = 0x0000;
    in.guidSubtype.Data3 = 0x0010;
    memcpy(in.guidSubtype.Data4, d4, 8);
    if (FAILED(MFTEnumEx(MFT_CATEGORY_VIDEO_DECODER, flags, &in, NULL, &pp, &n))) return 0;
    for (i = 0; i < n; i++) if (pp[i]) pp[i]->lpVtbl->Release(pp[i]);
    if (pp) CoTaskMemFree(pp);
    return (int)n;
}

static void ShowCodecs(void)
{
    static const struct { const wchar_t *name, *what; DWORD cc; } k[4] = {
        { L"H.264", L"most MP4 and HD videos", 0x34363248 },
        { L"H.265 (HEVC)", L"many HD and 4K videos, phone and camera videos", 0x43564548 },
        { L"VP9", L"many WebM and online videos", 0x30395056 },
        { L"AV1", L"newer online videos", 0x31305641 }
    };
    wchar_t msg[2000], line[400];
    int i;
    msg[0] = 0;
    for (i = 0; i < 4; i++) {
        int tot = CountDecoders(k[i].cc, 0);
        int hw  = CountDecoders(k[i].cc, 1);
        Fmt(line, 400, L"%ls (%ls): %ls%ls\n", k[i].name, k[i].what,
            tot ? L"installed" : L"NOT installed", (tot && hw) ? L", the graphics card helps to play it smoothly" : L"");
        wcscat(msg, line);
    }
    MessageBoxW(hMain, msg, L"Video codecs", MB_OK | MB_ICONINFORMATION);
}

static void RegStr(HKEY k, const wchar_t *name, const wchar_t *v);   /* defined later, with the Explorer-menu registry code */
static BOOL CALLBACK SetFontCb(HWND h, LPARAM f);                    /* defined later, with the tutorial window code */

/* ---- tutorial: a big, page by page guide. It opens full size when the program starts, until the user ticks
 * "Don't show this tutorial at startup", and any time from Help > Show tutorial or the Tutorial button.
 * To change the guide, edit kTut: one { title, text } entry for every page. Keep the text plain ASCII with \r\n
 * line ends. Each page is read in a read-only text box, so a screen reader can read it line by line. */
static BOOL CALLBACK SetFontCb(HWND h, LPARAM f)
{
    SendMessageW(h, WM_SETFONT, (WPARAM)f, TRUE);
    return TRUE;
}

typedef struct { const wchar_t *title; const wchar_t *text; } TutPage;

static const TutPage kTut[] = {
    { L"Welcome",
        L"Welcome to BK Multimedia Player " APP_VERSION L"\r\n"
        L"\r\n"
        L"A fast, light music and video player for Windows, made first for blind and low-vision users. Every feature works from the keyboard, the menus open with Alt like a normal menu bar, and messages are spoken through NVDA or Narrator.\r\n"
        L"\r\n"
        L"This guide has one topic on each page. It opens by itself, full size, when the program starts, until you tick \"Don't show this tutorial at startup\".\r\n"
        L"\r\n"
        L"QUICK START\r\n"
        L"  1. Press Ctrl+O and choose your songs or videos (or File > Add folder).\r\n"
        L"  2. Press Enter on an item in the list to play it. Space pauses.\r\n"
        L"  3. Left and Right arrows move in time. Up and Down change the volume (Tab out of the list first).\r\n"
        L"  4. Press Alt to open the menus. Press E for the equaliser, T for subtitles, Y for YouTube.\r\n"
        L"\r\n"
        L"MOVING THROUGH THIS GUIDE\r\n"
        L"  - Next page: Alt+N or Ctrl+Page Down.\r\n"
        L"  - Previous page: Alt+P or Ctrl+Page Up.\r\n"
        L"  - Jump to any page: Alt+G, then Up and Down arrows to pick the page.\r\n"
        L"  - Read the text with the arrow keys, Page Up and Page Down.\r\n"
        L"  - Tab and Shift+Tab move between the text, Previous page, Next page, Skip tutorial, the check box and the page list.\r\n"
        L"  - Skip the tutorial, or close it at any time: Skip tutorial (Alt+S) or Esc.\r\n"
        L"  - The last page has a Finish button in place of Next page.\r\n"
        L"  - Do not want it at every start? Tick \"Don't show this tutorial at startup\" (Alt+D). It is remembered.\r\n"
        L"  - Open it again at any time: Help > Show tutorial.\r\n"
        L"\r\n"
        L"WHAT IS IN THIS GUIDE\r\n"
        L"  Pages 2 to 6: the main screen, adding files, playing, moving in time and volume, the menus.\r\n"
        L"  Pages 7 to 11: the Audio menu, Sound Studio and the Instruments.\r\n"
        L"  Pages 12 to 14: the Video menu and video tools.\r\n"
        L"  Pages 15 and 16: subtitles and online subtitles.\r\n"
        L"  Pages 17 and 18: YouTube.\r\n"
        L"  Page 19: settings, backup and updates.\r\n"
        L"  Pages 20 and 21: every shortcut key in one list.\r\n"
        L"  Page 22: tips if something does not work.\r\n"
        L"\r\n"
        L"Tip: the shortcut key of every menu item is written at its right in the menu." },
    { L"The main screen",
        L"THE MAIN SCREEN\r\n"
        L"When music plays, or nothing plays, you see the full screen. Press Tab to move through it from top to bottom:\r\n"
        L"  - Open files, Add folder, Remove, Clear: manage the song list.\r\n"
        L"  - Shuffle and Repeat all: two check boxes. Space ticks or unticks them.\r\n"
        L"  - Tutorial and Check updates: two buttons. The first opens this guide, the second looks for a newer version.\r\n"
        L"  - The song list. It holds songs and videos. Up and Down move in it, Enter plays the item.\r\n"
        L"  - Previous, Play (it says Pause while playing), Stop, Next.\r\n"
        L"  - Sound Studio: opens the sound effects.\r\n"
        L"  - Subtitles: opens the subtitle and reading settings.\r\n"
        L"  - Position slider, with the time shown as played / total.\r\n"
        L"  - Volume slider, with the percent beside it.\r\n"
        L"  - A status line that tells you what is happening.\r\n"
        L"\r\n"
        L"WHEN A VIDEO PLAYS\r\n"
        L"The screen shows only the picture. The buttons and the menu bar are hidden so nothing covers the video.\r\n"
        L"  - F2 brings the controls back, and hides them again.\r\n"
        L"  - The Applications key, Shift+F10 or a right-click opens the menus.\r\n"
        L"  - Double-click the picture, or press F, for full screen.\r\n"
        L"\r\n"
        L"WHEN MUSIC PLAYS\r\n"
        L"F2 hides or shows the song list and buttons. The choice is remembered for next time.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Tab / Shift+Tab: next / previous control\r\n"
        L"  F2: show or hide the controls" },
    { L"Adding music and video",
        L"FILE MENU: ADDING FILES\r\n"
        L"  - Open files (Ctrl+O): choose one or more files.\r\n"
        L"  - Add folder: adds every song and video in a folder and all of its subfolders.\r\n"
        L"  - Drag files or folders onto the song list, or onto the program icon.\r\n"
        L"  - Play network stream from the clipboard: copy a stream address first, then choose this item.\r\n"
        L"  - If nothing is playing, the first new file starts by itself.\r\n"
        L"\r\n"
        L"FROM EXPLORER\r\n"
        L"  Select songs, videos or a folder, press the Applications key and choose \"Play with BK Multimedia Player\". The files are sent to the player that is already running, and start playing. Turn this on or off with File > Play with BK Multimedia Player in the Explorer menu.\r\n"
        L"\r\n"
        L"TAKING FILES OUT\r\n"
        L"  Select an item and press Remove, or press Clear to empty the whole list.\r\n"
        L"\r\n"
        L"WHAT IT PLAYS\r\n"
        L"  Music: MP3, WAV, WMA, M4A, AAC, FLAC, OGG, OPUS, MID, MIDI. The VLC engine adds MKA, APE, WV, AC3, DTS, TTA, AMR, MPC and DSF.\r\n"
        L"  Video: MP4, M4V, AVI, WMV, MKV, MOV, MPG, MPEG, 3GP, WEBM, FLV, TS, M2TS, MTS, VOB, OGV, DIVX, ASF, RM, RMVB, F4V, WTV, MXF.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Ctrl+O: open files" },
    { L"Playing music and video",
        L"PLAYING\r\n"
        L"  - Enter, or a double-click, on an item in the list plays it.\r\n"
        L"  - Space pauses and resumes. On a button, Space presses that button instead.\r\n"
        L"  - S stops.\r\n"
        L"  - N plays the next item.\r\n"
        L"  - P plays the previous item. If the current one has played for more than 3 seconds, P first restarts it.\r\n"
        L"  - Shuffle plays in random order.\r\n"
        L"  - Repeat all goes back to the first item after the last. Without it, playing stops at the end of the list.\r\n"
        L"  - A long item remembers where you stopped and carries on from there next time. Switch this off in Video menu > Continue where I stopped.\r\n"
        L"\r\n"
        L"IMPORTANT: THE LETTER KEYS AND THE SONG LIST\r\n"
        L"When the focus is in the song list, a letter key jumps to the next song that starts with that letter. So the one-letter shortcuts (N, P, S, E, R, T, Y and the others in this guide) work when the focus is NOT in the list. Press Tab to leave the list. While a video shows only the picture they always work, and the menus always work.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Enter: play the selected item\r\n"
        L"  Space: pause or resume\r\n"
        L"  S: stop      N: next      P: previous" },
    { L"Moving in time, and volume",
        L"MOVING IN THE CURRENT SONG OR VIDEO\r\n"
        L"  Left / Right arrow: back / forward 5 seconds\r\n"
        L"  Shift+Left / Shift+Right: 10 seconds\r\n"
        L"  Alt+Left / Alt+Right: 1 minute\r\n"
        L"  Ctrl+Left / Ctrl+Right: 5 minutes\r\n"
        L"\r\n"
        L"VOLUME\r\n"
        L"  Up / Down arrow: louder / quieter by 5\r\n"
        L"  In the song list, Up and Down move the selection instead. Press Tab to leave the list, or use the Volume slider.\r\n"
        L"\r\n"
        L"THE SLIDERS\r\n"
        L"  Position slider: Left / Right 5 seconds, Page Up / Page Down 30 seconds.\r\n"
        L"  Volume slider: Left / Right 5, Page Up / Page Down 10.\r\n"
        L"  When a slider has the focus, its own arrows move it.\r\n"
        L"\r\n"
        L"SOUND AND PICTURE NOT TOGETHER?\r\n"
        L"  J: sound earlier (audio delay minus 50 ms)\r\n"
        L"  K: sound later (audio delay plus 50 ms)\r\n"
        L"  Each press changes it by 50 ms and the player tells you the new value. More about delays on the video pages.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Left, Right, Shift, Alt and Ctrl with Left / Right: move in time\r\n"
        L"  Up, Down: volume\r\n"
        L"  J, K: audio delay" },
    { L"The menus",
        L"THE MENU BAR: FILE, AUDIO, VIDEO, SUBTITLE, HELP\r\n"
        L"  - Press Alt, then the underlined letter (F, A, V, S or H). Or press Alt and use the arrow keys.\r\n"
        L"  - The Applications key, Shift+F10 or a right-click opens one pop-up with all five menus. This is the way in when a video shows only the picture, or in full screen. F10 works there too.\r\n"
        L"  - Every menu item shows its shortcut key at the right.\r\n"
        L"\r\n"
        L"THE MENUS AT A GLANCE\r\n"
        L"  File: open files, add folder, network stream, Explorer menu, backup, restore, exit.\r\n"
        L"  Audio: play and stop, volume, moving in time, delays, Sound Studio effects, shuffle, repeat.\r\n"
        L"  Video: full screen, audio tracks, speed, aspect ratio, crop, zoom, rotate, adjustments, snapshot, loop, chapters, options, YouTube, codecs.\r\n"
        L"  Subtitle: subtitle window, online subtitles, show, read aloud, delay.\r\n"
        L"  Help: show this tutorial, check for updates.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Alt: menu bar\r\n"
        L"  Applications key, Shift+F10: pop-up menu with all menus\r\n"
        L"  F10: pop-up menu on a video-only screen or in full screen\r\n"
        L"  Alt+F4: close the program" },
    { L"Audio menu",
        L"AUDIO MENU, ITEM BY ITEM\r\n"
        L"  Show player controls and song list (F2)\r\n"
        L"  Play or Pause (Space), Stop (S), Next (N), Previous (P)\r\n"
        L"  Volume up (Up arrow), Volume down (Down arrow)\r\n"
        L"  Back 10 seconds (Shift+Left), Forward 10 seconds (Shift+Right)\r\n"
        L"  Sound earlier, audio delay minus 50 ms (J)\r\n"
        L"  Sound later, audio delay plus 50 ms (K)\r\n"
        L"\r\n"
        L"SOUND STUDIO ITEMS\r\n"
        L"  Instruments: piano, tabla, violin, flute, drum set, mridangam (Ctrl+I)\r\n"
        L"  Equaliser (E), Reverb (R), Echo and surround echo (C), Subwoofer (W), Special effects (X), Stereo options (B)\r\n"
        L"  More sound effects submenu: Virtualizer 3D (V), Bass boost (L), Amplifier (A), Speaker delay (D), Surround 5.1, 7.1, 9.1 (Z), Sound mastering (M)\r\n"
        L"\r\n"
        L"PLAY ORDER\r\n"
        L"  Shuffle and Repeat all. These are the same two check boxes as on the main screen, and are ticked when on.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  F2, Space, S, N, P, J, K, E, R, C, W, X, B, V, L, A, D, Z, M, Ctrl+I\r\n"
        L"  The next three pages explain each Sound Studio page." },
    { L"Sound Studio: how it works",
        L"SOUND STUDIO\r\n"
        L"Open it from the Sound Studio button, from the Audio menu, or with a key from the main screen. It is one window with twelve pages. Pick a page in the Effect list (Alt+E), or open a page straight away with its key:\r\n"
        L"  E Equaliser        R Reverb          C Echo\r\n"
        L"  W Subwoofer        X Special effects B Stereo options\r\n"
        L"  V Virtualizer 3D   L Bass boost      A Amplifier\r\n"
        L"  D Speaker delay    Z Surround        M Sound mastering\r\n"
        L"\r\n"
        L"EVERY PAGE WORKS THE SAME WAY\r\n"
        L"  - An \"on\" check box at the top. Space turns the effect on or off.\r\n"
        L"  - Sliders. Left and Right make small steps, Page Up and Page Down make big steps. The label before each slider says its name and value.\r\n"
        L"  - A Reset button that puts that page back to its normal values.\r\n"
        L"\r\n"
        L"THE WINDOW\r\n"
        L"  - The sound keeps playing while the window is open, so you hear each change at once.\r\n"
        L"  - Close it with Close (Alt+L) or Esc.\r\n"
        L"  - Your settings are remembered.\r\n"
        L"  - The effects work on music and on video sound. They also work on the sound of the YouTube window: equaliser, bass boost, subwoofer, echo, reverb, amplifier and stereo balance.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Alt+E: choose the page    Space: on or off\r\n"
        L"  Left, Right, Page Up, Page Down: sliders    Esc: close" },
    { L"Sound Studio: equaliser, reverb, echo, subwoofer",
        L"EQUALISER (E)\r\n"
        L"  - Equaliser on, and a Preset list with 36 presets, or Custom.\r\n"
        L"  - A Preamp slider, then ten bands: 60 Hz, 170 Hz, 310 Hz, 600 Hz, 1 kHz, 3 kHz, 6 kHz, 12 kHz, 14 kHz and 16 kHz. Each goes from minus 20 to plus 20.\r\n"
        L"  - Reset to flat.\r\n"
        L"\r\n"
        L"REVERB (R)\r\n"
        L"  - Reverb on. Sliders: Room size, Room width, Wet (the reverb you hear), Dry (the original sound), Damp.\r\n"
        L"  - Reset to VLC default.\r\n"
        L"\r\n"
        L"ECHO AND SURROUND ECHO (C)\r\n"
        L"  - Echo on, and an Echo preset list: Custom, Slapback, Small room, Large hall, Canyon, Surround ping-pong, Wide surround echo.\r\n"
        L"  - Sliders: Delay in ms, Feedback, Echo level, Original level, Surround spread (how far the echo bounces left and right).\r\n"
        L"  - Reset echo.\r\n"
        L"\r\n"
        L"SUBWOOFER (W)\r\n"
        L"  - Subwoofer on. Sliders: Crossover in Hz (the highest bass frequency added), Level, Punch.\r\n"
        L"  - Punch adds harmonics, so the bass is also heard on small speakers and headphones.\r\n"
        L"  - Reset subwoofer.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  E, R, C, W: open these pages" },
    { L"Sound Studio: more sound pages",
        L"SPECIAL EFFECTS (X)\r\n"
        L"One effect at a time: Chorus, Flanger, Vibrato, Tremolo, 8D rotating sound, Telephone, Old radio, Underwater, Robot voice, Forest ambience. Sliders: Amount and Speed. 8D walks the sound around your head, so use headphones. Telephone and Old radio have no Speed.\r\n"
        L"Forest ambience makes the song sound as if it plays among the trees: soft echoes from the trunks, softer high sounds from the leaves, and a slow breeze that moves the sound. Amount is how deep in the forest you are, Speed is how fast the breeze moves. Nothing is added to the song, it just sounds like it is playing in a forest.\r\n"
        L"\r\n"
        L"STEREO OPTIONS (B)\r\n"
        L"  Channels: Normal stereo, Mono, Swap left and right, Left channel in both ears, Right channel in both ears, Karaoke (reduces the voice in the centre). Sliders: Stereo width (100 normal, 0 mono, 200 extra wide), Balance (100 is the centre), Headphone crossfeed.\r\n"
        L"\r\n"
        L"VIRTUALIZER 3D (V)   Strength. Makes the sound wider and more around you. Best on headphones.\r\n"
        L"BASS BOOST (L)       Level (up to 15 dB) and Frequency in Hz.\r\n"
        L"AMPLIFIER (A)        Gain in dB (6 dB is about twice as loud). Tick \"Protect from crackling\" for a safe limiter.\r\n"
        L"SPEAKER DELAY (D)    Delay in ms: the right side plays after the left. \"Swap sides automatically\" changes the delayed side every \"Swap every\" ms. Best on headphones.\r\n"
        L"SURROUND (Z)         Layout 5.1, 7.1 or 9.1. Sliders: Surround amount, Atmosphere, Centre level, Bass (LFE). Mixed down for two ears, so it works on headphones and speakers.\r\n"
        L"SOUND MASTERING (M)  Style: Custom, Balanced, Warm, Bright and clear, Loud. Sliders: Compression, Warmth (bass), Clarity (treble), Loudness.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  X, B, V, L, A, D, Z, M: open these pages" },
    { L"Instruments: piano, tabla, violin, flute, drum set, mridangam",
        L"INSTRUMENTS (Audio menu > Instruments, or Ctrl+I)\r\n"
        L"Play a piano, tabla, violin, flute, drum set or mridangam with the computer keyboard. The sound is made by the program itself. It is a window of its own, so you can play along with the music that is playing.\r\n"
        L"\r\n"
        L"IN THE WINDOW\r\n"
        L"  - Instrument list: Piano, Tabla, Violin, Flute, Drum set, Mridangam. Use the Up and Down arrows, or press 1 to 6 at any time.\r\n"
        L"  - Volume slider (Alt+V).\r\n"
        L"  - A text box that lists the keys of the chosen instrument.\r\n"
        L"  - Record (Alt+R or F9), Play back (Alt+B or F8) and Save recording (Alt+S or F7).\r\n"
        L"  - Close (Alt+C) or Esc.\r\n"
        L"\r\n"
        L"PIANO, VIOLIN AND FLUTE USE THE SAME KEYS\r\n"
        L"  - White keys: A S D F G H J K L ; are C D E F G A B C D E.\r\n"
        L"  - Black keys: W E T Y U O P are C# D# F# G# A# C# D#.\r\n"
        L"  - Z goes down one octave and X goes up one. The player says the octave number.\r\n"
        L"  - Piano: the note rings on while you hold the key. When you let go, the damper stops it.\r\n"
        L"  - Violin and flute: the note keeps sounding while you hold the key and fades out when you let go. The flute starts one octave higher.\r\n"
        L"\r\n"
        L"TABLA\r\n"
        L"  - A Dha, S Dhin, D Na, F Tin, G Tun, H Te, J Ge, K Ke.\r\n"
        L"  - The right-hand drum is in the right speaker and the bass drum in the left one.\r\n"
        L"  - Dha is Na and Ge together. Dhin is Tin and Ge together. The black keys play nothing.\r\n"
        L"  - Na, Tin and Tun ring with a bell-like tone. Te and Ke are short and dry. Ge, and the Ge in Dha and Dhin, bends up in pitch and comes back down, like the heel of the palm on the bass drum.\r\n"
        L"\r\n"
        L"DRUM SET\r\n"
        L"  - A Kick, S Snare, D Closed hi-hat, F Open hi-hat.\r\n"
        L"  - G High tom, H Mid tom, J Floor tom.\r\n"
        L"  - K Crash cymbal, L Ride cymbal, ; Side stick.\r\n"
        L"  - W Hand clap, E Cowbell, T Splash cymbal. Y, U, O and P play nothing.\r\n"
        L"  - The drums and cymbals are spread from left to right like a real kit.\r\n"
        L"\r\n"
        L"MRIDANGAM\r\n"
        L"  - The South Indian double-headed drum. The right head is tuned to D, the left head gives the bass.\r\n"
        L"  - A Tha, S Thi, D Nam, F Din, G Ta, H Thom, J Dheem, K Chapu.\r\n"
        L"  - Thom is the bass head, and its pitch rises. Dheem is the bass head and Din together. Chapu is a dead slap on the bass head.\r\n"
        L"  - The right head is in the right speaker and the bass head in the left one. The black keys play nothing.\r\n"
        L"\r\n"
        L"RECORDING YOUR PLAYING\r\n"
        L"  - F9 starts recording what you play. Press F9 again to stop. The player says how many seconds were recorded.\r\n"
        L"  - F8 plays the recording back. Press F8 again to stop it. F7 saves it as a WAV file; a Save window asks where.\r\n"
        L"  - If you close the window with an unsaved recording, the player asks if you want to save it. A recording can be 10 minutes long.\r\n"
        L"\r\n"
        L"STUDIO RECORDING WHILE YOU HEAR A SONG (Audio menu > Studio recording, or Ctrl+Shift+R)\r\n"
        L"  - Put on headphones first, so the microphone does not pick up the song.\r\n"
        L"  - Choose the microphone, then press F9. The song chosen in the main window plays from the beginning while your microphone is recorded. Open the Instruments window first and tick the box to record the instruments too.\r\n"
        L"  - F9 again stops. Alt+L listens to the mix of the song and your recording. Alt+W saves the whole mix as a WAV file. Alt+O saves only your recording.\r\n"
        L"  - Song volume, My recording volume and Timing set the mix. If your voice sounds early or late, type a timing such as -100 (earlier) or 100 (later) and listen again.\r\n"
        L"  - With no songs in the list, only your microphone is recorded.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Ctrl+I: open the window    1 to 6: choose the instrument\r\n"
        L"  F9 / F8 / F7: record, play back, save    Ctrl+Shift+R: Studio recording\r\n"
        L"  Z / X: octave down / up (piano, violin, flute)    Esc: close" },
    { L"Video menu: screen, speed and picture",
        L"SCREEN\r\n"
        L"  Full screen (F). Esc leaves full screen. Double-click the picture does the same as F.\r\n"
        L"  Show controls on screen (F2).\r\n"
        L"  Audio track of the video: a submenu to choose the sound track. F3 is the next audio track, Shift+F3 the previous one.\r\n"
        L"\r\n"
        L"PLAYBACK SPEED\r\n"
        L"  [ slower, ] faster, = back to normal. Steps: 0.25x, 0.5x, 0.75x, normal, 1.25x, 1.5x, 2x, 3x, 4x. Also in the menu as Playback speed.\r\n"
        L"\r\n"
        L"PICTURE (menu submenus, VLC engine)\r\n"
        L"  Aspect ratio (Q): Q goes to the next ratio: Default, 16:9, 4:3, 1:1, 16:10, 2.21:1, 2.35:1, 2.39:1, 5:4.\r\n"
        L"  Crop: None or one of the same ratios.\r\n"
        L"  Zoom: Fit to window, 25%, 50%, 100%, 200%.\r\n"
        L"  Deinterlace: Off, Yadif, Yadif double rate, Blend, Bob, Linear, Mean, Discard, X, Phosphor.\r\n"
        L"  Rotate and flip: rotate 90, 180 or 270 degrees, flip horizontally, flip vertically, transpose, anti-transpose.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  F: full screen    Esc: leave full screen    F2: controls\r\n"
        L"  F3 / Shift+F3: next / previous audio track\r\n"
        L"  [  ]  =: speed    Q: aspect ratio" },
    { L"Video menu: tools and options",
        L"TOOLS\r\n"
        L"  Video adjustments and delays (I): opens the adjustments window, see the next page.\r\n"
        L"  Take snapshot (Shift+S): saves the picture in Pictures\\BK Multimedia Player\\Snapshots.\r\n"
        L"  Frame by frame (. period): moves the video one frame forward.\r\n"
        L"  A-B loop (U): press once to mark the start (A), again to mark the end (B) and loop between them, a third time to switch the loop off.\r\n"
        L"  Next chapter (Page Down), Previous chapter (Page Up): for videos with chapters, on the video-only screen.\r\n"
        L"\r\n"
        L"OPTIONS (check marks)\r\n"
        L"  Hardware decoding: the graphics card helps to play smoothly.\r\n"
        L"  Continue where I stopped: long items carry on from where you left them.\r\n"
        L"  Always on top: keeps the player above other windows.\r\n"
        L"\r\n"
        L"MORE\r\n"
        L"  YouTube (Y): opens the YouTube window, see the YouTube pages.\r\n"
        L"  Video codecs: tells you which video types this Windows can decode (H.264, H.265 HEVC, VP9, AV1).\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  I: adjustments    Shift+S: snapshot    . : frame by frame    U: A-B loop\r\n"
        L"  Page Down / Page Up: chapters    Y: YouTube" },
    { L"Video adjustments and delays (I)",
        L"VIDEO ADJUSTMENTS AND DELAYS WINDOW\r\n"
        L"Press I, or use Video > Video adjustments and delays. The window works while a video plays with the VLC engine. Close it with Close (Alt+C) or Esc.\r\n"
        L"\r\n"
        L"  - \"Enable the picture adjustments\" check box: turns brightness to gamma on or off.\r\n"
        L"  - Eight sliders, each named by the label before it:\r\n"
        L"      Brightness, Contrast, Saturation, Hue, Gamma\r\n"
        L"      Playback speed\r\n"
        L"      Audio delay\r\n"
        L"      Subtitle delay\r\n"
        L"  - Reset all puts everything back to normal.\r\n"
        L"  - Use Left and Right for small steps, Page Up and Page Down for big steps.\r\n"
        L"\r\n"
        L"The same delays can be changed without opening the window:\r\n"
        L"  J / K: audio delay earlier / later (50 ms)\r\n"
        L"  G / H: subtitle delay earlier / later (50 ms)\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  I: open this window    Esc: close it" },
    { L"Subtitles",
        L"SUBTITLE MENU\r\n"
        L"  Subtitles (T): opens the \"Subtitles and voice\" window.\r\n"
        L"  Online subtitles (O): searches and downloads subtitles, see the next page.\r\n"
        L"  Show subtitles on screen: on or off.\r\n"
        L"  Read subtitles aloud: on or off.\r\n"
        L"  Subtitles earlier, minus 50 ms (G). Subtitles later, plus 50 ms (H).\r\n"
        L"\r\n"
        L"SUBTITLES LOAD BY THEMSELVES\r\n"
        L"  - A subtitle file with the same name as the video (SRT, VTT, ASS, SSA, SUB or SMI), beside the video or in a Subs folder.\r\n"
        L"  - Text subtitles built into MKV, WebM, MP4, M4V, MOV, 3GP and AVI videos.\r\n"
        L"\r\n"
        L"THE SUBTITLES AND VOICE WINDOW\r\n"
        L"  - Show subtitles on the video screen.\r\n"
        L"  - Read subtitles aloud, with NVDA or with Narrator: choose one.\r\n"
        L"  - Backup voice: its rate, pitch and volume, and \"Choose the backup voice\". It speaks when NVDA or Narrator, whichever you chose, is not running.\r\n"
        L"  - Test the reading: reads a sample so you can check it.\r\n"
        L"  - Load subtitle file, Remove subtitles, and Online search.\r\n"
        L"  - Close with Esc.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  T: subtitle window    O: online subtitles    G / H: subtitle delay" },
    { L"Online subtitles",
        L"ONLINE SUBTITLES (O)\r\n"
        L"Finds and downloads subtitles for the video that is playing, from OpenSubtitles.com. It needs the internet and a free API key.\r\n"
        L"\r\n"
        L"FIRST TIME\r\n"
        L"  1. Press \"Get a free API key\" and sign up on the page that opens.\r\n"
        L"  2. Paste the key into API key.\r\n"
        L"  3. A username and password are optional. They raise the daily download limit.\r\n"
        L"  4. Press Save account.\r\n"
        L"\r\n"
        L"EVERY TIME\r\n"
        L"  1. Play the video first. Search words are filled in from its name. Edit them if needed.\r\n"
        L"  2. Choose the Subtitle language from the list (35 languages).\r\n"
        L"  3. Press Search. The Results list shows the matches.\r\n"
        L"  4. Move in the list with Up and Down, then press Enter or \"Download selected subtitle\". It is loaded for the video at once.\r\n"
        L"  5. \"Delete the downloaded subtitle for this video\" removes it. \"Clear all\" empties the saved key, username and password.\r\n"
        L"  6. Close with Esc.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  O: open    Enter in Search words: search    Enter in Results: download    Esc: close" },
    { L"YouTube: opening and finding videos",
        L"YOUTUBE (Y, or Video > YouTube)\r\n"
        L"Shows the real YouTube website inside the player. It needs the internet and the Microsoft Edge WebView2 Runtime, which the installer adds if it is missing. Sign in with your Google account once; it is remembered.\r\n"
        L"\r\n"
        L"FINDING A VIDEO\r\n"
        L"  - Search YouTube, or paste a link: the box at the top. F6 or Ctrl+L goes there from anywhere in the window. Press Enter to search or open the link.\r\n"
        L"  - Go to page moves the keyboard into the YouTube page itself.\r\n"
        L"  - The list \"Suggested videos and results\" (Alt+U) holds suggestions, search results and the home page videos. Up and Down move, Enter or a double-click plays. It fills again with the suggestions of every new video, and the screen reader says when it is ready.\r\n"
        L"\r\n"
        L"NAVIGATION BUTTONS\r\n"
        L"  Back, Forward, Home, Reload.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Y: open or bring back YouTube\r\n"
        L"  F6 / Ctrl+L: search box    Alt+U: suggested videos list\r\n"
        L"  Enter: search, or play the selected video" },
    { L"YouTube: controls",
        L"YOUR OWN CONTROLS\r\n"
        L"  - Rewind 10s, Play or pause, Fast forward 10s.\r\n"
        L"  - Speed list: 0.25x to 3x. It is remembered for every video.\r\n"
        L"  - Quality list: Auto, 144p, 240p, 360p, 480p, 720p, 1080p, 1440p, 2160p (4K). YouTube uses the nearest one it has.\r\n"
        L"  - Autoplay On or Off (Alt+A): On goes to the next video by itself. The choice is remembered.\r\n"
        L"  - Hide player controls / Show player controls: hides the YouTube website and leaves only the video. Your own buttons, Speed and Quality stay.\r\n"
        L"\r\n"
        L"MP3 STREAM LINK\r\n"
        L"  \"Get MP3 stream link\" looks up a direct audio address for the video you are watching and puts it in the Link text box. \"Copy link\" copies it. Play the video for a few seconds first if no link is found.\r\n"
        L"\r\n"
        L"CLOSING\r\n"
        L"  - Close (keeps playing) or Esc hides the window. The sound keeps playing. Press Y to bring it back.\r\n"
        L"  - Stop YouTube really stops it and closes it.\r\n"
        L"  - When one of the player's own songs starts, YouTube in the background pauses.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Esc: hide the window (still playing)    Y: bring it back    Alt+A: autoplay" },
    { L"Settings, backup and updates",
        L"FILE MENU\r\n"
        L"  Backup all settings: saves all your settings in one backup file (.bkbackup) in a place you choose.\r\n"
        L"  Restore settings from a backup: loads such a file. The player asks first, keeps your current settings as settings.before-restore.ini, and restarts itself.\r\n"
        L"  Play with BK Multimedia Player in the Explorer menu: ticked when on.\r\n"
        L"  Exit: closes the program.\r\n"
        L"\r\n"
        L"HELP MENU\r\n"
        L"  Show tutorial: opens this guide, even if you ticked \"Don't show this tutorial at startup\". The Tutorial button on the main screen does the same.\r\n"
        L"  Check for updates: looks for a newer version. The player also checks quietly when it starts, and always asks before it installs anything.\r\n"
        L"\r\n"
        L"REMEMBERED FOR YOU\r\n"
        L"  Volume and sound effects, subtitle and voice choices, video options, the YouTube speed, quality and autoplay, and whether the song list and buttons are shown.\r\n"
        L"\r\n"
        L"ONE WINDOW ONLY\r\n"
        L"  If the player is already open, starting it again (for example from Explorer) sends the files to the open window.\r\n"
        L"\r\n"
        L"Keys on this page:\r\n"
        L"  Ctrl+O: open files    Alt+F4: exit" },
    { L"All shortcut keys (1): playing and moving",
        L"PLAYING\r\n"
        L"  Space ........ pause or resume\r\n"
        L"  S ............ stop\r\n"
        L"  N / P ........ next / previous item\r\n"
        L"  Enter ........ play the selected item in the list\r\n"
        L"  Ctrl+O ....... open files\r\n"
        L"\r\n"
        L"MOVING AND VOLUME\r\n"
        L"  Left / Right ........... 5 seconds back / forward\r\n"
        L"  Shift+Left / Right ..... 10 seconds\r\n"
        L"  Alt+Left / Right ....... 1 minute\r\n"
        L"  Ctrl+Left / Right ...... 5 minutes\r\n"
        L"  Up / Down .............. volume up / down by 5\r\n"
        L"  J / K .................. sound earlier / later (50 ms)\r\n"
        L"\r\n"
        L"SCREEN AND MENUS\r\n"
        L"  F2 ................... show or hide the controls\r\n"
        L"  F .................... full screen, Esc leaves it\r\n"
        L"  Alt .................. the menu bar\r\n"
        L"  Applications key, Shift+F10 ... all menus in one pop-up\r\n"
        L"  F10 .................. the same pop-up on a video-only screen or in full screen\r\n"
        L"\r\n"
        L"REMEMBER\r\n"
        L"  Letter keys do not work while the focus is in the song list. Press Tab first." },
    { L"All shortcut keys (2): sound, video, subtitles",
        L"INSTRUMENTS\r\n"
        L"  Ctrl+I opens the Instruments window. In it: 1 to 6 choose piano, tabla, violin, flute, drum set or mridangam.\r\n"
        L"  A S D F G H J K L ; white keys, W E T Y U O P black keys, Z / X octave down / up.\r\n"
        L"  On the tabla: A Dha, S Dhin, D Na, F Tin, G Tun, H Te, J Ge, K Ke.\r\n"
        L"  On the mridangam: A Tha, S Thi, D Nam, F Din, G Ta, H Thom, J Dheem, K Chapu.\r\n"
        L"  On the drum set: A kick, S snare, D closed hat, F open hat, G H J toms, K crash, L ride.\r\n"
        L"\r\n"
        L"SOUND STUDIO\r\n"
        L"  E equaliser, R reverb, C echo, W subwoofer, X special effects, B stereo options\r\n"
        L"  V virtualizer 3D, L bass boost, A amplifier, D speaker delay, Z surround, M sound mastering\r\n"
        L"\r\n"
        L"VIDEO\r\n"
        L"  [ slower, ] faster, = normal speed\r\n"
        L"  Q next aspect ratio\r\n"
        L"  I video adjustments and delays\r\n"
        L"  U A-B loop (start, end, off)\r\n"
        L"  . (period) frame by frame\r\n"
        L"  Shift+S snapshot\r\n"
        L"  Page Down / Page Up next / previous chapter (video-only screen)\r\n"
        L"  F3 / Shift+F3 next / previous audio track\r\n"
        L"  Y YouTube\r\n"
        L"\r\n"
        L"SUBTITLES\r\n"
        L"  T subtitles and voice window\r\n"
        L"  O online subtitles\r\n"
        L"  G / H subtitles earlier / later (50 ms)\r\n"
        L"\r\n"
        L"IN THIS GUIDE\r\n"
        L"  Alt+N or Ctrl+Page Down: next page    Alt+P or Ctrl+Page Up: previous page\r\n"
        L"  Alt+G: go to a page    Alt+S or Esc: skip the tutorial    Alt+D: don't show at startup\r\n"
        L"\r\n"
        L"IN YOUTUBE\r\n"
        L"  F6 or Ctrl+L: search box    Alt+U: suggested videos    Alt+A: autoplay    Esc: hide" },
    { L"Tips, and if something does not work",
        L"LETTER KEYS DO NOTHING\r\n"
        L"  The focus is probably in the song list, where a letter jumps to a song. Press Tab to leave the list. The menus always work.\r\n"
        L"\r\n"
        L"A VIDEO HAS SOUND BUT NO PICTURE, OR WILL NOT PLAY\r\n"
        L"  Check Video menu > Video codecs. The VLC engine plays most formats, including MKV, FLV, TS and VOB. Hardware decoding can be switched off in the Video menu.\r\n"
        L"\r\n"
        L"SPEED, ASPECT RATIO, CROP AND OTHER PICTURE TOOLS DO NOTHING\r\n"
        L"  They work with the VLC engine.\r\n"
        L"\r\n"
        L"SUBTITLES ARE NOT READ ALOUD\r\n"
        L"  Check that Read subtitles aloud is ticked in the Subtitle menu, and that NVDA or Narrator is running. Use Test the reading in the Subtitles window.\r\n"
        L"\r\n"
        L"YOUTUBE WILL NOT OPEN\r\n"
        L"  It needs the internet and the Microsoft Edge WebView2 Runtime. If you use the program without the installer, install the runtime from Microsoft.\r\n"
        L"\r\n"
        L"WINDOWS 11 BLOCKS THE PROGRAM\r\n"
        L"  Smart App Control may block an unsigned program. Allow it, or install with the installer.\r\n"
        L"\r\n"
        L"THE INSTRUMENTS WINDOW MAKES NO SOUND\r\n"
        L"  Check that the Windows sound output works. The window plays through the same speakers as the music. Letter keys play notes there, so click or Tab into the window first if nothing happens.\r\n"
        L"\r\n"
        L"THAT IS EVERYTHING\r\n"
        L"  Open this guide again with Help > Show tutorial. Enjoy your music and videos." },
};
#define TUT_N ((int)(sizeof(kTut) / sizeof(kTut[0])))

/* Tab order: the text, Previous page, Next page, Skip tutorial, the check box, then the page list.
 * Next page is IDOK (the default button) and Skip tutorial is IDCANCEL (so Esc skips too). */
enum { IDTU_PREV = 9301, IDTU_GO, IDTU_EDIT, IDTU_HIDE };
#define WM_TUT_DESELECT (WM_APP + 40)

static HWND hTut, hTutLbl, hTutEdit, hTutGoLbl, hTutGo, hTutPrev, hTutNext, hTutSkip, hTutHide;
static HFONT hTutFont;
static int gTutPage;

/* "Don't show this tutorial at startup": remembered for this user in the registry */
static int TutHideGet(void)
{
    HKEY k;
    DWORD type = 0, val = 0, n = sizeof(val);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\BKMultimediaPlayer", 0, KEY_READ, &k) != ERROR_SUCCESS) return 0;
    if (RegQueryValueExW(k, L"TutorialHide", NULL, &type, (BYTE *)&val, &n) != ERROR_SUCCESS || type != REG_DWORD) val = 0;
    RegCloseKey(k);
    return val ? 1 : 0;
}

static void TutHideSet(int on)
{
    HKEY k;
    DWORD val = on ? 1 : 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\BKMultimediaPlayer", 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    RegSetValueExW(k, L"TutorialHide", 0, REG_DWORD, (const BYTE *)&val, sizeof(val));
    RegCloseKey(k);
}

/* show page p (0-based); toText = 1 moves the keyboard into the text so the screen reader reads the new page.
 * The page buttons are never disabled, so they can always be reached with Tab. */
static void TutGoto(int p, int toText)
{
    wchar_t t[200];
    if (!hTutEdit) return;
    if (p < 0) p = 0;
    if (p >= TUT_N) p = TUT_N - 1;
    gTutPage = p;
    Fmt(t, 200, L"Page %d of %d: %ls", p + 1, TUT_N, kTut[p].title);
    SetWindowTextW(hTutLbl, t);
    SetWindowTextW(hTutEdit, kTut[p].text);
    SendMessageW(hTutEdit, EM_SETSEL, 0, 0);
    SendMessageW(hTutEdit, EM_SCROLLCARET, 0, 0);
    SendMessageW(hTutGo, CB_SETCURSEL, (WPARAM)p, 0);
    SetWindowTextW(hTutNext, p == TUT_N - 1 ? L"&Finish" : L"&Next page");   /* on the last page Next closes the guide */
    if (toText) SetFocus(hTutEdit);
}

static void TutLayout(HWND h)
{
    RECT c;
    TEXTMETRICW tm;
    HDC dc;
    HFONT old;
    int m = 12, u, rowH, w, y1, y2, x, eh, lblW, comboW, hx;
    GetClientRect(h, &c);
    dc = GetDC(h);
    old = (HFONT)SelectObject(dc, hTutFont);
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(h, dc);
    u = tm.tmAveCharWidth;
    rowH = tm.tmHeight + 14;
    w = c.right - 2 * m;
    if (w < 100) w = 100;
    y2 = c.bottom - m - rowH;                                     /* bottom row: Previous, Next, Skip */
    y1 = y2 - 8 - rowH;                                           /* row above: page list and check box */
    eh = y1 - (m + rowH + 6) - 8;
    if (eh < 60) eh = 60;
    MoveWindow(hTutLbl, m, m, w, rowH, TRUE);
    MoveWindow(hTutEdit, m, m + rowH + 6, w, eh, TRUE);
    x = m;
    MoveWindow(hTutPrev, x, y2, u * 19, rowH, TRUE);  x += u * 19 + 8;
    MoveWindow(hTutNext, x, y2, u * 15, rowH, TRUE);  x += u * 15 + 8;
    MoveWindow(hTutSkip, x, y2, u * 18, rowH, TRUE);
    lblW = u * 14;
    comboW = w / 3;
    if (comboW > u * 46) comboW = u * 46;
    if (comboW < u * 14) comboW = u * 14;
    MoveWindow(hTutGoLbl, m, y1 + (rowH - tm.tmHeight) / 2, lblW, tm.tmHeight + 2, TRUE);
    MoveWindow(hTutGo, m + lblW + 4, y1, comboW, rowH * 12, TRUE);
    hx = m + lblW + 4 + comboW + 20;
    MoveWindow(hTutHide, hx, y1, (c.right - m - hx) > u * 30 ? (c.right - m - hx) : u * 30, rowH, TRUE);
}

static LRESULT CALLBACK TutWndProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SIZE:
        if (hTutGo) TutLayout(h);
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 760;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 460;
        return 0;
    case WM_TUT_DESELECT:                                          /* tabbing into the text selects all of it: undo that */
        if (hTutEdit) SendMessageW(hTutEdit, EM_SETSEL, 0, 0);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDTU_PREV: TutGoto(gTutPage - 1, 1); break;
        case IDOK:                                                 /* Next page; on the last page it is Finish */
            if (gTutPage >= TUT_N - 1) DestroyWindow(h);
            else TutGoto(gTutPage + 1, 1);
            break;
        case IDTU_GO:
            if (HIWORD(wp) == CBN_SELCHANGE) TutGoto((int)SendMessageW(hTutGo, CB_GETCURSEL, 0, 0), 0);
            break;
        case IDTU_HIDE:
            if (HIWORD(wp) == BN_CLICKED)
                TutHideSet(SendMessageW(hTutHide, BM_GETCHECK, 0, 0) == BST_CHECKED);   /* saved at once, even if Esc follows */
            break;
        case IDTU_EDIT:
            if (HIWORD(wp) == EN_SETFOCUS) PostMessageW(h, WM_TUT_DESELECT, 0, 0);
            break;
        case IDCANCEL: DestroyWindow(h); break;                    /* Skip tutorial, and Esc */
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        hTut = hTutLbl = hTutEdit = hTutGoLbl = hTutGo = hTutPrev = hTutNext = hTutSkip = hTutHide = NULL;
        if (hTutFont && hTutFont != gFont) DeleteObject(hTutFont);
        hTutFont = NULL;
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

/* keys for the tutorial window, called from the message loop before the normal dialog handling:
 * Tab and Shift+Tab move between the text, Previous, Next, Skip, the check box and the page list;
 * Ctrl+Page Down / Ctrl+Page Up turn the page from anywhere in the window */
static int TutKey(const MSG *m)
{
    int ctrl, alt, shift;
    if (!hTut || m->message != WM_KEYDOWN) return 0;
    if (GetAncestor(m->hwnd, GA_ROOT) != hTut) return 0;
    ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
    shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    if (m->wParam == VK_TAB && !ctrl && !alt) {
        HWND n = GetNextDlgTabItem(hTut, GetFocus(), shift ? TRUE : FALSE);
        if (n) SetFocus(n);
        return 1;
    }
    if (ctrl && !alt && !shift) {
        if (m->wParam == VK_NEXT)  { TutGoto(gTutPage + 1, 1); return 1; }
        if (m->wParam == VK_PRIOR) { TutGoto(gTutPage - 1, 1); return 1; }
    }
    return 0;
}

/* big = 1: open maximised (start of the program). big = 0: open large, about 85% of the screen (Help > Show tutorial). */
static void TutShow(int big)
{
    WNDCLASSEXW wc;
    RECT wa;
    HDC sdc;
    int ww, wh, i, dpi;
    wchar_t t[160];
    if (hTut) {                                         /* already open: bring it forward */
        if (IsIconic(hTut)) ShowWindow(hTut, SW_RESTORE);
        SetForegroundWindow(hTut);
        return;
    }
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = TutWndProc;
    wc.hInstance = gInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = LoadIconW(gInst, MAKEINTRESOURCEW(1));
    wc.lpszClassName = L"BKPlayerTutorial";
    RegisterClassExW(&wc);                              /* harmless if already registered from an earlier call */

    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    ww = (wa.right - wa.left) * 85 / 100;
    wh = (wa.bottom - wa.top) * 85 / 100;
    hTut = CreateWindowExW(0, wc.lpszClassName, L"BK Multimedia Player - Tutorial",
                            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                            wa.left + ((wa.right - wa.left) - ww) / 2, wa.top + ((wa.bottom - wa.top) - wh) / 2,
                            ww, wh, hMain, NULL, gInst, NULL);
    if (!hTut) return;

    sdc = GetDC(NULL);
    dpi = sdc ? GetDeviceCaps(sdc, LOGPIXELSY) : 96;
    if (sdc) ReleaseDC(NULL, sdc);
    if (dpi < 96) dpi = 96;
    hTutFont = CreateFontW(-MulDiv(15, dpi, 72), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    if (!hTutFont) hTutFont = gFont;

    /* creation order is the Tab order; the label right before the text box names it for a screen reader */
    hTutLbl = CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_LEFT | SS_NOPREFIX,
                               0, 0, 100, 24, hTut, NULL, gInst, NULL);
    hTutEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                0, 0, 100, 100, hTut, (HMENU)(INT_PTR)IDTU_EDIT, gInst, NULL);
    hTutPrev = CreateWindowExW(0, L"BUTTON", L"&Previous page", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                0, 0, 100, 30, hTut, (HMENU)(INT_PTR)IDTU_PREV, gInst, NULL);
    hTutNext = CreateWindowExW(0, L"BUTTON", L"&Next page", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                0, 0, 100, 30, hTut, (HMENU)(INT_PTR)IDOK, gInst, NULL);
    hTutSkip = CreateWindowExW(0, L"BUTTON", L"&Skip tutorial", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                0, 0, 100, 30, hTut, (HMENU)(INT_PTR)IDCANCEL, gInst, NULL);
    hTutHide = CreateWindowExW(0, L"BUTTON", L"&Don't show this tutorial at startup",
                                WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                0, 0, 100, 30, hTut, (HMENU)(INT_PTR)IDTU_HIDE, gInst, NULL);
    hTutGoLbl = CreateWindowExW(0, L"STATIC", L"&Go to page:", WS_CHILD | WS_VISIBLE | SS_LEFT,
                                 0, 0, 100, 24, hTut, NULL, gInst, NULL);
    hTutGo = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                              0, 0, 100, 200, hTut, (HMENU)(INT_PTR)IDTU_GO, gInst, NULL);
    for (i = 0; i < TUT_N; i++) {
        Fmt(t, 160, L"%d. %ls", i + 1, kTut[i].title);
        SendMessageW(hTutGo, CB_ADDSTRING, 0, (LPARAM)t);
    }
    SendMessageW(hTutHide, BM_SETCHECK, TutHideGet() ? BST_CHECKED : BST_UNCHECKED, 0);
    EnumChildWindows(hTut, SetFontCb, (LPARAM)hTutFont);
    TutLayout(hTut);
    TutGoto(0, 0);
    ShowWindow(hTut, big ? SW_SHOWMAXIMIZED : SW_SHOW);
    UpdateWindow(hTut);
    SetForegroundWindow(hTut);
    SetFocus(hTutEdit);
}

static int TutIsFirstRun(void)                     /* true when the big tutorial should open at start: until "Don't show" is ticked */
{
    return !TutHideGet();
}

/* ---- "Play with BK Multimedia Player" in the Explorer menu (Applications key / right click) for songs,
 * videos and folders. Written for the current user (no administrator needed); several selected files
 * (up to 15) are sent to one player window. */
static void ShellKey(const wchar_t *what, wchar_t *out, size_t n)
{
    Fmt(out, n, L"Software\\Classes\\%ls\\shell\\BKPlayer", what);
}

static void RegStr(HKEY k, const wchar_t *name, const wchar_t *v)
{
    RegSetValueExW(k, name, 0, REG_SZ, (const BYTE *)v, (DWORD)((wcslen(v) + 1) * sizeof(wchar_t)));
}

static void ShellPut(const wchar_t *what, const wchar_t *exe)
{
    wchar_t path[300], cmdKey[320], val[1200];
    HKEY k;
    ShellKey(what, path, 300);
    if (RegCreateKeyExW(HKEY_CURRENT_USER, path, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    RegStr(k, NULL, L"Play with BK Multimedia Player");
    Fmt(val, 1200, L"\"%ls\",0", exe);
    RegStr(k, L"Icon", val);
    RegStr(k, L"MultiSelectModel", L"Player");
    RegCloseKey(k);
    Fmt(cmdKey, 320, L"%ls\\command", path);
    if (RegCreateKeyExW(HKEY_CURRENT_USER, cmdKey, 0, NULL, 0, KEY_SET_VALUE, NULL, &k, NULL) != ERROR_SUCCESS) return;
    Fmt(val, 1200, L"\"%ls\" \"%%1\"", exe);
    RegStr(k, NULL, val);
    RegCloseKey(k);
}

static int ShellIsOn(void)
{
    wchar_t path[320];
    HKEY k;
    ShellKey(L"Directory", path, 300);
    wcscat(path, L"\\command");
    if (RegOpenKeyExW(HKEY_CURRENT_USER, path, 0, KEY_READ, &k) != ERROR_SUCCESS) return 0;
    RegCloseKey(k);
    return 1;
}

static void ShellRegister(int on)
{
    wchar_t exe[MAX_PATH], what[100], path[300];
    int i;
    if (!GetModuleFileNameW(NULL, exe, MAX_PATH)) return;
    for (i = 0; i <= N_MEDIA_EXT; i++) {
        if (i == N_MEDIA_EXT) wcscpy(what, L"Directory");
        else Fmt(what, 100, L"SystemFileAssociations\\%ls", kMediaExt[i]);
        if (on) ShellPut(what, exe);
        else { ShellKey(what, path, 300); RegDeleteTreeW(HKEY_CURRENT_USER, path); }
    }
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
}

/* video only / full screen: the menu bar is hidden, so a tap on Alt (Alt pressed and let go on its own) shows the menus */
static int gAltClean;
static int AltMenuKey(const MSG *m)
{
    int vk = (int)m->wParam;
    if (m->message == WM_KEYDOWN || m->message == WM_SYSKEYDOWN) {
        if (vk == VK_MENU) { if (!(m->lParam & 0x40000000)) gAltClean = 1; }
        else gAltClean = 0;                        /* Alt was used with another key */
        return 0;
    }
    if ((m->message == WM_KEYUP || m->message == WM_SYSKEYUP) && vk == VK_MENU) {
        int hit = gAltClean;
        gAltClean = 0;
        if (hit && (gVideoUi || gFull)) { ShowMenu(); return 1; }
    }
    return 0;
}

/* ====================================================================== AUTO UPDATE (GitHub releases)
 * At start (and from Help > Check for updates) the player asks GitHub for the latest release of this project.
 * When its tag (for example v1.0.2) is newer than APP_VERSION the user is asked; on Yes the setup file of that release
 * is downloaded, the player closes, the setup updates it quietly (same folder, settings kept) and the player opens again.
 * To publish an update: raise APP_VERSION and AppVersion in BKPlayer_setup.iss, build, then make a GitHub release whose tag
 * is the new version (v1.0.2) and attach BKPlayer_Setup.exe to it. */
#define UPD_OWNER     L"ksbalakrishnan1997-gif"        /* your GitHub user or organisation name */
#define UPD_REPO      L"bk"    /* the repository that holds the releases */
#define WM_UPD_FOUND  (WM_APP + 30)
#define WM_UPD_NONE   (WM_APP + 31)
#define WM_UPD_FAIL   (WM_APP + 32)
#define WM_UPD_PROG   (WM_APP + 33)
#define WM_UPD_READY  (WM_APP + 34)

typedef struct { wchar_t tag[64]; wchar_t url[1100]; int manual; } UpdInfo;
static volatile LONG gUpdBusy = 0;
static wchar_t gUpdFile[MAX_PATH];

static int UpdParseVer(const wchar_t *s, int v[4])
{
    int i = 0;
    v[0] = v[1] = v[2] = v[3] = 0;
    while (*s && (*s < L'0' || *s > L'9')) s++;
    while (*s && i < 4) {
        int n = 0;
        while (*s >= L'0' && *s <= L'9') { n = n * 10 + (*s - L'0'); s++; }
        v[i++] = n;
        if (*s == L'.') s++; else break;
    }
    return i;
}

static int UpdIsNewer(const wchar_t *a, const wchar_t *b)      /* 1 when version a is newer than version b */
{
    int x[4], y[4], i;
    UpdParseVer(a, x);
    UpdParseVer(b, y);
    for (i = 0; i < 4; i++) { if (x[i] > y[i]) return 1; if (x[i] < y[i]) return 0; }
    return 0;
}

/* finds "key": "value" at or after from; copies the value to out; returns the place after it, or NULL */
static const char *UpdJsonStr(const char *from, const char *key, char *out, size_t n)
{
    char pat[80];
    const char *p;
    size_t o = 0;
    _snprintf(pat, sizeof(pat), "\"%s\"", key);
    pat[sizeof(pat) - 1] = 0;
    p = strstr(from, pat);
    if (!p) return NULL;
    p += strlen(pat);
    while (*p && *p != ':') p++;
    while (*p && *p != '"') p++;
    if (!*p) return NULL;
    p++;
    while (*p && *p != '"' && o + 1 < n) {
        if (*p == '\\' && p[1]) p++;
        out[o++] = *p++;
    }
    out[o] = 0;
    while (*p && *p != '"') p++;
    return *p ? p + 1 : p;
}

static void UpdPostFail(const wchar_t *text)
{
    wchar_t *m = (wchar_t *)malloc(300 * sizeof(wchar_t));
    if (!m) return;
    Fmt(m, 300, L"%ls", text);
    if (!PostMessageW(hMain, WM_UPD_FAIL, 0, (LPARAM)m)) free(m);
}

static DWORD WINAPI UpdCheckThread(LPVOID param)
{
    int manual = (int)(INT_PTR)param;
    HttpOut o;
    wchar_t url[300];
    char tag[80], asset[1100], best[1100];
    const char *p;
    UpdInfo *u;

    if (!manual) Sleep(4000);                       /* let the player finish starting first */
    Fmt(url, 300, L"https://api.github.com/repos/%ls/%ls/releases/latest", UPD_OWNER, UPD_REPO);
    if (!HttpCall(L"GET", url, NULL, NULL, NULL, &o) || o.status != 200 || !o.data) {
        if (manual) UpdPostFail(o.status == 404 ? L"No release was found on GitHub yet." :
                                o.err[0] ? o.err : L"The update information could not be read. Try again later.");
        free(o.data);
        InterlockedExchange(&gUpdBusy, 0);
        return 0;
    }
    tag[0] = 0; best[0] = 0;
    UpdJsonStr(o.data, "tag_name", tag, sizeof(tag));
    p = o.data;
    while ((p = UpdJsonStr(p, "browser_download_url", asset, sizeof(asset))) != NULL) {
        size_t l = strlen(asset);
        if (l > 4 && _stricmp(asset + l - 4, ".exe") == 0) {
            int isSetup = (strstr(asset, "etup") != NULL) || (strstr(asset, "ETUP") != NULL);
            if (!best[0] || isSetup) strcpy(best, asset);
            if (isSetup) break;
        }
    }
    free(o.data);
    if (tag[0] && best[0] && strncmp(best, "https://github.com/", 19) == 0) {
        u = (UpdInfo *)calloc(1, sizeof(UpdInfo));
        if (u) {
            MultiByteToWideChar(CP_UTF8, 0, tag, -1, u->tag, 64);
            MultiByteToWideChar(CP_UTF8, 0, best, -1, u->url, 1100);
            u->manual = manual;
            if (UpdIsNewer(u->tag, APP_VERSION)) {
                if (PostMessageW(hMain, WM_UPD_FOUND, 0, (LPARAM)u)) return 0;
                free(u);
            } else {
                free(u);
                if (manual) PostMessageW(hMain, WM_UPD_NONE, 0, 0);
            }
        }
    } else if (manual) {
        UpdPostFail(L"The latest release has no setup file attached.");
    }
    InterlockedExchange(&gUpdBusy, 0);
    return 0;
}

static void StartUpdateCheck(int manual)
{
    HANDLE h;
    if (InterlockedCompareExchange(&gUpdBusy, 1, 0) != 0) {
        if (manual) MessageBoxW(hMain, L"An update check or download is already running.", APP_NAME, MB_OK | MB_ICONINFORMATION);
        return;
    }
    h = CreateThread(NULL, 0, UpdCheckThread, (LPVOID)(INT_PTR)manual, 0, NULL);
    if (h) CloseHandle(h); else InterlockedExchange(&gUpdBusy, 0);
}

static DWORD WINAPI UpdDownloadThread(LPVOID param)
{
    UpdInfo *u = (UpdInfo *)param;
    URL_COMPONENTS uc;
    wchar_t host[256], path[2048], extra[2048], obj[4200], tmp[MAX_PATH];
    HINTERNET ses = NULL, con = NULL, req = NULL;
    HANDLE f = INVALID_HANDLE_VALUE;
    DWORD code = 0, sz = sizeof(code), total = 0, got, avail, written;
    unsigned __int64 got64 = 0;
    int ok = 0, lastPct = -1;
    unsigned char *buf = (unsigned char *)malloc(65536);
    wchar_t why[300];

    wcscpy(why, L"The update could not be downloaded. Check your internet connection and try again later.");
    GetTempPathW(MAX_PATH, tmp);
    Fmt(gUpdFile, MAX_PATH, L"%lsBKPlayer_Setup_update.exe", tmp);
    memset(&uc, 0, sizeof(uc));
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host;   uc.dwHostNameLength = 256;
    uc.lpszUrlPath = path;    uc.dwUrlPathLength = 2048;
    uc.lpszExtraInfo = extra; uc.dwExtraInfoLength = 2048;
    if (!buf || !WinHttpCrackUrl(u->url, 0, 0, &uc)) goto done;
    Fmt(obj, 4200, L"%ls%ls", path, extra);
    ses = WinHttpOpen(OS_AGENT, WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!ses) goto done;
    WinHttpSetTimeouts(ses, 15000, 15000, 30000, 60000);
    con = WinHttpConnect(ses, host, uc.nPort, 0);
    if (!con) goto done;
    req = WinHttpOpenRequest(con, L"GET", obj, NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!req) goto done;
    if (!WinHttpSendRequest(req, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0) || !WinHttpReceiveResponse(req, NULL)) goto done;
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &code, &sz, WINHTTP_NO_HEADER_INDEX) || code != 200) goto done;
    sz = sizeof(total);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_CONTENT_LENGTH | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                             &total, &sz, WINHTTP_NO_HEADER_INDEX)) total = 0;
    f = CreateFileW(gUpdFile, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) { wcscpy(why, L"The update file could not be saved in the temporary folder."); goto done; }
    for (;;) {
        avail = 0;
        if (!WinHttpQueryDataAvailable(req, &avail)) goto done;
        if (avail == 0) break;
        if (avail > 65536) avail = 65536;
        got = 0;
        if (!WinHttpReadData(req, buf, avail, &got)) goto done;
        if (!WriteFile(f, buf, got, &written, NULL) || written != got) { wcscpy(why, L"The update file could not be saved. The disk may be full."); goto done; }
        got64 += got;
        if (total) {
            int pct = (int)(got64 * 100 / total);
            if (pct != lastPct && pct % 5 == 0) { lastPct = pct; PostMessageW(hMain, WM_UPD_PROG, (WPARAM)pct, 0); }
        }
    }
    CloseHandle(f); f = INVALID_HANDLE_VALUE;
    if (got64 < 1024 * 1024 || (total && got64 != total)) goto done;      /* a setup file is never this small: broken download */
    ok = 1;
done:
    if (f != INVALID_HANDLE_VALUE) CloseHandle(f);
    if (req) WinHttpCloseHandle(req);
    if (con) WinHttpCloseHandle(con);
    if (ses) WinHttpCloseHandle(ses);
    free(buf);
    free(u);
    if (ok) PostMessageW(hMain, WM_UPD_READY, 0, 0);
    else { DeleteFileW(gUpdFile); UpdPostFail(why); }
    return 0;
}

/* Yes on the question: download the setup of the new version in the background */
static void UpdAskAndStart(UpdInfo *u)
{
    wchar_t q[500], ini[MAX_PATH + 40], skip[64];
    HANDLE h;
    IniPath(ini, MAX_PATH + 40);
    skip[0] = 0;
    if (ini[0]) GetPrivateProfileStringW(L"update", L"skip", L"", skip, 64, ini);
    if (!u->manual && skip[0] && wcscmp(skip, u->tag) == 0) { free(u); InterlockedExchange(&gUpdBusy, 0); return; }
    Fmt(q, 500, L"A new version of %ls is available: %ls. You have version %ls.\n\n"
                L"Download and install it now? The player will close, update itself and open again. Your settings are kept.",
        APP_NAME, u->tag, APP_VERSION);
    if (MessageBoxW(hMain, q, APP_NAME, MB_YESNO | MB_ICONQUESTION) != IDYES) {
        if (ini[0]) WritePrivateProfileStringW(L"update", L"skip", u->tag, ini);   /* not asked again for this version at start */
        free(u);
        InterlockedExchange(&gUpdBusy, 0);
        return;
    }
    VTell(L"Downloading the update. Please wait.");
    SetStatus(L"Downloading the update ...");
    h = CreateThread(NULL, 0, UpdDownloadThread, u, 0, NULL);
    if (h) CloseHandle(h);
    else { free(u); InterlockedExchange(&gUpdBusy, 0); }
}

static void UpdRunInstaller(void)
{
    InterlockedExchange(&gUpdBusy, 0);
    VTell(L"Update downloaded. The player closes now and opens again when the update is installed.");
    if ((INT_PTR)ShellExecuteW(hMain, L"open", gUpdFile, L"/SILENT /CLOSEAPPLICATIONS", NULL, SW_SHOWNORMAL) > 32)
        PostMessageW(hMain, WM_CLOSE, 0, 0);
    else
        MessageBoxW(hMain, L"The update was downloaded but could not be started. Run the file BKPlayer_Setup_update.exe in your Temp folder.", APP_NAME, MB_OK | MB_ICONWARNING);
}

/* --------------------------------------------------------- window proc */
static LRESULT CALLBACK WndProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CREATE:
        hMain = hw;
        CreateControls();
        AlertSetup();
        gMenuBar = BuildMenuBar();
        if (gMenuBar) SetMenu(hw, gMenuBar);
        SetTimer(hw, 1, 250, NULL);
        StartUpdateCheck(0);                       /* quiet check for a newer release on GitHub */
        return 0;

    case WM_SIZE:
        if (hList) Layout();
        return 0;

    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = 860;
        mm->ptMinTrackSize.y = 460;
        return 0;
    }

    case WM_SETFOCUS:
        if (!gVideoUi) SetFocus(hList);
        return 0;

    case WM_UPD_FOUND:
        UpdAskAndStart((UpdInfo *)lp);
        return 0;
    case WM_UPD_NONE:
        InterlockedExchange(&gUpdBusy, 0);
        { wchar_t t[200]; Fmt(t, 200, L"You already have the latest version (%ls).", APP_VERSION);
          MessageBoxW(hw, t, APP_NAME, MB_OK | MB_ICONINFORMATION); }
        return 0;
    case WM_UPD_FAIL:
        InterlockedExchange(&gUpdBusy, 0);
        if (lp) { MessageBoxW(hw, (const wchar_t *)lp, APP_NAME, MB_OK | MB_ICONWARNING); free((void *)lp); }
        return 0;
    case WM_UPD_PROG: {
        wchar_t t[80];
        Fmt(t, 80, L"Downloading the update: %d%%", (int)wp);
        SetStatus(t);
        return 0;
    }
    case WM_UPD_READY:
        UpdRunInstaller();
        return 0;

    case WM_INITMENUPOPUP:
        MenuRefresh((HMENU)wp);
        return 0;

    case WM_CONTEXTMENU:
        ShowMenu();
        return 0;

    case WM_CTLCOLORSTATIC:
        if ((HWND)lp == hSubText) {                      /* white subtitle text on black */
            HDC dc = (HDC)wp;
            SetTextColor(dc, RGB(255, 255, 255));
            SetBkColor(dc, RGB(0, 0, 0));
            return (LRESULT)GetStockObject(BLACK_BRUSH);
        }
        break;

    case WM_GETOBJECT:                                   /* lets screen readers receive the subtitle lines */
        if ((LONG)lp == -25 && pUiaReturn && pUiaHost) return pUiaReturn(hw, wp, lp, &gUiaProv);
        break;

    case WM_ACTIVATE:           /* the menu keys work even when VLC's picture window holds the keyboard focus */
        if (LOWORD(wp) != WA_INACTIVE) {
            RegisterHotKey(hw, 0x4B01, 0, VK_APPS);
            RegisterHotKey(hw, 0x4B02, MOD_SHIFT, VK_F10);
            RegisterHotKey(hw, 0x4B03, 0, VK_F2);
            RegisterHotKey(hw, 0x4B04, 0, VK_F3);
            RegisterHotKey(hw, 0x4B05, MOD_SHIFT, VK_F3);
        } else {
            UnregisterHotKey(hw, 0x4B01);
            UnregisterHotKey(hw, 0x4B02);
            UnregisterHotKey(hw, 0x4B03);
            UnregisterHotKey(hw, 0x4B04);
            UnregisterHotKey(hw, 0x4B05);
        }
        break;

    case WM_HOTKEY:
        if (wp == 0x4B03) {      /* F2: show / hide the player controls (video: on the picture, audio: in the window) */
            SendMessageW(hw, WM_COMMAND, (WPARAM)((gHasVideo && (gPlayer || gVlc)) ? ID_SHOWCTRL : ID_SHOWPLAY), 0);
            return 0;
        }
        if (wp == 0x4B04 || wp == 0x4B05) { VlcCommand(wp == 0x4B05 ? IDM_APREV : IDM_ANEXT); return 0; }
        ShowMenu();
        return 0;

    case WM_EMBSUB:
        EmbInstall((EmbRes *)lp);
        return 0;

    case WM_TIMER:
        if (gWaitVideo && GetTickCount() - gWaitStart > 5000) {   /* picture never came: start the sound */
            gWaitVideo = 0;
            EngineResume();
        }
        if (gVlc) VlcTick();
        if (gAbA >= 0 && gAbB > gAbA && MediaOpen() && gState == ST_PLAY && (long)PosMs() >= gAbB) SeekTo((DWORD)gAbA);
        if (MediaOpen() && gState == ST_PLAY && !gSeeking && gLen && !gWaitVideo) {
            DWORD p = PosMs();
            SendMessageW(hPos, TBM_SETPOS, TRUE, (LPARAM)(p / 1000));
            ShowTime(p);
            if (gEng && gPlayer && gHasVideo) {          /* keep the picture with the sound */
                static DWORD lastFix;
                long diff = (long)GetPosMs() - (long)p;
                if ((diff > 250 || diff < -250) && GetTickCount() - lastFix > 2000) {
                    SetPosMs(p);
                    lastFix = GetTickCount();
                }
            }
        }
        if (gCueN && MediaOpen() && !gWaitVideo) SubTick(PosMs(), gState == ST_PLAY);
        return 0;

    case WM_OS_SEARCH:
        if (lp) { OnSearchDone((OsSearchOut *)lp); free((void *)lp); }
        return 0;

    case WM_OS_DOWN:
        if (lp) { OnDownloadDone((OsDownOut *)lp); free((void *)lp); }
        return 0;

    case WM_ENGINE_END:
        if (gEng && (LONG)wp == gGen) OnTrackEnd();
        return 0;

    case WM_MF_EVENT: {
        MfMsg *m = (MfMsg *)lp;
        if (m) {
            OnMfEvent(m);
            free(m);
        }
        return 0;
    }

    case WM_HSCROLL: {
        HWND src = (HWND)lp;
        int code = LOWORD(wp);
        if (src == hPos) {
            DWORD sec = (DWORD)SendMessageW(hPos, TBM_GETPOS, 0, 0);
            if (code == TB_ENDTRACK) {
                gSeeking = 0;
                SeekTo(sec * 1000);
            } else {
                gSeeking = 1;
                gLastShown = 0xFFFFFFFF;
                ShowTime(sec * 1000);
            }
        } else if (src == hVol) {
            gVol = (int)SendMessageW(hVol, TBM_GETPOS, 0, 0);
            ApplyVolume();
        }
        return 0;
    }

    case WM_COPYDATA: {                         /* "Play with ..." from Explorer while the player is already running */
        const COPYDATASTRUCT *cd = (const COPYDATASTRUCT *)lp;
        if (cd && cd->dwData == 0x424B5031 && cd->lpData && cd->cbData >= sizeof(wchar_t)) {
            const wchar_t *q = (const wchar_t *)cd->lpData;
            const wchar_t *end = q + cd->cbData / sizeof(wchar_t);
            int before = gN;
            while (q < end && *q) {
                AddPath(q);
                q += wcslen(q) + 1;
            }
            if (gN > before) PlayIndex(before);      /* play what was chosen now, in this window */
            else UpdateUi();
        }
        if (IsIconic(hw)) ShowWindow(hw, SW_RESTORE);
        SetForegroundWindow(hw);
        return TRUE;
    }
    case WM_DROPFILES: {
        HDROP d = (HDROP)wp;
        UINT i, n = DragQueryFileW(d, 0xFFFFFFFF, NULL, 0);
        int before = gN;
        for (i = 0; i < n; i++) {
            wchar_t p[1024];
            if (DragQueryFileW(d, i, p, 1024)) AddPath(p);
        }
        DragFinish(d);
        AfterAdd(before);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_OPEN:   DoOpenFiles(); break;
        case IDC_FOLDER: DoAddFolder(); break;
        case IDC_REMOVE: RemoveSelected(); break;
        case IDC_CLEAR:  ClearAll(); break;
        case IDC_PLAY:   TogglePlay(); break;
        case IDC_STOP:   StopMedia(); break;
        case IDC_LIST:
            if (HIWORD(wp) == LBN_DBLCLK) {
                int s = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
                if (s >= 0) PlayIndex(s);
            }
            break;
        case IDOK:   /* Enter pressed in the playlist */
            if (GetFocus() == hList) {
                int s = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
                if (s >= 0) PlayIndex(s);
            }
            break;
        case IDC_NEXT: {
            int n = PickNext(1, 0);
            if (n >= 0) PlayIndex(n);
            break;
        }
        case IDC_PREV: {
            if (MediaOpen() && PosMs() > 3000) {
                SeekTo(0);                 /* restart the current track */
            } else {
                int n = PickNext(-1, 0);
                if (n >= 0) PlayIndex(n);
            }
            break;
        }
        case ID_VOLUP: ChangeVol(5); break;
        case ID_VOLDN: ChangeVol(-5); break;
        case ID_FWD:   SeekRel(10000); break;
        case ID_BACK:  SeekRel(-10000); break;
        case ID_FULL:  ToggleFull(); break;
        case ID_BACKUP: DoBackup(); break;
        case ID_UPDATE: StartUpdateCheck(1); break;
        case ID_RESTORE: DoRestore(); break;
        case ID_SHOWPLAY: {
            wchar_t ini[MAX_PATH + 40];
            gAudioCtl = !gAudioCtl;
            IniPath(ini, MAX_PATH + 40);
            if (ini[0]) IniInt(L"ui", L"playerctl", gAudioCtl, ini);     /* remembered next time */
            Layout();
            RedrawWindow(hMain, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW);
            if (gAudioCtl) { if (hList) SetFocus(hList); VTell(L"Player controls and song list shown"); }
            else { SetFocus(hMain); VTell(L"Player controls and song list hidden. Press F2 to show them again."); }
            break;
        }
        case ID_SHOWCTRL:
            gShowControls = !gShowControls;
            UpdateMode();
            VTell(gShowControls ? L"Player controls shown" : L"Player controls hidden");
            break;
        case ID_SHUF:
            SendMessageW(hShuffle, BM_SETCHECK,
                SendMessageW(hShuffle, BM_GETCHECK, 0, 0) == BST_CHECKED ? BST_UNCHECKED : BST_CHECKED, 0);
            break;
        case ID_REP:
            SendMessageW(hRepeat, BM_SETCHECK,
                SendMessageW(hRepeat, BM_GETCHECK, 0, 0) == BST_CHECKED ? BST_UNCHECKED : BST_CHECKED, 0);
            break;
        case ID_MENU: ShowMenu(); break;
        case IDC_EQ:
        case ID_EQ:   ShowStudio(0); break;
        case ID_RV:   ShowStudio(1); break;
        case ID_ECHO: ShowStudio(2); break;
        case ID_SUBW: ShowStudio(3); break;
        case ID_FX: ShowStudio(4); break;
        case ID_INSTR: ShowInstruments(); break;
        case ID_RECSTUDIO: ShowRecStudio(); break;
        case ID_STEREO: ShowStudio(5); break;
        case ID_GP0: ShowStudio(6); break;
        case ID_GP1: ShowStudio(7); break;
        case ID_GP2: ShowStudio(8); break;
        case ID_GP3: ShowStudio(9); break;
        case ID_GP4: ShowStudio(10); break;
        case ID_GP5: ShowStudio(11); break;
        case ID_CODECS: ShowCodecs(); break;
        case ID_SHELL: {
            int on = !ShellIsOn();
            const wchar_t *t;
            ShellRegister(on);
            t = on ? L"Play with BK Multimedia Player is now in the Explorer menu for songs, videos and folders."
                   : L"Play with BK Multimedia Player was removed from the Explorer menu.";
            SetStatus(t);
            SpeakViaReader(t);
            break;
        }
        case IDC_SUB:
        case ID_SUB:  ShowSubtitles(); break;
        case ID_ONLINE: ShowOnline(); break;
        case ID_YT: ShowYoutube(); break;
        case ID_SUBSHOW:
            gSubShow = !gSubShow; gCueShown = -1; Layout(); SubSave();
            if (hSub) SubSyncUi();
            break;
        case ID_SUBREAD:
            gSubRead = !gSubRead;
            if (!gSubRead) { VoiceStop(); ReaderStop(); }
            SubSave();
            if (hSub) SubSyncUi();
            break;
        case ID_TUTORIAL: TutShow(0); break;
        case ID_EXIT: DestroyWindow(hw); break;
        default:
            if (LOWORD(wp) >= IDM_SPEED && LOWORD(wp) < IDM_LAST) VlcCommand(LOWORD(wp));
            break;
        }
        return 0;

    case WM_CLOSE:
        DestroyWindow(hw);
        return 0;

    case WM_DESTROY: {
        int i;
        KillTimer(hw, 1);
        CloseMedia(0);
        for (i = 0; i < gN; i++) free(gPl[i]);
        free(gPl);
        if (gFont) DeleteObject(gFont);
        if (gSubFont) DeleteObject(gSubFont);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hw, msg, wp, lp);
}

/* ---------------------------------------------------------------- main */
/* ====================================================================== YOUTUBE (web)
 * The real YouTube website inside the player, like the YouTube tab of BK Multimedia Player for Android.
 * It uses the Microsoft Edge WebView2 runtime (already part of Windows 11 and most Windows 10 PCs).
 * WebView2Loader.dll (beside BKPlayer.exe, downloaded by the build) is loaded at run time; the few WebView2
 * calls needed are declared here, so no extra header or library is needed to compile.
 * Sign in once with your Google account in the page: the sign-in is kept in %LOCALAPPDATA%\BKPlayer\WebView2. */
typedef struct { void **lpVtbl; } BkCom;
#define BKC(obj, idx, T) ((T)((BkCom *)(obj))->lpVtbl[idx])
typedef ULONG   (STDMETHODCALLTYPE *BkFnRel)(void *);
typedef HRESULT (STDMETHODCALLTYPE *BkFnNav)(void *, LPCWSTR);                 /* ICoreWebView2::Navigate           slot 5  */
typedef HRESULT (STDMETHODCALLTYPE *BkFnExec)(void *, LPCWSTR, void *);        /* ICoreWebView2::ExecuteScript      slot 29 */
typedef HRESULT (STDMETHODCALLTYPE *BkFnVoid)(void *);                         /* Reload 31, GoBack 40, GoForward 41, Controller::Close 24 */
typedef HRESULT (STDMETHODCALLTYPE *BkFnBounds)(void *, RECT);                 /* Controller::put_Bounds            slot 6  */
typedef HRESULT (STDMETHODCALLTYPE *BkFnVis)(void *, BOOL);                    /* Controller::put_IsVisible         slot 4  */
typedef HRESULT (STDMETHODCALLTYPE *BkFnFocus)(void *, int);                   /* Controller::MoveFocus             slot 12 */
typedef HRESULT (STDMETHODCALLTYPE *BkFnGetWv)(void *, void **);               /* Controller::get_CoreWebView2      slot 25 */
typedef HRESULT (STDMETHODCALLTYPE *BkFnMkCtrl)(void *, HWND, void *);         /* Environment::CreateCoreWebView2Controller slot 3 */
typedef HRESULT (STDMETHODCALLTYPE *BkFnMkEnv)(PCWSTR, PCWSTR, void *, void *);

typedef struct {
    HRESULT (STDMETHODCALLTYPE *qi)(void *, REFIID, void **);
    ULONG   (STDMETHODCALLTYPE *addref)(void *);
    ULONG   (STDMETHODCALLTYPE *release)(void *);
    HRESULT (STDMETHODCALLTYPE *invoke)(void *, HRESULT, void *);
} BkHVtbl;
typedef struct { const BkHVtbl *lpVtbl; } BkHandler;

enum { IDYW_QUERY = 900, IDYW_GO, IDYW_BACK, IDYW_FWD, IDYW_HOME, IDYW_RELOAD, IDYW_REW, IDYW_FF, IDYW_PLAYPAUSE,
       IDYW_SPEED, IDYW_CLOSE, IDYW_STATUS, IDYW_PAGE, IDYW_QUAL, IDYW_CTRLS, IDYW_STOP, IDYW_LIST, IDYW_OPENSUG, IDYW_AUTO, IDYW_MP3, IDYW_COPY, IDYW_LINK };
#define YW_QUALS 9
static const wchar_t *kYwQualName[YW_QUALS] = { L"Auto", L"144p", L"240p", L"360p", L"480p", L"720p", L"1080p", L"1440p", L"2160p (4K)" };
static const char *kYwQualCode[YW_QUALS] = { "auto", "tiny", "small", "medium", "large", "hd720", "hd1080", "hd1440", "hd2160" };
#define YW_SPEEDS 9
static const double kYwSpeed[YW_SPEEDS] = { 0.25, 0.5, 0.75, 1.0, 1.25, 1.5, 1.75, 2.0, 3.0 };
static const wchar_t *kYwSpeedName[YW_SPEEDS] = { L"0.25x", L"0.5x", L"0.75x", L"Normal (1x)", L"1.25x", L"1.5x", L"1.75x", L"2x", L"3x" };

static HWND hYt, hYtQuery, hYtStatus, hYtSpeed, hYtQual, hYtCtrlBtn, hYtRow3[8];
static int gYtRow3N, gYtShowCtrls = 1, gYtQualIdx;
static HWND hYtList, hYtSugLbl, hYtLink, hYtLinkLbl;
static wchar_t gYtStream[4000];
static int gYtMp3Wait;
#define YW_SUGMAX 30
static wchar_t gYtSugUrl[YW_SUGMAX][120];
static int gYtSugN, gYtNoFocusMove, gYtPoll;
static wchar_t gYtShownBody[30000], gYtCurId[24];
static int gYtGuard, gYtFast, gYtSay, gYtAuto = 1;
static HWND hYtAutoBtn;
static void *gWvEnv, *gWvCtrl, *gWv;
static HMODULE hWvLoader;
static wchar_t gWvPending[2200];
static int gYtSpeedIdx = 3;
static int gYtSpeedNeedsApply;

static HRESULT STDMETHODCALLTYPE BkH_QI(void *self, REFIID riid, void **ppv);
static ULONG STDMETHODCALLTYPE BkH_AddRef(void *self);
static ULONG STDMETHODCALLTYPE BkH_Release(void *self);

static void YtTell(const wchar_t *msg)            /* status line + screen reader announcement */
{
    if (hYtStatus) SetWindowTextW(hYtStatus, msg);
    SpeakViaReader(msg);
}

static void YtLayout(void)
{
    RECT c;
    int w, qx = 280, gw = 70, lw = 340;
    if (!hYt) return;
    GetClientRect(hYt, &c);
    w = c.right;
    MoveWindow(hYtQuery, qx, 8, (w > qx + gw + 24) ? w - qx - gw - 24 : 100, 28, TRUE);
    MoveWindow(GetDlgItem(hYt, IDYW_GO), (w > qx + gw + 12) ? w - gw - 12 : qx + 100, 8, gw, 28, TRUE);
    MoveWindow(hYtLinkLbl, 212, 124, 84, 22, TRUE);
    MoveWindow(hYtLink, 300, 118, w > 324 ? w - 312 : 100, 28, TRUE);
    MoveWindow(hYtStatus, 12, 190, w > 24 ? w - 24 : 100, 24, TRUE);
    MoveWindow(hYtSugLbl, 12, 222, lw, 22, TRUE);
    MoveWindow(hYtList, 12, 246, lw, c.bottom > 262 ? c.bottom - 254 : 10, TRUE);
    if (gWvCtrl) {
        RECT b;
        b.left = lw + 24; b.top = 220; b.right = w > b.left ? w : b.left; b.bottom = c.bottom > 220 ? c.bottom : 220;
        BKC(gWvCtrl, 6, BkFnBounds)(gWvCtrl, b);
    }
}

static void YtIniSpeed(int save)
{
    wchar_t ini[MAX_PATH + 40], v[16];
    IniPath(ini, MAX_PATH + 40);
    if (save) {
        Fmt(v, 16, L"%d", gYtSpeedIdx);     WritePrivateProfileStringW(L"youtube", L"speed", v, ini);
        Fmt(v, 16, L"%d", gYtQualIdx);      WritePrivateProfileStringW(L"youtube", L"quality", v, ini);
        Fmt(v, 16, L"%d", gYtShowCtrls);    WritePrivateProfileStringW(L"youtube", L"controls", v, ini);
        Fmt(v, 16, L"%d", gYtAuto);         WritePrivateProfileStringW(L"youtube", L"autoplay", v, ini);
    } else {
        gYtSpeedIdx = RvClamp((int)GetPrivateProfileIntW(L"youtube", L"speed", 3, ini), 0, YW_SPEEDS - 1);
        gYtQualIdx = RvClamp((int)GetPrivateProfileIntW(L"youtube", L"quality", 0, ini), 0, YW_QUALS - 1);
        gYtShowCtrls = GetPrivateProfileIntW(L"youtube", L"controls", 1, ini) ? 1 : 0;
        gYtAuto = GetPrivateProfileIntW(L"youtube", L"autoplay", 1, ini) ? 1 : 0;
    }
}

static void YtRunH(const wchar_t *js, void *handler)
{
    if (gWv) BKC(gWv, 29, BkFnExec)(gWv, js, handler);
}
#define YtRun(js) YtRunH((js), NULL)

/* ---- suggested videos: read from the YouTube page and shown in the player's own list ---- */
static void YtJsonUnquote(const wchar_t *j, wchar_t *out, size_t n)
{
    size_t o = 0;
    if (*j == L'"') j++;
    while (*j && o + 1 < n) {
        if (*j == L'"') break;
        if (*j == L'\\' && j[1]) {
            j++;
            if (*j == L'n') out[o++] = L'\n';
            else if (*j == L't') out[o++] = L'\t';
            else if (*j == L'u' && j[1] && j[2] && j[3] && j[4]) {
                wchar_t hex[5]; hex[0] = j[1]; hex[1] = j[2]; hex[2] = j[3]; hex[3] = j[4]; hex[4] = 0;
                out[o++] = (wchar_t)wcstoul(hex, NULL, 16);
                j += 4;
            } else out[o++] = *j;
            j++;
        } else out[o++] = *j++;
    }
    out[o] = 0;
}

static HRESULT STDMETHODCALLTYPE YtSugDone(void *self, HRESULT hr, void *json)
{
    static wchar_t txt[30000];
    wchar_t id[24], *body, *line, *next, *tab;
    int n = 0, changed;
    (void)self;
    if (!hYt || !hYtList || FAILED(hr) || !json || ((const wchar_t *)json)[0] != L'"') return S_OK;
    YtJsonUnquote((const wchar_t *)json, txt, 30000);
    if (wcsncmp(txt, L"V:", 2)) return S_OK;
    body = wcschr(txt, L'\n');
    if (body) *body++ = 0; else body = txt + wcslen(txt);
    wcsncpy(id, txt + 2, 23); id[23] = 0;
    changed = wcscmp(id, gYtCurId) != 0;
    if (changed) {            /* another video (picked from the list, or YouTube went on by itself): the old suggestions are out of date */
        wcscpy(gYtCurId, id);
        gYtGuard = 1; gYtFast = 14; gYtSay = 1; gYtSugN = 0;
        gYtStream[0] = 0; gYtMp3Wait = 0;
        if (hYtLink) {
            wchar_t u[80];
            if (id[0]) Fmt(u, 80, L"https://www.youtube.com/watch?v=%ls", id); else u[0] = 0;
            SetWindowTextW(hYtLink, u);
        }
        SendMessageW(hYtList, LB_RESETCONTENT, 0, 0);
        if (hYtStatus) SetWindowTextW(hYtStatus, L"New video. The suggested videos are refreshing ...");
    }
    if (!body[0]) return S_OK;
    if (gYtGuard && gYtFast > 0 && !wcscmp(body, gYtShownBody)) return S_OK;      /* the page still shows the old list */
    if (!changed && !gYtGuard && !wcscmp(body, gYtShownBody)) return S_OK;        /* nothing new */
    wcscpy(gYtShownBody, body);
    gYtGuard = 0;
    SendMessageW(hYtList, WM_SETREDRAW, FALSE, 0);
    SendMessageW(hYtList, LB_RESETCONTENT, 0, 0);
    for (line = body; line && *line && n < YW_SUGMAX; line = next) {
        next = wcschr(line, L'\n');
        if (next) *next++ = 0;
        tab = wcschr(line, L'\t');
        if (!tab) continue;
        *tab++ = 0;
        if (wcsncmp(tab, L"https://www.youtube.com/watch?v=", 32)) continue;
        if (gYtCurId[0] && !wcscmp(tab + 32, gYtCurId)) continue;              /* not the video that is playing now */
        wcsncpy(gYtSugUrl[n], tab, 119); gYtSugUrl[n][119] = 0;
        if (wcslen(line) > 300) line[300] = 0;
        SendMessageW(hYtList, LB_ADDSTRING, 0, (LPARAM)line);
        n++;
    }
    gYtSugN = n;
    SendMessageW(hYtList, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(hYtList, NULL, TRUE);
    {
        wchar_t m[100];
        Fmt(m, 100, L"%d suggested videos. Press Alt+U to open the list.", n);
        if (hYtStatus) SetWindowTextW(hYtStatus, m);
        if (gYtSay && n) { gYtSay = 0; SpeakViaReader(m); }
    }
    return S_OK;
}

static void YtPollSuggestions(void)
{
    static const BkHVtbl vt = { BkH_QI, BkH_AddRef, BkH_Release, YtSugDone };
    static BkHandler hs = { &vt };
    if (!gWv) return;
    YtRunH(
        L"(function(){"
        L"var DUR=/^\\d{1,2}(:\\d{2}){1,2}$/;"
        L"function txt(e){return e?String(e.getAttribute('title')||e.textContent||'').replace(/\\s+/g,' ').trim():'';}"
        L"function walk(o,d,res){if(!o||typeof o!=='object'||d>40||res.length>=40)return;"
        L"var c=o.compactVideoRenderer;"
        L"if(c&&c.videoId){var t=c.title&&(c.title.simpleText||(c.title.runs&&c.title.runs[0]&&c.title.runs[0].text));"
        L"var ch=c.longBylineText&&c.longBylineText.runs&&c.longBylineText.runs[0]&&c.longBylineText.runs[0].text||c.shortBylineText&&c.shortBylineText.runs&&c.shortBylineText.runs[0]&&c.shortBylineText.runs[0].text||'';"
        L"var du=c.lengthText&&(c.lengthText.simpleText||'')||'';if(t)res.push([c.videoId,t,ch,du]);}"
        L"var l=o.lockupViewModel;"
        L"if(l&&l.contentId&&l.metadata&&l.metadata.lockupMetadataViewModel&&l.metadata.lockupMetadataViewModel.title){"
        L"var m=l.metadata.lockupMetadataViewModel,ch2='',du2='';"
        L"try{ch2=m.metadata.contentMetadataViewModel.metadataRows[0].metadataParts[0].text.content;}catch(e){}"
        L"try{var ov=l.contentImage.thumbnailViewModel.overlays;for(var z=0;z<ov.length;z++){var bb=ov[z].thumbnailBottomOverlayViewModel;if(bb&&bb.badges&&bb.badges[0]){du2=bb.badges[0].thumbnailBadgeViewModel.text||'';break;}}}catch(e){}"
        L"res.push([l.contentId,m.title.content,ch2,du2]);}"
        L"for(var k in o)walk(o[k],d+1,res);}"
        L"try{var cur=new URLSearchParams(location.search).get('v')||'',out=[],seen={};"
        L"function add(id,t,ch,du){if(!id||!t||seen[id])return;seen[id]=1;"
        L"var line=String(t).replace(/\\s+/g,' ').trim();"
        L"if(ch)line+=', by '+String(ch).replace(/\\s+/g,' ').trim();"
        L"if(du)line+=', '+String(du).replace(/\\s+/g,' ').trim();"
        L"out.push(line+'\\thttps://www.youtube.com/watch?v='+id);}"
        L"var sel='#secondary a[href*=\"/watch?v=\"],#related a[href*=\"/watch?v=\"],ytd-watch-next-secondary-results-renderer a[href*=\"/watch?v=\"],yt-lockup-view-model a[href*=\"/watch?v=\"],ytd-compact-video-renderer a[href*=\"/watch?v=\"],ytd-video-renderer a[href*=\"/watch?v=\"],ytd-rich-item-renderer a[href*=\"/watch?v=\"]';"
        L"var as=document.querySelectorAll(sel),have={};"
        L"for(var i=0;i<as.length&&out.length<40;i++){var a=as[i],m=/[?&]v=([\\w-]{6,})/.exec(a.href);if(!m||have[m[1]])continue;"
        L"var box=a.closest('yt-lockup-view-model,ytd-compact-video-renderer,ytd-video-renderer,ytd-rich-item-renderer,ytd-grid-video-renderer')||a.parentElement;"
        L"var t='',ch='',du='';"
        L"if(box){"
        L"var te=box.querySelector('h3 a[title],h3[title],a#video-title,#video-title,a.yt-lockup-metadata-view-model-wiz__title,.yt-lockup-metadata-view-model-wiz__title,h3 span,h3');"
        L"t=txt(te);"
        L"var ce=box.querySelector('ytd-channel-name #text,ytd-channel-name a,#channel-name #text,#channel-name,.yt-content-metadata-view-model-wiz__metadata-text,yt-content-metadata-view-model span.yt-core-attributed-string');"
        L"ch=txt(ce);"
        L"var de=box.querySelector('badge-shape .yt-badge-shape__text,.yt-badge-shape__text,ytd-thread-overlay-time-status-renderer #text,ytd-thread-overlay-time-status-renderer span,span.ytd-thread-overlay-time-status-renderer');"
        L"du=txt(de);}"
        L"if(!t||DUR.test(t)){var al=a.getAttribute('aria-label')||'';"
        L"if(al&&!DUR.test(al)){t=al;ch='';du='';}"
        L"else{var ls=(a.innerText||'').split('\\n');for(var q=0;q<ls.length;q++){var x=ls[q].trim();if(x&&!DUR.test(x)){t=x;break;}}"
        L"if(!t)t=a.getAttribute('title')||'';}}"
        L"if(!t||DUR.test(t))continue;"
        L"if(ch===t)ch='';"
        L"if(du&&!DUR.test(du))du='';"
        L"have[m[1]]=1;add(m[1],t,ch,du);}"
        L"if(!out.length&&cur){if(window.__bkSugFor!==cur){window.__bkSugFor=cur;window.__bkSug=null;try{"
        L"var cv=(window.ytcfg&&ytcfg.get)?ytcfg.get('INNERTUBE_CONTEXT_CLIENT_VERSION'):'2.20240101.00.00';"
        L"fetch('/youtubei/v1/next?prettyPrint=false',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({context:{client:{clientName:'WEB',clientVersion:cv,hl:'en'}},videoId:cur})}).then(function(r){return r.json();}).then(function(j){var res=[];walk(j,0,res);window.__bkSug=res;}).catch(function(){});}catch(e){}}"
        L"if(window.__bkSug)for(var w=0;w<window.__bkSug.length;w++)add(window.__bkSug[w][0],window.__bkSug[w][1],window.__bkSug[w][2],window.__bkSug[w][3]);}"
        L"return 'V:'+cur+'\\n'+out.join('\\n');}catch(e){return '';}})();", &hs);
}

static HRESULT STDMETHODCALLTYPE YtMp3Done(void *self, HRESULT hr, void *json)
{
    static wchar_t txt[6000];
    (void)self;
    if (!hYt || !gYtMp3Wait || FAILED(hr) || !json || ((const wchar_t *)json)[0] != L'"') return S_OK;
    YtJsonUnquote((const wchar_t *)json, txt, 6000);
    if (txt[0] == L'W') return S_OK;                                   /* still asking YouTube */
    gYtMp3Wait = 0;
    if (txt[0] == L'A' && txt[1] == L':' && !wcsncmp(txt + 2, L"http", 4)) {
        wcsncpy(gYtStream, txt + 2, 3999); gYtStream[3999] = 0;
        if (hYtLink) SetWindowTextW(hYtLink, gYtStream);
        YtTell(L"MP3 stream link found. It is in the link box. Use Copy link to copy it.");
    } else {
        YtTell(L"YouTube gives no direct audio link for this video. Play the video for a few seconds and try again. The video page link stays in the link box.");
    }
    return S_OK;
}

static void YtInstallSniff(void)                  /* remembers the audio address the page itself uses to play the video */
{
    if (!gWv) return;
    YtRun(
        L"(function(){if(window.__bkObs)return;window.__bkObs=1;"
        L"function chk(es){for(var i=0;i<es.length;i++){var n=es[i].name||'';if(n.indexOf('googlevideo.com/videoplayback')<0||!/[?&]mime=audio/.test(n))continue;window.__bkSn={u:n,v:new URLSearchParams(location.search).get('v')||''};}}"
        L"try{chk(performance.getEntriesByType('resource'));new PerformanceObserver(function(l){chk(l.getEntries());}).observe({type:'resource'});}catch(e){}"
        L"})();");
}

static void YtPollMp3(void)
{
    static const BkHVtbl vt = { BkH_QI, BkH_AddRef, BkH_Release, YtMp3Done };
    static BkHandler hm = { &vt };
    if (!gWv) return;
    YtRunH(
        L"(function(){try{"
        L"var cur=new URLSearchParams(location.search).get('v')||'';"
        L"function pick(f){var best=null;for(var i=0;i<f.length;i++){var x=f[i];if(!x.mimeType||x.mimeType.indexOf('audio/')!==0||!x.url)continue;var sc=(x.mimeType.indexOf('mp4')>0?1e9:0)+(x.bitrate||0);if(!best||sc>best.sc)best={sc:sc,u:x.url};}return best?best.u:'';}"
        L"var sn=window.__bkSn;"
        L"if(sn&&sn.v===cur&&sn.u){try{var uu=new URL(sn.u);['range','rn','rbuf','ump'].forEach(function(k){uu.searchParams.delete(k);});return 'A:'+uu.toString();}catch(e){}}"
        L"var p=document.getElementById('movie_player'),r=null;try{r=(p&&p.getPlayerResponse)?p.getPlayerResponse():null;}catch(e){}"
        L"var u=pick((r&&r.streamingData&&r.streamingData.adaptiveFormats)||[]);"
        L"if(u)return 'A:'+u;"
        L"if(!cur)return 'E:';"
        L"if(window.__bkAudFor!==cur){window.__bkAudFor=cur;window.__bkAud=null;"
        L"var CL=[{clientName:'ANDROID_VR',clientVersion:'1.60.19',deviceMake:'Oculus',deviceModel:'Quest 3',androidSdkVersion:32,osName:'Android',osVersion:'12L',hl:'en'},"
        L"{clientName:'IOS',clientVersion:'19.45.4',deviceMake:'Apple',deviceModel:'iPhone16,2',osName:'iPhone',osVersion:'18.1.0.22B83',hl:'en'},"
        L"{clientName:'ANDROID',clientVersion:'19.09.37',androidSdkVersion:30,hl:'en'},"
        L"{clientName:'TVHTML5_SIMPLY_EMBEDDED_PLAYER',clientVersion:'2.0',hl:'en'},"
        L"{clientName:'MWEB',clientVersion:'2.20240726.01.00',hl:'en'}];"
        L"(function next(i){if(i>=CL.length){window.__bkAud='-';return;}"
        L"var ctx={client:CL[i]};if(CL[i].clientName.indexOf('EMBEDDED')>0)ctx.thirdParty={embedUrl:'https://www.youtube.com/'};"
        L"fetch('/youtubei/v1/player?prettyPrint=false',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({context:ctx,videoId:cur,contentCheckOk:true,racyCheckOk:true,playbackContext:{contentPlaybackContext:{html5Preference:'HTML5_PREF_WANTS'}}})}).then(function(q){return q.json();}).then(function(j){var x=pick((j&&j.streamingData&&j.streamingData.adaptiveFormats)||[]);if(x)window.__bkAud=x;else next(i+1);}).catch(function(){next(i+1);});})(0);}"
        L"if(window.__bkAud===null||window.__bkAud===undefined)return 'W:';"
        L"return window.__bkAud!=='-'?('A:'+window.__bkAud):'E:';"
        L"}catch(e){return 'E:';}})();", &hm);
}

static void YtCopyText(const wchar_t *t)
{
    size_t n = wcslen(t) + 1;
    HGLOBAL g;
    wchar_t *q;
    if (!OpenClipboard(hYt)) return;
    EmptyClipboard();
    g = GlobalAlloc(GMEM_MOVEABLE, n * sizeof(wchar_t));
    if (g) {
        q = (wchar_t *)GlobalLock(g);
        if (q) { memcpy(q, t, n * sizeof(wchar_t)); GlobalUnlock(g); SetClipboardData(CF_UNICODETEXT, g); }
        else GlobalFree(g);
    }
    CloseClipboard();
}

static void YtApplySpeed(int force)               /* speed and quality are applied once for every new video; changing them by hand later is kept */
{
    wchar_t js[900], q[160];
    if (!gWv) return;
    if (gYtQualIdx == 0) wcscpy(q, L"p.setPlaybackQualityRange('tiny','highres');");
    else Fmt(q, 160, L"p.setPlaybackQualityRange('%hs','%hs');", kYwQualCode[gYtQualIdx], kYwQualCode[gYtQualIdx]);
    Fmt(js, 900, L"(function(){var v=document.querySelector('video');if(v&&(%ls||window.__bks!==v.src)){window.__bks=v.src;v.playbackRate=%.2f;"
        L"var p=document.getElementById('movie_player');if(p&&p.setPlaybackQualityRange){try{%ls}catch(e){}}}})();",
        force ? L"true" : L"false", kYwSpeed[gYtSpeedIdx], q);
    YtRun(js);
}

static void YtApplyCtrlCss(void)                  /* "hidden" = the whole YouTube website is invisible on every page; only the video itself can be seen */
{
    if (!gWv) return;
    if (gYtShowCtrls) {
        YtRun(L"(function(){var e=document.getElementById('bk-hide-ctrls');if(e)e.remove();})();");
        return;
    }
    YtRun(
        L"(function(){var e=document.getElementById('bk-hide-ctrls');if(e)return;"
        L"e=document.createElement('style');e.id='bk-hide-ctrls';"
        L"e.textContent='html,body{overflow:hidden!important;background:#000!important}"
        L"body *{visibility:hidden!important}"                       /* the whole website is invisible ... */
        L"#movie_player,#movie_player *{visibility:visible!important}"   /* ... except the video itself */
        L"ytd-masthead,#masthead-container,#secondary,#below,#comments,#related,ytd-watch-metadata,#guide,ytd-mini-guide-renderer,tp-yt-app-drawer,ytd-miniplayer,"
        L".ytp-chrome-bottom,.ytp-chrome-top,.ytp-gradient-bottom,.ytp-gradient-top,.ytp-ce-element,.ytp-endscreen-content,.ytp-pause-overlay,.ytp-paid-content-overlay{display:none!important}"
        L"ytd-watch-flexy #player-container-outer,ytd-watch-flexy #player-container-inner,ytd-watch-flexy #player,#movie_player{position:fixed!important;left:0!important;top:0!important;"
        L"width:100vw!important;height:100vh!important;max-width:none!important;max-height:none!important;z-index:2147483000!important;background:#000!important}"
        L"#movie_player video,#movie_player .html5-video-container{width:100vw!important;height:100vh!important;left:0!important;top:0!important;object-fit:contain!important}"
        L"#page-manager{margin:0!important}';document.head.appendChild(e);})();");
}

static void YtShowCtrls(int show, int say)         /* "Show / Hide player controls": hides the YouTube website around the video; the video stays displayed and keeps playing */
{
    gYtShowCtrls = show ? 1 : 0;
    SetWindowTextW(hYtCtrlBtn, gYtShowCtrls ? L"Hide player &controls" : L"Show player &controls");
    YtApplyCtrlCss();
    YtIniSpeed(1);
    if (say) YtTell(gYtShowCtrls ? L"Website shown." : L"Website hidden. Only the video is displayed. Your own buttons, speed and quality stay available.");
}

static void YtAutoText(void)
{
    if (hYtAutoBtn) SetWindowTextW(hYtAutoBtn, gYtAuto ? L"&Autoplay: On" : L"&Autoplay: Off");
}

static void YtApplyAuto(void)                     /* YouTube's own "autoplay next video" switch follows the player's Autoplay button */
{
    wchar_t js[300];
    if (!gWv) return;
    Fmt(js, 300, L"(function(){var b=document.querySelector('.ytp-autonav-toggle-button');if(b){var on=b.getAttribute('aria-checked')==='true';if(on!==%ls)b.click();}})();",
        gYtAuto ? L"true" : L"false");
    YtRun(js);
}

static void YtPauseForPlayer(void)                /* the player's own song starts: the YouTube sound in the background pauses */
{
    if (gWv) YtRun(L"(function(){var v=document.querySelector('video');if(v&&!v.paused)v.pause();})();");
}

static void YtGoTo(const wchar_t *text)
{
    wchar_t url[2200], t[1100];
    size_t i, n = 0;
    while (*text == L' ' || *text == L'\t') text++;
    wcsncpy(t, text, 1099); t[1099] = 0;
    n = wcslen(t);
    while (n && (t[n - 1] == L' ' || t[n - 1] == L'\r' || t[n - 1] == L'\n' || t[n - 1] == L'\t')) t[--n] = 0;
    if (!t[0]) { wcscpy(url, L"https://www.youtube.com/"); }
    else if (!_wcsnicmp(t, L"http://", 7) || !_wcsnicmp(t, L"https://", 8)) wcscpy(url, t);
    else if (!_wcsnicmp(t, L"www.", 4) || !_wcsnicmp(t, L"youtube.com", 11) || !_wcsnicmp(t, L"m.youtube.com", 13) ||
             !_wcsnicmp(t, L"youtu.be/", 9) || !_wcsnicmp(t, L"music.youtube.com", 17)) Fmt(url, 2200, L"https://%ls", t);
    else {                                         /* words: search YouTube (UTF-8, percent encoded) */
        char u8[3300];
        int k = WideCharToMultiByte(CP_UTF8, 0, t, -1, u8, (int)sizeof(u8) - 1, NULL, NULL);
        size_t o;
        wcscpy(url, L"https://www.youtube.com/results?search_query=");
        o = wcslen(url);
        for (i = 0; k > 0 && i + 1 < (size_t)k && o + 4 < 2190; i++) {
            unsigned char ch = (unsigned char)u8[i];
            if ((ch >= '0' && ch <= '9') || (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '-' || ch == '_' || ch == '.' || ch == '~')
                url[o++] = (wchar_t)ch;
            else if (ch == ' ') url[o++] = L'+';
            else { static const wchar_t hx[] = L"0123456789ABCDEF"; url[o++] = L'%'; url[o++] = hx[ch >> 4]; url[o++] = hx[ch & 15]; }
        }
        url[o] = 0;
    }
    if (gWv) {
        BKC(gWv, 5, BkFnNav)(gWv, url);
        gYtSpeedNeedsApply = 1;
        gYtFast = 14;
        YtTell(t[0] ? L"Opening. The page is loading." : L"Opening YouTube.");
        if (gWvCtrl && !gYtNoFocusMove) BKC(gWvCtrl, 12, BkFnFocus)(gWvCtrl, 0);
    } else {
        wcsncpy(gWvPending, url, 2199); gWvPending[2199] = 0;
        YtTell(L"YouTube is still starting. It will open in a moment.");
    }
}

static HRESULT STDMETHODCALLTYPE BkH_QI(void *self, REFIID riid, void **ppv) { (void)riid; *ppv = self; return S_OK; }
static ULONG STDMETHODCALLTYPE BkH_AddRef(void *self) { (void)self; return 1; }
static ULONG STDMETHODCALLTYPE BkH_Release(void *self) { (void)self; return 1; }

static HRESULT STDMETHODCALLTYPE BkH_CtrlDone(void *self, HRESULT hr, void *ctrl)
{
    (void)self;
    if (!hYt) return S_OK;                         /* the window was closed while it was starting */
    if (FAILED(hr) || !ctrl) {
        YtTell(L"YouTube could not start inside the player.");
        return S_OK;
    }
    gWvCtrl = ctrl;
    BKC(ctrl, 1, BkFnRel)(ctrl);                   /* AddRef */
    BKC(ctrl, 25, BkFnGetWv)(ctrl, &gWv);          /* returns the web view with its reference counted */
    BKC(ctrl, 4, BkFnVis)(ctrl, TRUE);
    YtLayout();
    YtTell(L"YouTube is ready.");
    YtGoTo(gWvPending[0] ? gWvPending : L"https://www.youtube.com/");
    gWvPending[0] = 0;
    return S_OK;
}

static int gYtQuiet, gYtRetry;
static void YtStartWeb(void);

static void YtNoRuntime(void)                      /* the Microsoft Edge WebView2 Runtime is not on this PC: offer to install it */
{
    wchar_t exe[MAX_PATH + 60], *sl;
    if (gYtQuiet || !hYt) return;                  /* quiet = it is being installed right now */
    YtTell(L"The Microsoft Edge WebView2 Runtime is missing.");
    if (MessageBoxW(hYt, L"YouTube needs the Microsoft Edge WebView2 Runtime. It is free and from Microsoft, "
                    L"and it is missing or could not be started on this PC.\n\nInstall it now?",
                    L"YouTube", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    GetModuleFileNameW(NULL, exe, MAX_PATH);
    sl = wcsrchr(exe, L'\\');
    if (sl) sl[1] = 0;
    wcscat(exe, L"MicrosoftEdgeWebview2Setup.exe");
    if (GetFileAttributesW(exe) != INVALID_FILE_ATTRIBUTES) {
        if ((INT_PTR)ShellExecuteW(hYt, L"runas", exe, L"/silent /install", NULL, SW_SHOWNORMAL) > 32) {
            gYtQuiet = 1; gYtRetry = 0;
            SetTimer(hYt, 2, 4000, NULL);          /* tries again every few seconds until the runtime works */
            YtTell(L"Installing the WebView2 Runtime. YouTube opens by itself when it is ready. Please wait.");
        } else YtTell(L"The installation was cancelled.");
    } else {                                       /* the setup file is not beside BKPlayer.exe: Microsoft's download page */
        ShellExecuteW(hYt, L"open", L"https://go.microsoft.com/fwlink/p/?LinkId=2124703", NULL, NULL, SW_SHOWNORMAL);
        YtTell(L"Run the Microsoft setup that was downloaded in your browser, then open YouTube again.");
    }
}

static HRESULT STDMETHODCALLTYPE BkH_EnvDone(void *self, HRESULT hr, void *env)
{
    static const BkHVtbl vt = { BkH_QI, BkH_AddRef, BkH_Release, BkH_CtrlDone };
    static BkHandler hc = { &vt };
    (void)self;
    if (!hYt) return S_OK;
    if (FAILED(hr) || !env) {
        YtNoRuntime();
        return S_OK;
    }
    gWvEnv = env;
    BKC(env, 1, BkFnRel)(env);
    if (FAILED(BKC(env, 3, BkFnMkCtrl)(env, hYt, &hc))) YtTell(L"YouTube could not start inside the player.");
    return S_OK;
}

static void YtStartWeb(void)
{
    static const BkHVtbl vt = { BkH_QI, BkH_AddRef, BkH_Release, BkH_EnvDone };
    static BkHandler he = { &vt };
    wchar_t dll[MAX_PATH + 40], data[MAX_PATH + 60], *s;
    BkFnMkEnv mk;
    HRESULT hr;
    if (!hWvLoader) {
        GetModuleFileNameW(NULL, dll, MAX_PATH);
        s = wcsrchr(dll, L'\\');
        if (s) s[1] = 0;
        wcscat(dll, L"WebView2Loader.dll");
        hWvLoader = LoadLibraryW(dll);
        if (!hWvLoader) hWvLoader = LoadLibraryW(L"WebView2Loader.dll");
    }
    mk = hWvLoader ? (BkFnMkEnv)(void *)GetProcAddress(hWvLoader, "CreateCoreWebView2EnvironmentWithOptions") : NULL;
    if (!mk) {
        MessageBoxW(hYt, L"WebView2Loader.dll was not found beside BKPlayer.exe.\n\nBuild the player again (MAKE_APP) so that it is downloaded, "
                    L"or install the player with the setup file.", L"YouTube", MB_OK | MB_ICONINFORMATION);
        YtTell(L"WebView2Loader.dll is missing.");
        return;
    }
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", data, MAX_PATH)) GetTempPathW(MAX_PATH, data);
    wcscat(data, L"\\BKPlayer");
    CreateDirectoryW(data, NULL);
    wcscat(data, L"\\WebView2");
    hr = mk(NULL, data, NULL, &he);
    if (FAILED(hr)) { YtNoRuntime(); return; }
    KillTimer(hYt, 2);                             /* started: no more retries */
    gYtQuiet = 0;
}

#define YT_FX_ENABLE 1

static void YtApplyEffects(int force)
{
    static wchar_t last[2400];
    static int tick, active;
    wchar_t p[2400], t[160];
    static const wchar_t body[] =
        L"var v=document.querySelector('video');if(!v)return;"
        L"var any=P.eq.on||P.rv.on||P.ec.on||P.bb.on||P.sw.on||P.am.on||P.sx.on;var F=window.__bkfx;"
        L"if(!F){if(!any)return;try{var AC=window.AudioContext||window.webkitAudioContext;F={ctx:new AC(),el:null};window.__bkfx=F;}catch(e){return;}}"
        L"var c=F.ctx;"
        L"if(F.el!==v){"
        L"if(!v.__bkSrc){try{v.__bkSrc=c.createMediaElementSource(v);}catch(e){return;}}"
        L"var m={};m.pre=c.createGain();"
        L"m.eq=P.f.map(function(h){var b=c.createBiquadFilter();b.type='peaking';b.frequency.value=h;b.Q.value=1.41;return b;});"
        L"m.bb=c.createBiquadFilter();m.bb.type='lowshelf';m.sw=c.createBiquadFilter();m.sw.type='lowshelf';"
        L"m.dl=c.createDelay(1.0);m.fb=c.createGain();m.ew=c.createGain();m.ed=c.createGain();m.em=c.createGain();"
        L"m.cv=c.createConvolver();m.rw=c.createGain();m.rd=c.createGain();m.rm=c.createGain();"
        L"m.am=c.createGain();m.lm=c.createDynamicsCompressor();m.pn=c.createStereoPanner?c.createStereoPanner():null;"
        L"var x=m.pre;m.eq.forEach(function(b){x.connect(b);x=b;});x.connect(m.bb);m.bb.connect(m.sw);"
        L"m.sw.connect(m.ed);m.ed.connect(m.em);m.sw.connect(m.dl);m.dl.connect(m.fb);m.fb.connect(m.dl);m.dl.connect(m.ew);m.ew.connect(m.em);"
        L"m.em.connect(m.rd);m.rd.connect(m.rm);m.em.connect(m.cv);m.cv.connect(m.rw);m.rw.connect(m.rm);m.rm.connect(m.am);m.am.connect(m.lm);"
        L"var e=m.lm;if(m.pn){m.lm.connect(m.pn);e=m.pn;}e.connect(c.destination);"
        L"try{v.__bkSrc.disconnect();}catch(e2){}v.__bkSrc.connect(m.pre);F.n=m;F.el=v;F.ir='';}"
        L"var n=F.n;"
        L"n.pre.gain.value=P.eq.on?Math.pow(10,P.eq.pre/20):1;"
        L"for(var i=0;i<n.eq.length;i++)n.eq[i].gain.value=P.eq.on?P.eq.g[i]*2:0;"
        L"n.bb.frequency.value=P.bb.f;n.bb.gain.value=P.bb.on?P.bb.l*0.15:0;"
        L"n.sw.frequency.value=P.sw.f;n.sw.gain.value=P.sw.on?P.sw.l*0.12:0;"
        L"n.dl.delayTime.value=P.ec.d/1000;n.fb.gain.value=P.ec.on?P.ec.fb/100:0;"
        L"n.ew.gain.value=P.ec.on?P.ec.w/100:0;n.ed.gain.value=P.ec.on?P.ec.dr/100:1;"
        L"var key=P.rv.s+':'+P.rv.dm;"
        L"if(F.ir!==key){F.ir=key;var len=Math.floor(c.sampleRate*(0.4+P.rv.s/100*2.6)),ir=c.createBuffer(2,len,c.sampleRate);"
        L"for(var ch=0;ch<2;ch++){var d=ir.getChannelData(ch),lp=0,a=0.05+(1-P.rv.dm/100)*0.9;"
        L"for(var k=0;k<len;k++){lp+=((Math.random()*2-1)-lp)*a;d[k]=lp*Math.pow(1-k/len,2.5);}}n.cv.buffer=ir;}"
        L"n.rw.gain.value=P.rv.on?P.rv.w/100*2:0;n.rd.gain.value=P.rv.on?P.rv.dr/100*2:1;"
        L"n.am.gain.value=P.am.on?Math.pow(10,P.am.g/20):1;"
        L"if(P.am.on&&P.am.lim){n.lm.threshold.value=-3;n.lm.knee.value=0;n.lm.ratio.value=20;n.lm.attack.value=0.003;n.lm.release.value=0.1;}"
        L"else{n.lm.threshold.value=0;n.lm.ratio.value=1;}"
        L"if(n.pn)n.pn.pan.value=P.sx.on?(P.sx.b-100)/100:0;"
        L"if(c.state==='suspended')c.resume();";
    wchar_t js[7600];
    int i, any;
    if (!YT_FX_ENABLE || !gWv) return;
    any = gEqOn || gRvOn || gEcOn || gBbOn || gSwOn || gAmOn || gSxOn;
    if (!any && !active) return;                   /* nothing on and never used: leave YouTube's sound alone */
    if (any) active = 1;
    wcscpy(p, L"{f:[");
    for (i = 0; i < EQ_BANDS; i++) { Fmt(t, 160, L"%ls%d", i ? L"," : L"", (int)kEqHz[i]); wcscat(p, t); }
    Fmt(t, 160, L"],eq:{on:%d,pre:%.2f,g:[", gEqOn ? 1 : 0, gEqPre); wcscat(p, t);
    for (i = 0; i < EQ_BANDS; i++) { Fmt(t, 160, L"%ls%.2f", i ? L"," : L"", gEqGain[i]); wcscat(p, t); }
    Fmt(t, 160, L"]},bb:{on:%d,l:%d,f:%d},sw:{on:%d,l:%d,f:%d},", gBbOn ? 1 : 0, gBbLevel, gBbFreq, gSwOn ? 1 : 0, gSwLevel, gSwFreq); wcscat(p, t);
    Fmt(t, 160, L"ec:{on:%d,d:%d,fb:%d,w:%d,dr:%d},", gEcOn ? 1 : 0, gEcDelay, gEcFb, gEcWet, gEcDry); wcscat(p, t);
    Fmt(t, 160, L"rv:{on:%d,s:%d,dm:%d,w:%d,dr:%d},", gRvOn ? 1 : 0, gRvSize, gRvDamp, gRvWet, gRvDry); wcscat(p, t);
    Fmt(t, 160, L"am:{on:%d,g:%d,lim:%d},sx:{on:%d,b:%d}}", gAmOn ? 1 : 0, gAmGain, gAmLim ? 1 : 0, gSxOn ? 1 : 0, gSxBal); wcscat(p, t);
    if (!force && !wcscmp(p, last) && (++tick % 4)) return;     /* same settings: only look again now and then (a new video may need the chain) */
    wcscpy(last, p);
    Fmt(js, 7600, L"(function(P){%ls})(%ls);", body, p);
    YtRun(js);
}

static LRESULT CALLBACK YtProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_SIZE:
        YtLayout();
        return 0;
    case WM_GETMINMAXINFO:
        ((MINMAXINFO *)lp)->ptMinTrackSize.x = 900;
        ((MINMAXINFO *)lp)->ptMinTrackSize.y = 600;
        return 0;
    case WM_ACTIVATE:                              /* F6 and Ctrl+L reach the address box even while the page holds the keyboard */
        if (LOWORD(wp) != WA_INACTIVE) {
            RegisterHotKey(h, 0x5901, 0, VK_F6);
            RegisterHotKey(h, 0x5902, MOD_CONTROL, 'L');
        } else {
            UnregisterHotKey(h, 0x5901);
            UnregisterHotKey(h, 0x5902);
        }
        return 0;
    case WM_HOTKEY:
        if (wp == 0x5901 || wp == 0x5902) {
            SetFocus(hYtQuery);
            SendMessageW(hYtQuery, EM_SETSEL, 0, -1);
            return 0;
        }
        break;
    case WM_TIMER:
        if (wp == 2) {                             /* waiting for the WebView2 setup to finish */
            if (gWv || gWvCtrl) { KillTimer(h, 2); gYtQuiet = 0; }
            else if (++gYtRetry > 75) { KillTimer(h, 2); gYtQuiet = 0; YtTell(L"YouTube is still not ready. Open YouTube again when the installation has finished."); }
            else YtStartWeb();
        }
        if (wp == 1) {
            YtApplySpeed(gYtSpeedNeedsApply);
            gYtSpeedNeedsApply = 0;
            if (!gYtShowCtrls) YtApplyCtrlCss();
                        YtApplyAuto();
            YtApplyEffects(0);
            if (gYtFast > 0 || ++gYtPoll % 3 == 0) YtPollSuggestions();
            if (gYtFast > 0) gYtFast--;
            YtInstallSniff();
            if (gYtMp3Wait > 0) {
                if (gYtMp3Wait == 1) { gYtMp3Wait = 0; YtTell(L"YouTube gives no direct audio link for this video. Play the video for a few seconds and try again. The video page link stays in the link box."); }
                else { gYtMp3Wait--; YtPollMp3(); }
            }
        }
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDYW_GO: {
            wchar_t q[1100];
            GetWindowTextW(hYtQuery, q, 1100);
            YtGoTo(q);
            break;
        }
        case IDYW_LIST:
            if (HIWORD(wp) != LBN_DBLCLK) break;
            /* fall through */
        case IDYW_OPENSUG: {
            int k = (int)SendMessageW(hYtList, LB_GETCURSEL, 0, 0);
            if (k >= 0 && k < gYtSugN) {
                gYtNoFocusMove = 1;
                YtGoTo(gYtSugUrl[k]);
                gYtNoFocusMove = 0;
                gYtFast = 14;
                YtTell(L"Opening the suggested video.");
            }
            break;
        }
        case IDYW_AUTO:
            gYtAuto = !gYtAuto;
            YtAutoText();
            YtIniSpeed(1);
            YtApplyAuto();
            YtTell(gYtAuto ? L"Autoplay on. YouTube goes on with the next video by itself." : L"Autoplay off. YouTube stops when the video ends.");
            break;
        case IDYW_CTRLS:  YtShowCtrls(!gYtShowCtrls, 1); break;
        case IDYW_MP3:
            gYtMp3Wait = 12;
            YtTell(L"Getting the MP3 stream link of this video ...");
            YtPollMp3();
            break;
        case IDYW_COPY: {
            wchar_t lk[4000];
            lk[0] = 0;
            if (hYtLink) GetWindowTextW(hYtLink, lk, 4000);
            if (lk[0]) { YtCopyText(lk); YtTell(L"Link copied."); }
            else YtTell(L"There is no link to copy yet.");
            break;
        }
        case IDYW_STOP:   DestroyWindow(h); break;                       /* really stops and closes YouTube */
        case IDYW_QUAL:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int q = (int)SendMessageW(hYtQual, CB_GETCURSEL, 0, 0);
                if (q >= 0 && q < YW_QUALS) {
                    wchar_t m[120];
                    gYtQualIdx = q;
                    YtIniSpeed(1);
                    YtApplySpeed(1);
                    Fmt(m, 120, L"Quality %ls. If YouTube does not offer it for this video, it uses the nearest one.", kYwQualName[q]);
                    YtTell(m);
                }
            }
            break;
        case IDYW_PAGE:   if (gWvCtrl) BKC(gWvCtrl, 12, BkFnFocus)(gWvCtrl, 0); break;   /* the keyboard goes into the YouTube page */
        case IDYW_BACK:   if (gWv) BKC(gWv, 40, BkFnVoid)(gWv); break;
        case IDYW_FWD:    if (gWv) BKC(gWv, 41, BkFnVoid)(gWv); break;
        case IDYW_RELOAD: if (gWv) BKC(gWv, 31, BkFnVoid)(gWv); break;
        case IDYW_HOME:   YtGoTo(L""); break;
        case IDYW_REW:    YtRun(L"(function(){var v=document.querySelector('video');if(v)v.currentTime=Math.max(0,v.currentTime-10);})();"); YtTell(L"Back 10 seconds"); break;
        case IDYW_FF:     YtRun(L"(function(){var v=document.querySelector('video');if(v)v.currentTime=v.currentTime+10;})();"); YtTell(L"Forward 10 seconds"); break;
        case IDYW_PLAYPAUSE:
            YtRun(L"(function(){var v=document.querySelector('video');if(v){if(v.paused)v.play();else v.pause();}})();");
            break;
        case IDYW_SPEED:
            if (HIWORD(wp) == CBN_SELCHANGE) {
                int q = (int)SendMessageW(hYtSpeed, CB_GETCURSEL, 0, 0);
                if (q >= 0 && q < YW_SPEEDS) {
                    wchar_t m[80];
                    gYtSpeedIdx = q;
                    YtIniSpeed(1);
                    YtApplySpeed(1);
                    Fmt(m, 80, L"Speed %ls. It is remembered for every video.", kYwSpeedName[q]);
                    YtTell(m);
                }
            }
            break;
        case IDOK: {                               /* Enter in the address box */
            HWND f = GetFocus();
            if (f == hYtQuery || IsChild(hYtQuery, f)) SendMessageW(h, WM_COMMAND, IDYW_GO, 0);
            else if (f == hYtList) SendMessageW(h, WM_COMMAND, IDYW_OPENSUG, 0);
            break;
        }
        case IDYW_CLOSE:
        case IDCANCEL:
            SendMessageW(h, WM_CLOSE, 0, 0);
            break;
        }
        return 0;
    case WM_CLOSE:
        DestroyWindow(h);
        return 0;
    case WM_DESTROY:
        KillTimer(h, 1);
        KillTimer(h, 2);
        gYtQuiet = 0;
        UnregisterHotKey(h, 0x5901);
        UnregisterHotKey(h, 0x5902);
        if (gWvCtrl) { BKC(gWvCtrl, 24, BkFnVoid)(gWvCtrl); BKC(gWvCtrl, 2, BkFnRel)(gWvCtrl); gWvCtrl = NULL; }
        if (gWv) { BKC(gWv, 2, BkFnRel)(gWv); gWv = NULL; }
        if (gWvEnv) { BKC(gWvEnv, 2, BkFnRel)(gWvEnv); gWvEnv = NULL; }
        hYt = NULL; hYtQuery = NULL; hYtStatus = NULL; hYtSpeed = NULL; hYtQual = NULL; hYtCtrlBtn = NULL; gYtRow3N = 0; hYtList = NULL; hYtSugLbl = NULL; hYtLink = NULL; hYtLinkLbl = NULL; gYtStream[0] = 0; gYtMp3Wait = 0; hYtAutoBtn = NULL; gYtSugN = 0; gYtShownBody[0] = 0; gYtCurId[0] = 0; gYtGuard = 0; gYtFast = 0;
        if (hMain) SetForegroundWindow(hMain);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

static HWND MkYt(const wchar_t *cls, const wchar_t *txt, DWORD style, int id, int x, int y, int w, int hh)
{
    return CreateWindowExW(0, cls, txt, WS_CHILD | WS_VISIBLE | style, x, y, w, hh, hYt, (HMENU)(INT_PTR)id, gInst, NULL);
}

static void ShowYoutube(void)
{
    RECT r;
    int i, x = 12;
    static const struct { const wchar_t *t; int id; int w; } bt[] = {
        { L"&Back", IDYW_BACK, 72 }, { L"&Forward", IDYW_FWD, 88 }, { L"&Home", IDYW_HOME, 72 }, { L"&Reload", IDYW_RELOAD, 80 },
        { L"Go to &page", IDYW_PAGE, 110 }, { L"Hide player &controls", IDYW_CTRLS, 190 }, { L"&Stop YouTube", IDYW_STOP, 120 },
        { L"C&lose (keeps playing)", IDYW_CLOSE, 180 }, { L"&Autoplay: On", IDYW_AUTO, 140 }
    };
    static const struct { const wchar_t *t; int id; int w; } pb[] = {
        { L"Re&wind 10s", IDYW_REW, 110 }, { L"Pla&y or pause", IDYW_PLAYPAUSE, 130 }, { L"Fast f&orward 10s", IDYW_FF, 150 }
    };
    if (hYt) {                                     /* already running (maybe in the background): bring it back */
        ShowWindow(hYt, IsIconic(hYt) ? SW_RESTORE : SW_SHOW);
        SetForegroundWindow(hYt);
        SetFocus(hYtQuery);
        return;
    }
    if (gState == ST_PLAY) TogglePlay();           /* the player's own sound stops so it does not mix with YouTube */
    r.left = 0; r.top = 0; r.right = 1260; r.bottom = 780;
    AdjustWindowRectEx(&r, WS_OVERLAPPEDWINDOW, FALSE, 0);
    hYt = CreateWindowExW(0, L"BKYtWin", L"YouTube", WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN,
                          CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, hMain, NULL, gInst, NULL);
    if (!hYt) return;
    YtIniSpeed(0);
    MkYt(L"STATIC", L"Search YouTube, or paste a lin&k:", SS_LEFT, 0, 12, 12, 262, 22);
    hYtQuery = MkYt(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP, IDYW_QUERY, 280, 8, 600, 28);
    MkYt(L"BUTTON", L"&Go", BS_PUSHBUTTON | WS_TABSTOP, IDYW_GO, 890, 8, 70, 28);
    for (i = 0; i < 9; i++) {
        HWND b = MkYt(L"BUTTON", bt[i].t, BS_PUSHBUTTON | WS_TABSTOP, bt[i].id, x, 44, bt[i].w, 30);
        if (bt[i].id == IDYW_CTRLS) hYtCtrlBtn = b;
        if (bt[i].id == IDYW_AUTO) hYtAutoBtn = b;
        x += bt[i].w + 6;
    }
    x = 12;
    gYtRow3N = 0;
    for (i = 0; i < 3; i++) {
        hYtRow3[gYtRow3N++] = MkYt(L"BUTTON", pb[i].t, BS_PUSHBUTTON | WS_TABSTOP, pb[i].id, x, 82, pb[i].w, 30);
        x += pb[i].w + 6;
    }
    hYtRow3[gYtRow3N++] = MkYt(L"STATIC", L"Spee&d:", SS_LEFT, 0, x + 6, 88, 56, 22);
    hYtSpeed = MkYt(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDYW_SPEED, x + 64, 82, 130, 220);
    hYtRow3[gYtRow3N++] = hYtSpeed;
    x += 64 + 130 + 16;
    hYtRow3[gYtRow3N++] = MkYt(L"STATIC", L"&Quality:", SS_LEFT, 0, x, 88, 62, 22);
    hYtQual = MkYt(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, IDYW_QUAL, x + 68, 82, 140, 240);
    hYtRow3[gYtRow3N++] = hYtQual;
    MkYt(L"BUTTON", L"Get &MP3 stream link", BS_PUSHBUTTON | WS_TABSTOP, IDYW_MP3, 12, 118, 190, 30);
    hYtLinkLbl = MkYt(L"STATIC", L"Link te&xt:", SS_LEFT, 0, 212, 124, 84, 22);
    hYtLink = MkYt(L"EDIT", L"", WS_BORDER | ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, IDYW_LINK, 300, 118, 600, 28);
    MkYt(L"BUTTON", L"Copy l&ink", BS_PUSHBUTTON | WS_TABSTOP, IDYW_COPY, 12, 154, 120, 30);
    for (i = 0; i < YW_SPEEDS; i++) SendMessageW(hYtSpeed, CB_ADDSTRING, 0, (LPARAM)kYwSpeedName[i]);
    for (i = 0; i < YW_QUALS; i++) SendMessageW(hYtQual, CB_ADDSTRING, 0, (LPARAM)kYwQualName[i]);
    SendMessageW(hYtSpeed, CB_SETCURSEL, (WPARAM)gYtSpeedIdx, 0);
    SendMessageW(hYtQual, CB_SETCURSEL, (WPARAM)gYtQualIdx, 0);
    hYtSugLbl = MkYt(L"STATIC", L"S&uggested videos and results (Enter plays):", SS_LEFT, 0, 12, 222, 340, 22);
    hYtList = MkYt(L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | LBS_NOTIFY | WS_TABSTOP, IDYW_LIST, 12, 246, 340, 400);
    hYtStatus = MkYt(L"STATIC", L"Starting YouTube ...", SS_LEFT | SS_NOPREFIX, IDYW_STATUS, 12, 190, 900, 24);
    EnumChildWindows(hYt, SetFontProc, (LPARAM)gFont);
    YtShowCtrls(gYtShowCtrls, 0);
    YtAutoText();
    YtLayout();
    gWvPending[0] = 0;
    gYtSpeedNeedsApply = 1;
    SetTimer(hYt, 1, 1500, NULL);
    YtStartWeb();
    SetFocus(hYtQuery);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev_, LPSTR cmd, int show)
{
    WNDCLASSEXW wc;
    INITCOMMONCONTROLSEX icc;
    MSG msg;
    int argc, i;
    wchar_t **argv;
    ACCEL ac[] = {
        { FCONTROL | FVIRTKEY, 'O', IDC_OPEN },
        { FCONTROL | FVIRTKEY, 'I', ID_INSTR },
        { FCONTROL | FSHIFT | FVIRTKEY, 'R', ID_RECSTUDIO }
    };
    (void)hPrev_; (void)cmd;

    gInst = hInst;
    /* only one player window: a second start (for example "Play with BK Multimedia Player") hands its files to the first */
    {
        HANDLE mtx = CreateMutexW(NULL, FALSE, L"BKMultimediaPlayerWindows_SingleInstance");
        if (mtx && GetLastError() == ERROR_ALREADY_EXISTS) {
            static wchar_t pack[32768];
            size_t used = 0;
            int an, k, tries;
            wchar_t **av = CommandLineToArgvW(GetCommandLineW(), &an);
            HWND w = NULL;
            for (k = 1; av && k < an; k++) {
                size_t l = wcslen(av[k]) + 1;
                if (used + l + 1 >= sizeof(pack) / sizeof(pack[0])) break;
                memcpy(pack + used, av[k], l * sizeof(wchar_t));
                used += l;
            }
            pack[used++] = 0;                              /* list ends with an empty string */
            if (av) LocalFree(av);
            for (tries = 0; tries < 40 && !w; tries++) {   /* the first window may still be starting */
                w = FindWindowW(L"BKPlayerMain", NULL);
                if (!w) Sleep(100);
            }
            if (w) {
                COPYDATASTRUCT cd;
                DWORD pid = 0;
                DWORD_PTR res = 0;
                GetWindowThreadProcessId(w, &pid);
                AllowSetForegroundWindow(pid);
                cd.dwData = 0x424B5031;
                cd.cbData = (DWORD)(used * sizeof(wchar_t));
                cd.lpData = pack;
                SendMessageTimeoutW(w, WM_COPYDATA, (WPARAM)NULL, (LPARAM)&cd, SMTO_ABORTIFHUNG, 8000, &res);
                return 0;
            }
        }
    }
    InitializeCriticalSection(&gCs);
    ApplyPendingRestore();                 /* a restore prepared by the previous run replaces the settings first */
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    MFStartup(MF_VERSION, MFSTARTUP_FULL);
    EqLoad();
    UiaLoad();
    SubLoadSettings();
    {
        wchar_t ini[MAX_PATH + 40];
        IniPath(ini, MAX_PATH + 40);
        if (ini[0]) gAudioCtl = (int)GetPrivateProfileIntW(L"ui", L"playerctl", 1, ini) ? 1 : 0;
    }
    VlcLoadSettings();
    OnlineLoad();
    srand((unsigned)GetTickCount());

    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    /* video panel class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = VideoProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.lpszClassName = L"BKVideoPanel";
    if (!RegisterClassExW(&wc)) return 1;

    /* equaliser window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = EqProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKEqWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* subtitles window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = SubProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKSubWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* online subtitles window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OnProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKOnWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* YouTube window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = YtProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKYtWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* video tools window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = VidProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKVidWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* instruments window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = InsProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKInsWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* studio recording window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = RecProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"BKRecWin";
    if (!RegisterClassExW(&wc)) return 1;

    /* main window class */
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.hIcon = LoadIconW(NULL, (LPCWSTR)IDI_APPLICATION);
    wc.lpszClassName = L"BKPlayerMain";
    if (!RegisterClassExW(&wc)) return 1;

    gAccel = CreateAcceleratorTableW(ac, (int)(sizeof(ac) / sizeof(ac[0])));
    if (ShellIsOn()) ShellRegister(1);      /* keep the Explorer menu pointing at this exe if it was moved */

    hMain = CreateWindowExW(WS_EX_ACCEPTFILES, wc.lpszClassName, APP_NAME,
                            WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN,
                            CW_USEDEFAULT, CW_USEDEFAULT, 880, 640,
                            NULL, NULL, hInst, NULL);
    if (!hMain) return 1;
    ShowWindow(hMain, show);
    SetFocus(hList);
    if (TutIsFirstRun()) TutShow(1);               /* the big page-by-page tutorial, full size, until the user ticks "Don't show this tutorial at startup" */

    /* files given on the command line ("Open with" or drag onto the exe) */
    argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        int before = gN;
        for (i = 1; i < argc; i++) AddPath(argv[i]);
        LocalFree(argv);
        AfterAdd(before);
    }
    if (hTut) { SetForegroundWindow(hTut); SetFocus(hTutEdit); }   /* first run: keep the tutorial in front */

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (hEq && IsDialogMessageW(hEq, &msg)) continue;
        if (hSub && IsDialogMessageW(hSub, &msg)) continue;
        if (hOn && IsDialogMessageW(hOn, &msg)) continue;
        if (hYt && IsDialogMessageW(hYt, &msg)) continue;
        if (hVid && IsDialogMessageW(hVid, &msg)) continue;
        if (hIns && InsKey(&msg)) continue;                 /* piano keys etc. first, so letters play notes */
        if (hIns && IsDialogMessageW(hIns, &msg)) continue;
        if (hRec && RecKey(&msg)) continue;                 /* F9 starts and stops the studio recording */
        if (hRec && IsDialogMessageW(hRec, &msg)) continue;
        if (hTut && TutKey(&msg)) continue;
        if (hTut && IsDialogMessageW(hTut, &msg)) continue;
        if ((msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN || msg.message == WM_KEYUP || msg.message == WM_SYSKEYUP) &&
            GetAncestor(msg.hwnd, GA_ROOT) == hMain && AltMenuKey(&msg))
            continue;
        if ((msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) &&
            GetAncestor(msg.hwnd, GA_ROOT) == hMain && HandleKey(&msg))
            continue;
        if (TranslateAcceleratorW(hMain, gAccel, &msg)) continue;
        if (IsDialogMessageW(hMain, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    EqSave();
    SubSave();
    if (gVoice) { gVoice->lpVtbl->Release(gVoice); gVoice = NULL; }
    if (gAccel) DestroyAcceleratorTable(gAccel);
    MFShutdown();
    CoUninitialize();
    DeleteCriticalSection(&gCs);
    return (int)msg.wParam;
}
