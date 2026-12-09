/* settings.c - the window of the program with only the original game: play, go on, and every setting (launcher.c opens it).
 *
 *   settings.ini          the picture and what of the console stays: this program's own
 *   engine/config.ini     the window, the sound and the controls: the engine reads and writes it too (cyc_settings.h);
 *                         when run straight from build\ beside nes_game.exe, config.ini and SDL2.dll sit there instead
 *
 * What is changed is written at once. The game comes back here when Escape is pressed in it, and goes on where it was.
 */
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"

#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='amd64' publicKeyToken='6595b64144ccf1df' language='*'\"")

#define OWN L"settings.ini"
#define HOST (local_engine() ? L"config.ini" : L"engine\\config.ini")
#define PLACE L"game\\place.state"
#define BACK L"Local\\Nekketsu Soccer Recomp settings"       /* game.c: Escape was pressed */
enum { ACTIONS = 8, NONE = -1, TICK = 1, SEEK = 2 };

static const struct { const wchar_t *key, *name, *keyboard, *gamepad; } ACTION[ACTIONS] = {
    { L"up", L"Up", L"Up", L"dpup" }, { L"down", L"Down", L"Down", L"dpdown" }, { L"left", L"Left", L"Left", L"dpleft" }, { L"right", L"Right", L"Right", L"dpright" },
    { L"a", L"Pass", L"Z", L"a" }, { L"b", L"Shoot", L"X", L"x" }, { L"start", L"Start", L"Return", L"start" }, { L"select", L"Select", L"\\", L"back" } };
static const struct { const wchar_t *value, *name; } SHAPES[] = {
    { L"4:3", L"Original (4:3)" }, { L"wide", L"Widescreen (16:9)" }, { L"21:9", L"Ultrawide (21:9)" }, { L"32:9", L"Super ultrawide (32:9)" } };
static const struct { int player; const wchar_t *value, *name; } SOURCES[] = {
    { 0, L"1", L"Keyboard or gamepad" }, { 0, L"2", L"Gamepad only" }, { 1, L"2", L"Gamepad" }, { 1, L"1", L"Keyboard" }, { 1, L"0", L"Nobody" } };
static const wchar_t *const CHECKS[][3] = { { L"SmoothMotion", L"0" }, { L"RemoveSlowdown", L"1" }, { L"RemoveFlicker", L"1" } };

static HWND s_window;
static int  s_asking = NONE;                                  /* a button that waits for its key, or 100 + one for the gamepad's */
static BOOL s_released;

/* ---- what is kept ---- */

