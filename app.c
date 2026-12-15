#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <wchar.h>
#include "engine.h"

#define TITLE L"EDC Autocorrect"
#define WM_TRAY (WM_APP + 51)
#define TAG ((ULONG_PTR)0x45444332)
enum { PAUSE = 1, RELOAD, STARTUP, FOLDER, QUIT };
static const WCHAR runKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const WCHAR runName[] = L"EDCAutocorrect";
static WCHAR exe[4096], folder[4096], settings[4128], fixes[4128], quoted[4100];
static Engine *engine;
static Token token;
static HWND window, focus;
static NOTIFYICONDATAW icon;
static int paused, hotkey;
static UINT taskbar;
static DWORD last;
static HKL layout;
static HHOOK kb, mouse;

static void warn(const WCHAR *s) {
    MessageBoxW(window, s, TITLE, MB_OK | MB_ICONWARNING);
}
static int paths(void) {
    DWORD n = GetModuleFileNameW(NULL, exe, COUNT(exe));
    if (!n || n >= COUNT(exe))
        return 0;
    wcscpy(folder, exe);
    WCHAR *p = wcsrchr(folder, L'\\');
    if (!p)
        return 0;
    p[1] = 0;
    wcscat(wcscpy(settings, folder), L"settings.txt");
    wcscat(wcscpy(fixes, folder), L"custom.txt");
    wcscat(wcscat(wcscpy(quoted, L"\""), exe), L"\"");
    return 1;
}
static int seed(const WCHAR *path, const char *text) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_FILE_EXISTS;
    DWORD done = 0, len = (DWORD)strlen(text);
    BOOL ok = WriteFile(h, text, len, &done, NULL);
    CloseHandle(h);
    return ok && done == len;
}
typedef WCHAR PathChar;
#include "config.h"
static int down(int k) {
    return (GetAsyncKeyState(k) & 0x8000) != 0;
}
static int target(HWND *out, HKL *lang) {
    GUITHREADINFO gi = {0};
    gi.cbSize = sizeof(gi);
    if (!GetGUIThreadInfo(0, &gi) || !gi.hwndFocus ||
        gi.flags & (GUI_INMENUMODE | GUI_POPUPMENUMODE | GUI_INMOVESIZE))
        return 0;
    HWND f = gi.hwndFocus;
    if (f != focus)
        reset(&token);
    if (!token.n && !token.undo && !token.skip) {
        DWORD tid = GetWindowThreadProcessId(f, NULL);
        if (!tid)
            return 0;
        *lang = GetKeyboardLayout(tid);
    }
    if (GetWindowLongPtrW(f, GWL_STYLE) & ES_PASSWORD) {
        WCHAR cls[80] = {0};
        GetClassNameW(f, cls, COUNT(cls));
        if (!_wcsicmp(cls, L"Edit") || !_wcsnicmp(cls, L"RichEdit", 8) || wcsstr(cls, L".EDIT."))
            return 0;
    }
    *out = f;
    return 1;
}
static void pair(INPUT *buf, UINT *n, WORD vk, WORD scan) {
    INPUT a = {0};
    a.type = INPUT_KEYBOARD;
    a.ki.wVk = vk;
    a.ki.wScan = scan;
    a.ki.dwFlags = vk ? 0 : KEYEVENTF_UNICODE;
    a.ki.dwExtraInfo = TAG;
    buf[(*n)++] = a;
    a.ki.dwFlags |= KEYEVENTF_KEYUP;
    buf[(*n)++] = a;
}
static UINT compose(const Edit *op, INPUT *buf) {
    UINT n = 0;
    for (unsigned i = 0; i < op->erase; i++)
        pair(buf, &n, VK_BACK, 0);
    for (const char *p = op->insert; *p; p++)
        pair(buf, &n, 0, (unsigned char)*p);
    if (op->boundary) {
        int b = op->boundary;
        if (b == '\r' || b == '\t' || b == ' ')
            pair(buf, &n, (WORD)b, 0);
        else
            pair(buf, &n, 0, (WORD)b);
    }
    return n;
}
static int process(const KBDLLHOOKSTRUCT *k) {
    DWORD vk = k->vkCode;
    if (paused || k->dwExtraInfo == TAG)
        return 0;
    if ((k->flags & LLKHF_INJECTED) || vk > 255) {
        reset(&token);
        return 0;
    }
    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_CAPITAL)
        return 0;
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_LWIN || vk == VK_RWIN ||
        down(VK_CONTROL) || down(VK_MENU) || down(VK_LWIN) || down(VK_RWIN)) {
        reset(&token);
        return 0;
    }
    if (!target(&focus, &layout)) {
        reset(&token);
        focus = NULL;
        return 0;
    }
    if (k->time - last > 10000)
        reset(&token);
    last = k->time;
    int shift = down(VK_SHIFT), c = 0;
    if (vk == VK_BACK || vk == VK_TAB || vk == VK_RETURN || vk == VK_SPACE) {
        if (shift && (vk == VK_BACK || vk == VK_TAB)) {
            reset(&token);
            return 0;
        }
        c = (int)vk;
    } else {
        BYTE keys[256] = {0};
        WCHAR chars[8];
        keys[VK_CAPITAL] = (BYTE)(GetKeyState(VK_CAPITAL) & 1);
        keys[VK_SHIFT] = shift ? 128 : 0;
        int n = ToUnicodeEx(vk, k->scanCode, keys, chars, COUNT(chars), 4, layout);
        if (!n) {
            reset(&token);
            return 0;
        }
        if (n == 1 && chars[0] >= 32 && chars[0] < 127)
            c = chars[0];
    }
    Edit op;
    if (!step(engine, &token, c, &op))
        return 0;
    GUITHREADINFO gi = {0};
    gi.cbSize = sizeof(gi);
    if (!GetGUIThreadInfo(0, &gi) || gi.hwndFocus != focus) {
        reset(&token);
        return 0;
    }
    INPUT batch[2 * (RESULT_CAP + TOKEN_CAP + 2)];
    UINT n = compose(&op, batch);
    UINT sent = SendInput(n, batch, sizeof(INPUT));
    if (sent != n) {
        reset(&token);
        return 0;
    }
    return 1;
}
static LRESULT CALLBACK keyboardProc(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION) {
        if (w == WM_KEYDOWN && process((KBDLLHOOKSTRUCT *)l))
            return 1;
        if (w == WM_SYSKEYDOWN)
            reset(&token);
    }
    return CallNextHookEx(NULL, code, w, l);
}
static LRESULT CALLBACK mouseProc(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION &&
        (w == WM_LBUTTONDOWN || w == WM_RBUTTONDOWN || w == WM_MBUTTONDOWN || w == WM_XBUTTONDOWN))
        reset(&token);
    return CallNextHookEx(NULL, code, w, l);
}