static BOOL file_there(const wchar_t *path) { DWORD a = GetFileAttributesW(path); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static BOOL local_engine(void)
{
    static int local;
    if (!local) local = !file_there(L"engine\\NekketsuSoccer.exe") && file_there(L"nes_game.exe") ? 1 : -1;
    return local > 0;
}

static const wchar_t *full(const wchar_t *file) { static wchar_t p[2][MAX_PATH]; static int n; n ^= 1; GetFullPathNameW(file, MAX_PATH, p[n], NULL); return p[n]; }
static void put(const wchar_t *file, const wchar_t *section, const wchar_t *key, const wchar_t *value) { WritePrivateProfileStringW(section, key, value, full(file)); }
static const wchar_t *get(const wchar_t *file, const wchar_t *section, const wchar_t *key, const wchar_t *usual)
{
    static wchar_t v[4][64];
    static int n;
    n = (n + 1) % 4;
    GetPrivateProfileStringW(section, key, usual, v[n], 64, full(file));
    return v[n];
}
static const wchar_t *own(const wchar_t *key, const wchar_t *usual) { return get(OWN, L"Settings", key, usual); }

static int player(void) { return (int)SendDlgItemMessageW(s_window, ID_PLAYER, CB_GETCURSEL, 0, 0) == 1; }
static const wchar_t *part(int who, BOOL pad) { return pad ? who ? L"Gamepad.Player2" : L"Gamepad.Player1" : who ? L"Keyboard.Player2" : L"Keyboard.Player1"; }
static const wchar_t *bound(int who, int i, BOOL pad) { return get(HOST, part(who, pad), ACTION[i].key, pad ? ACTION[i].gamepad : who ? L"None" : ACTION[i].keyboard); }

/* How the picture is scaled follows from its shape: whole pixels are kept sharp at any size. */
static void scaling(void)
{
    BOOL four = !wcscmp(own(L"Screen", L"4:3"), L"4:3");
    put(HOST, L"Display", L"IntegerScale", L"0");
    put(HOST, L"Display", L"SharpFilter", four ? L"0" : L"1");
    put(HOST, L"Display", L"LinearFilter", four ? L"1" : L"0");
}

/* ---- the controls ---- */

static const wchar_t *pad_name(const wchar_t *v)
{
    static const wchar_t *const NAMES[][2] = { { L"a", L"A" }, { L"b", L"B" }, { L"x", L"X" }, { L"y", L"Y" }, { L"back", L"Back" }, { L"start", L"Start" }, { L"dpup", L"D-pad up" },
        { L"dpdown", L"D-pad down" }, { L"dpleft", L"D-pad left" }, { L"dpright", L"D-pad right" }, { L"leftshoulder", L"Left bumper" }, { L"rightshoulder", L"Right bumper" },
        { L"lefttrigger+", L"Left trigger" }, { L"righttrigger+", L"Right trigger" }, { L"leftstick", L"Left stick press" }, { L"rightstick", L"Right stick press" }, { L"guide", L"Guide" },
        { L"leftx-", L"Left stick left" }, { L"leftx+", L"Left stick right" }, { L"lefty-", L"Left stick up" }, { L"lefty+", L"Left stick down" },
        { L"rightx-", L"Right stick left" }, { L"rightx+", L"Right stick right" }, { L"righty-", L"Right stick up" }, { L"righty+", L"Right stick down" } };
    for (int i = 0; i < (int)(sizeof NAMES / sizeof NAMES[0]); i++) if (!wcscmp(v, NAMES[i][0])) return NAMES[i][1];
    return v;
}

static void draw_controls(void)
{
    const int who = player();
    const wchar_t source = *get(HOST, L"Input", who ? L"Player2Source" : L"Player1Source", who ? L"2" : L"1");
    for (int pad = 0; pad < 2; pad++)
        for (int i = 0; i < ACTIONS; i++) {
            wchar_t text[100];
            const wchar_t *v = bound(who, i, pad);
            const HWND b = GetDlgItem(s_window, (pad ? ID_PADS : ID_KEYS) + i);
            if (s_asking == pad * 100 + i) swprintf_s(text, 100, L"%s: press a %s...", ACTION[i].name, pad ? L"button" : L"key");
            else swprintf_s(text, 100, L"%s: %s", ACTION[i].name, !_wcsicmp(v, L"none") ? L"-" : pad ? pad_name(v) : !wcscmp(v, L"Return") ? L"Enter" : v);
            SetWindowTextW(b, text);
            EnableWindow(b, pad ? source != '0' && !(who && source == '1') : source == '1');
        }
}

static void give(const wchar_t *value)                        /* what another action of any player had is exchanged */
{
    const BOOL pad = s_asking >= 100;
    const int i = s_asking % 100, who = player();
    wchar_t was[64];
    wcscpy_s(was, 64, bound(who, i, pad));
    for (int w = 0; w < 2; w++)
        for (int k = 0; k < ACTIONS; k++)
            if ((!pad || w == who) && !_wcsicmp(bound(w, k, pad), value)) put(HOST, part(w, pad), ACTION[k].key, was);
    put(HOST, part(who, pad), ACTION[i].key, value);
    s_asking = NONE;
    draw_controls();
}

/* A key's name as the engine knows it (SDL): by its place on the keyboard, whatever is printed on it. */
static const wchar_t *key_name(LPARAM l)
{
    static const wchar_t *const MAIN[] = { 0, 0, L"1", L"2", L"3", L"4", L"5", L"6", L"7", L"8", L"9", L"0", L"-", L"=", L"Backspace", 0, L"Q", L"W", L"E", L"R", L"T", L"Y", L"U", L"I", L"O", L"P",
        L"[", L"]", L"Return", L"Left Ctrl", L"A", L"S", L"D", L"F", L"G", L"H", L"J", L"K", L"L", L";", L"'", L"`", L"Left Shift", L"\\", L"Z", L"X", L"C", L"V", L"B", L"N", L"M", L",", L".", L"/",
        L"Right Shift", L"Keypad *", L"Left Alt", L"Space", 0, L"F1", L"F2", 0, L"F4", L"F5", L"F6", 0, 0, L"F9", L"F10", 0, 0, L"Keypad 7", L"Keypad 8", L"Keypad 9", L"Keypad -", L"Keypad 4", L"Keypad 5",
        L"Keypad 6", L"Keypad +", L"Keypad 1", L"Keypad 2", L"Keypad 3", L"Keypad 0", L"Keypad ." };
    static const struct { int code; const wchar_t *name; } MORE[] = { { 0x1C, L"Keypad Enter" }, { 0x1D, L"Right Ctrl" }, { 0x35, L"Keypad /" }, { 0x38, L"Right Alt" }, { 0x47, L"Home" }, { 0x48, L"Up" },
        { 0x49, L"PageUp" }, { 0x4B, L"Left" }, { 0x4D, L"Right" }, { 0x4F, L"End" }, { 0x50, L"Down" }, { 0x51, L"PageDown" }, { 0x52, L"Insert" }, { 0x53, L"Delete" } };
    const int code = l >> 16 & 0xFF;
    if (!(l & 1 << 24)) return code < (int)(sizeof MAIN / sizeof MAIN[0]) ? MAIN[code] : NULL;
    for (int i = 0; i < (int)(sizeof MORE / sizeof MORE[0]); i++) if (MORE[i].code == code) return MORE[i].name;
    return NULL;
}

static LRESULT CALLBACK on_button(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
{
    (void)data;
    const BOOL mine = s_asking != NONE && (s_asking >= 100 ? ID_PADS + s_asking - 100 : ID_KEYS + s_asking) == (int)id;
    if (mine && m == WM_GETDLGCODE) return DLGC_WANTALLKEYS;
    if (mine && (m == WM_KEYDOWN || m == WM_SYSKEYDOWN)) {
        if (w == VK_ESCAPE) { s_asking = NONE; draw_controls(); }
        else if (s_asking < 100 && !(l & 1 << 30) && key_name(l)) give(key_name(l));
        return 0;                                             /* a key that is held since before is not the answer */
    }
    if (mine && (m == WM_KEYUP || m == WM_SYSKEYUP || m == WM_CHAR || m == WM_SYSCHAR)) return 0;
    if (mine && m == WM_KILLFOCUS) { s_asking = NONE; draw_controls(); }
    return DefSubclassProc(h, m, w, l);
}

/* The gamepads, through the engine's own SDL: the names are then the ones it understands. */
typedef struct { int (__cdecl *init)(UINT32), (__cdecl *hint)(const char *, const char *), (__cdecl *count)(void), (__cdecl *is)(int); void *(__cdecl *open)(int); void (__cdecl *update)(void);
    BYTE (__cdecl *button)(void *, int); INT16 (__cdecl *axis)(void *, int); const char *(__cdecl *button_name)(int), *(__cdecl *axis_name)(int); } Sdl;

static BOOL gamepad(char out[32])                             /* what is pressed on any of them */
{
    static Sdl s;
    static int state;
    if (!state) {
        HMODULE d = LoadLibraryExW(full(local_engine() ? L"SDL2.dll" : L"engine\\SDL2.dll"), NULL, LOAD_WITH_ALTERED_SEARCH_PATH);
        static const char *const NAMES[] = { "SDL_Init", "SDL_SetHint", "SDL_NumJoysticks", "SDL_IsGameController", "SDL_GameControllerOpen", "SDL_GameControllerUpdate", "SDL_GameControllerGetButton",
            "SDL_GameControllerGetAxis", "SDL_GameControllerGetStringForButton", "SDL_GameControllerGetStringForAxis" };
        state = d ? 1 : 2;
        for (int i = 0; state == 1 && i < 10; i++) if (!(((FARPROC *)&s)[i] = GetProcAddress(d, NAMES[i]))) state = 2;
        if (state == 1) { s.hint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1"); if (s.init(0x2000)) state = 2; }
    }
    if (state == 2) return FALSE;
    s.update();
    for (int i = 0; i < s.count(); i++) {
        void *c = s.is(i) ? s.open(i) : NULL;
        for (int b = 0; c && b < 15; b++) if (s.button(c, b) && s.button_name(b)) { sprintf_s(out, 32, "%s", s.button_name(b)); return TRUE; }
        for (int a = 0; c && a < 6; a++) if (abs(s.axis(c, a)) > 20000) { sprintf_s(out, 32, "%s%c", s.axis_name(a), s.axis(c, a) > 0 ? '+' : '-'); return TRUE; }
    }
    return FALSE;
}

static void seek(void)
{
    char v[32];
    wchar_t name[32];
    if (s_asking < 100) { KillTimer(s_window, SEEK); return; }
    if (!gamepad(v)) { s_released = TRUE; return; }
    if (!s_released) return;
    swprintf_s(name, 32, L"%hs", v);
    KillTimer(s_window, SEEK);
    give(name);
}

/* ---- the window ---- */

static void show(void)
{
    const int at = (int)SendDlgItemMessageW(s_window, ID_PLAYER, CB_GETCURSEL, 0, 0), who = at == 1;
    const wchar_t *shape = own(L"Screen", L"4:3"), *source = get(HOST, L"Input", who ? L"Player2Source" : L"Player1Source", who ? L"2" : L"1");
    const BOOL place = GetFileAttributesW(PLACE) != INVALID_FILE_ATTRIBUTES;
    wchar_t text[16];
    for (int i = 0; i < 4; i++) if (!wcscmp(shape, SHAPES[i].value)) SendDlgItemMessageW(s_window, ID_SHAPE, CB_SETCURSEL, i, 0);
    SendDlgItemMessageW(s_window, ID_FULL, CB_SETCURSEL, *get(HOST, L"Display", L"Fullscreen", L"0") != '0', 0);
    for (int i = 0; i < 3; i++) CheckDlgButton(s_window, ID_SMOOTH + i, *own(CHECKS[i][0], CHECKS[i][1]) == '1');
    const int volume = _wtoi(get(HOST, L"Audio", L"Volume", L"100"));
    SendDlgItemMessageW(s_window, ID_VOLUME, TBM_SETPOS, TRUE, volume);
    swprintf_s(text, 16, L"%d%%", volume);
    SetDlgItemTextW(s_window, ID_PERCENT, text);
    SendDlgItemMessageW(s_window, ID_SOURCE, CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < 5; i++) {
        if (SOURCES[i].player != who) continue;
        int n = (int)SendDlgItemMessageW(s_window, ID_SOURCE, CB_ADDSTRING, 0, (LPARAM)SOURCES[i].name);
        SendDlgItemMessageW(s_window, ID_SOURCE, CB_SETITEMDATA, n, i);
        if (!wcscmp(source, SOURCES[i].value)) SendDlgItemMessageW(s_window, ID_SOURCE, CB_SETCURSEL, n, 0);
    }
    EnableWindow(GetDlgItem(s_window, ID_GO_ON), place);
    draw_controls();
}

static void play(BOOL go_on)
{
    static BOOL opened;                                         /* the intro is for the first time after the program is opened */
    wchar_t line[512];
    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    DWORD code = 1;
    HANDLE back = CreateEventW(NULL, TRUE, FALSE, BACK);
    ResetEvent(back);
    scaling();
    SetEnvironmentVariableW(L"NESRECOMP_REPLAY_RECORD", L"0");     /* the engine's own recorder, for those who develop it */
    swprintf_s(line, 512, L"%s game\\cartridge.nes --view %s --motion %s --pace %s --sprites %s --place " PLACE L"%s%s",
        local_engine() ? L"nes_game.exe" : L"engine\\NekketsuSoccer.exe", own(L"Screen", L"4:3"),
        *own(L"SmoothMotion", L"0") == '1' ? L"smooth" : L"steps", *own(L"RemoveSlowdown", L"1") == '1' ? L"steady" : L"console", *own(L"RemoveFlicker", L"1") == '1' ? L"all" : L"console",
        go_on ? L" --go-on" : L"", opened ? L"" : local_engine() ? L" --intro intro.png" : L" --intro engine\\intro.png");
    opened = TRUE;
    if (CreateProcessW(NULL, line, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        AllowSetForegroundWindow(pi.dwProcessId);
        ShowWindow(s_window, SW_HIDE);
        WaitForSingleObject(pi.hProcess, INFINITE);
        GetExitCodeProcess(pi.hProcess, &code);
        CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
    }
    const BOOL here = WaitForSingleObject(back, 0) == WAIT_OBJECT_0;
    CloseHandle(back);
    if (code) MessageBoxW(s_window, L"The game did not start. Make sure you extracted the whole folder.", TITLE, MB_ICONERROR | MB_SETFOREGROUND);
    else if (!here) { EndDialog(s_window, 0); return; }        /* its window was closed, not left for the settings */
    show();
    ShowWindow(s_window, SW_SHOW);
    SetForegroundWindow(s_window);
    const BOOL place = GetFileAttributesW(PLACE) != INVALID_FILE_ATTRIBUTES;
    SendMessageW(s_window, WM_NEXTDLGCTL, (WPARAM)GetDlgItem(s_window, place ? ID_GO_ON : ID_PLAY), TRUE);
}

static void usual(void)                                        /* everything as it was on the first day */
{
    DeleteFileW(OWN);
    put(HOST, L"Display", L"Fullscreen", L"0");
    put(HOST, L"Audio", L"Volume", L"100");
    put(HOST, L"Input", L"Player1Source", L"1");
    put(HOST, L"Input", L"Player2Source", L"2");
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < ACTIONS; i++) put(HOST, part(k & 1, k > 1), ACTION[i].key, k > 1 ? ACTION[i].gamepad : k ? L"None" : ACTION[i].keyboard);
    show();
}

static INT_PTR CALLBACK on_dialog(HWND h, UINT m, WPARAM w, LPARAM l)
{
    const int id = LOWORD(w), what = HIWORD(w);
    wchar_t text[16];
    switch (m) {
    case WM_INITDIALOG:
        s_window = h;
        SendMessageW(h, WM_SETICON, ICON_BIG, (LPARAM)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
        SendMessageW(h, WM_SETICON, ICON_SMALL, (LPARAM)LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON, 16, 16, 0));
        for (int i = 0; i < 4; i++) SendDlgItemMessageW(h, ID_SHAPE, CB_ADDSTRING, 0, (LPARAM)SHAPES[i].name);
        SendDlgItemMessageW(h, ID_FULL, CB_ADDSTRING, 0, (LPARAM)L"Window");
        SendDlgItemMessageW(h, ID_FULL, CB_ADDSTRING, 0, (LPARAM)L"Full screen");
        SendDlgItemMessageW(h, ID_PLAYER, CB_ADDSTRING, 0, (LPARAM)L"Player 1");
        SendDlgItemMessageW(h, ID_PLAYER, CB_ADDSTRING, 0, (LPARAM)L"Player 2");
        SendDlgItemMessageW(h, ID_PLAYER, CB_SETCURSEL, 0, 0);
        SendDlgItemMessageW(h, ID_VOLUME, TBM_SETRANGE, FALSE, MAKELPARAM(0, 100));
        SendDlgItemMessageW(h, ID_VOLUME, TBM_SETPAGESIZE, 0, 10);
        SendDlgItemMessageW(h, ID_VOLUME, TBM_SETTICFREQ, 10, 0);
        for (int i = 0; i < ACTIONS; i++) SetWindowSubclass(GetDlgItem(h, ID_KEYS + i), on_button, ID_KEYS + i, 0), SetWindowSubclass(GetDlgItem(h, ID_PADS + i), on_button, ID_PADS + i, 0);
        show();
        SetTimer(h, TICK, 1000, NULL);
        SendMessageW(h, WM_TIMER, TICK, 0);
        SetForegroundWindow(h);
        return TRUE;
    case WM_TIMER:
        if (w == SEEK) seek();
        else { ShowWindow(GetDlgItem(h, ID_PREPARING), game_prepared() ? SW_HIDE : SW_SHOW); if (game_prepared()) KillTimer(h, TICK); }
        return TRUE;
    case WM_HSCROLL:
        swprintf_s(text, 16, L"%d", (int)SendDlgItemMessageW(h, ID_VOLUME, TBM_GETPOS, 0, 0));
        put(HOST, L"Audio", L"Volume", text);
        wcscat_s(text, 16, L"%");
        SetDlgItemTextW(h, ID_PERCENT, text);
        return TRUE;
    case WM_CLOSE: EndDialog(h, 0); return TRUE;
    case WM_COMMAND: break;
    default: return FALSE;
    }
    (void)l;
    const int at = what == CBN_SELCHANGE && id >= ID_SHAPE && id <= ID_SOURCE ? (int)SendDlgItemMessageW(h, id, CB_GETCURSEL, 0, 0) : 0;
    if (id == ID_PLAY || id == ID_GO_ON) play(id == ID_GO_ON);
    else if (id == ID_RESET) usual();
    else if (id == IDCANCEL) EndDialog(h, 0);
    else if (what == CBN_SELCHANGE && id == ID_SHAPE) put(OWN, L"Settings", L"Screen", SHAPES[at].value);
    else if (what == CBN_SELCHANGE && id == ID_FULL) put(HOST, L"Display", L"Fullscreen", at ? L"1" : L"0");
    else if (what == CBN_SELCHANGE && id == ID_PLAYER) show();
    else if (what == CBN_SELCHANGE && id == ID_SOURCE) {
        put(HOST, L"Input", player() ? L"Player2Source" : L"Player1Source", SOURCES[SendDlgItemMessageW(h, ID_SOURCE, CB_GETITEMDATA, at, 0)].value);
        draw_controls();
    }
    else if (id >= ID_SMOOTH && id < ID_SMOOTH + 3) put(OWN, L"Settings", CHECKS[id - ID_SMOOTH][0], IsDlgButtonChecked(h, id) ? L"1" : L"0");
    else if (what == BN_CLICKED && id >= ID_KEYS && id < ID_KEYS + ACTIONS) { s_asking = id - ID_KEYS; draw_controls(); }
    else if (what == BN_CLICKED && id >= ID_PADS && id < ID_PADS + ACTIONS) { s_asking = 100 + id - ID_PADS; s_released = FALSE; draw_controls(); SetTimer(h, SEEK, 30, NULL); }
    else return FALSE;
    return TRUE;
}

void settings_window(void)
{
    INITCOMMONCONTROLSEX c = { sizeof c, ICC_BAR_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&c);
    DialogBoxParamW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(ID_WINDOW), NULL, on_dialog, 0);
}