static BOOL tray(DWORD action) {
    icon.cbSize = sizeof(icon);
    icon.hWnd = window;
    icon.uID = 1;
    icon.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    icon.uCallbackMessage = WM_TRAY;
    icon.hIcon =
        paused ? LoadIconW(NULL, IDI_WARNING) : LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1));
    if (!icon.hIcon)
        icon.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcscpy(icon.szTip, paused          ? L"EDC Autocorrect | Paused"
                       : engine->slang ? L"EDC Autocorrect | Chat on"
                                       : L"EDC Autocorrect | On");
    if (hotkey)
        wcscat(icon.szTip, L" | Ctrl+Alt+P");
    return Shell_NotifyIconW(action, &icon);
}
static void toggle(void) {
    reset(&token);
    paused = !paused;
    tray(NIM_MODIFY);
}
static int startup(void) {
    WCHAR current[4100];
    DWORD len = sizeof(current);
    if (RegGetValueW(HKEY_CURRENT_USER, runKey, runName, RRF_RT_REG_SZ, NULL, current, &len) !=
        ERROR_SUCCESS)
        return 0;
    return !_wcsicmp(current, quoted) || !_wcsicmp(current, exe);
}
static void changeStartup(void) {
    LONG ret = startup() ? RegDeleteKeyValueW(HKEY_CURRENT_USER, runKey, runName)
                         : RegSetKeyValueW(HKEY_CURRENT_USER, runKey, runName, REG_SZ, quoted,
                                           (DWORD)((wcslen(quoted) + 1) * sizeof(WCHAR)));
    if (ret != ERROR_SUCCESS)
        warn(L"Could not update Start with Windows.");
}
static void menu(void) {
    POINT pt;
    if (!GetCursorPos(&pt))
        return;
    HMENU h = CreatePopupMenu();
    if (!h)
        return;
    AppendMenuW(h, MF_STRING, PAUSE, paused ? L"Resume autocorrect" : L"Pause autocorrect");
    AppendMenuW(h, MF_SEPARATOR, 0, NULL);
    AppendMenuW(h, MF_STRING, FOLDER, L"Open settings folder");
    AppendMenuW(h, MF_STRING, RELOAD, L"Reload settings and custom words");
    AppendMenuW(h, MF_STRING | (startup() ? MF_CHECKED : 0), STARTUP, L"Start with Windows");
    AppendMenuW(h, MF_SEPARATOR, 0, NULL);
    AppendMenuW(h, MF_STRING, QUIT, L"Exit");
    SetForegroundWindow(window);
    int id = TrackPopupMenu(h, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, window, NULL);
    DestroyMenu(h);
    PostMessageW(window, WM_NULL, 0, 0);
    reset(&token);
    switch (id) {
    case PAUSE:
        toggle();
        break;
    case RELOAD:
        if (!loadConfig())
            warn(L"Check settings.txt and custom.txt. The previous rules are still active.");
        tray(NIM_MODIFY);
        break;
    case STARTUP:
        changeStartup();
        break;
    case FOLDER:
        ShellExecuteW(NULL, L"open", folder, NULL, NULL, SW_SHOWNORMAL);
        break;
    case QUIT:
        DestroyWindow(window);
        break;
    }
}
static LRESULT CALLBACK handler(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (taskbar && msg == taskbar) {
        tray(NIM_ADD);
        return 0;
    }
    switch (msg) {
    case WM_TRAY:
        if (l == WM_RBUTTONUP || l == WM_CONTEXTMENU)
            menu();
        if (l == WM_LBUTTONDBLCLK)
            toggle();
        return 0;
    case WM_HOTKEY:
        if (w == 1)
            toggle();
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR args, int show) {
    (void)prev;
    (void)show;
    if (!paths())
        return 1;
    if (!wcscmp(args, L"--self-test")) {
        Engine *e = build("edc", 5, 1);
        if (!e)
            return 2;
        char out[RESULT_CAP];
        Edit op;
        int ok = correct(e, "ik", out) && !strcmp(out, "idk") && correct(e, "ix", out) &&
                 !strcmp(out, "idc") && !correct(e, "fr", out) && !correct(e, "i", out);
        ok = ok && !correct(e, "idk", out) && !correct(e, "idc", out);
        for (const char *p = "hllo"; *p; p++)
            step(e, &token, *p, &op);
        INPUT batch[2 * (RESULT_CAP + TOKEN_CAP + 2)];
        ok = ok && step(e, &token, ' ', &op) && op.erase == 3 && !strcmp(op.insert, "ello") &&
             compose(&op, batch) == 16;
        ok = ok && step(e, &token, '\b', &op) && op.erase == 5 && !strcmp(op.insert, "llo");
        free(e);
        return ok ? 0 : 3;
    }
    HANDLE lock = CreateMutexW(NULL, FALSE, L"EDCAutocorrectSingleton");
    if (!lock || GetLastError() == ERROR_ALREADY_EXISTS) {
        warn(L"EDC Autocorrect may already be running. Exit the older copy from the tray before "
             L"starting this version.");
        if (lock)
            CloseHandle(lock);
        return 1;
    }
    int status = 1;
    if (!initConfig()) {
        warn(L"Use a writable folder and check settings.txt and custom.txt for invalid lines. Use "
             L"plain English text.");
        goto done;
    }
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = handler;
    wc.hInstance = inst;
    wc.lpszClassName = L"EDCChatTray";
    taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    if (!RegisterClassW(&wc))
        goto done;
    window = CreateWindowW(wc.lpszClassName, TITLE, 0, 0, 0, 0, 0, NULL, NULL, inst, NULL);
    if (!window)
        goto done;
    hotkey = RegisterHotKey(window, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'P');
    if (!tray(NIM_ADD)) {
        warn(L"Could not create the tray icon. Please restart the app.");
        goto done;
    }
    if (!hotkey)
        warn(L"Ctrl+Alt+P is busy. Use the tray icon to pause or resume.");
    kb = SetWindowsHookExW(WH_KEYBOARD_LL, keyboardProc, inst, 0);
    mouse = SetWindowsHookExW(WH_MOUSE_LL, mouseProc, inst, 0);
    if (!kb || !mouse) {
        warn(L"Windows could not activate autocorrect. Please restart the app.");
        goto done;
    }
    MSG m;
    BOOL result;
    while ((result = GetMessageW(&m, NULL, 0, 0)) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    status = result < 0;
done:
    if (mouse)
        UnhookWindowsHookEx(mouse);
    if (kb)
        UnhookWindowsHookEx(kb);
    if (hotkey)
        UnregisterHotKey(window, 1);
    if (icon.hWnd)
        Shell_NotifyIconW(NIM_DELETE, &icon);
    if (window && IsWindow(window))
        DestroyWindow(window);
    free(engine);
    CloseHandle(lock);
    return status;
}
