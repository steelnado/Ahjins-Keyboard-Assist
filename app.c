#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <wchar.h>
#include "engine.h"

#define TITLE L"AKA · Ahjin’s Keyboard Assist"
#define WM_TRAY (WM_APP + 51)
#define TAG ((ULONG_PTR)0x45444332)
enum { PAUSE = 1, RELOAD, STARTUP, FOLDER, QUIT, PREVIEW, EDITMODES, SENTENCES, MODE_BASE = 100 };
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
#include "draft.h"
#ifndef AKS_FIXTURE
#include "ai-test.h"
#endif
static HWND originRoot, originField, previewWin, entryBox, chooser, example;
static WCHAR modesFile[4128], sentenceFile[4128];
static int holding;
static BOOL loadModes(void) {
    wcscat(wcscpy(modesFile, folder), L"modes.txt");
    wcscat(wcscpy(sentenceFile, folder), L"sentences.txt");
    return seed(modesFile, defaultModes) && readStyles(_wfopen(modesFile, L"rb")) &&
           seed(sentenceFile, defaultSentences) && readSentences(_wfopen(sentenceFile, L"rb"));
}
static void modeTitle(int id, WCHAR *dst) {
    MultiByteToWideChar(CP_UTF8, 0, styleName(id), -1, dst, 64);
}
static int eligible(HWND f) {
    HWND root = GetAncestor(f, GA_ROOT);
    if (!root || root == window || root == previewWin)
        return 0;
    WCHAR cls[128] = {0};
    GetClassNameW(root, cls, COUNT(cls));
    return _wcsicmp(cls, L"ConsoleWindowClass") && _wcsicmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") &&
           _wcsicmp(cls, L"mintty") && _wcsicmp(cls, L"VirtualConsoleClass");
}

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
        discardDraft();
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
static void physical(INPUT *buf, UINT *n, WORD vk, DWORD flags) {
    INPUT *a = &buf[(*n)++];
    a->type = INPUT_KEYBOARD;
    a->ki.wVk = vk;
    a->ki.dwFlags = flags;
    a->ki.dwExtraInfo = TAG;
}
static int sendComposition(const Rewrite *r) {
    UINT n = 0;
    INPUT *buf = calloc(4 + 2 * (r->advance + r->erase + strlen(r->text)), sizeof(INPUT));
    if (!buf)
        return 0;
    for (unsigned i = 0; i < r->advance; i++) {
        physical(buf, &n, VK_RIGHT, KEYEVENTF_EXTENDEDKEY);
        physical(buf, &n, VK_RIGHT, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP);
    }
    if (r->erase) {
        physical(buf, &n, VK_SHIFT, 0);
        for (unsigned i = 0; i < r->erase; i++) {
            physical(buf, &n, VK_LEFT, KEYEVENTF_EXTENDEDKEY);
            physical(buf, &n, VK_LEFT, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP);
        }
        physical(buf, &n, VK_SHIFT, KEYEVENTF_KEYUP);
    }
    for (const unsigned char *p = (const unsigned char *)r->text; *p; p++)
        pair(buf, &n, 0, *p);
    pair(buf, &n, VK_RETURN, 0);
    UINT sent = GetForegroundWindow() == originRoot
                    ? SendInput(n, buf, sizeof(INPUT))
                    : 0;
    if (sent && r->erase && sent < 2 * (r->advance + r->erase) + 2) {
        INPUT release = {0};
        UINT pos = 0;
        physical(&release, &pos, VK_SHIFT, KEYEVENTF_KEYUP);
        SendInput(1, &release, sizeof(INPUT));
    }
    SecureZeroMemory(buf, n * sizeof(INPUT));
    free(buf);
    return sent == n;
}
static void commitDraft(void) {
    KillTimer(window, 2);
    if (!draft.pending)
        return;
    uint64_t now = GetTickCount64();
    HWND field = NULL;
    HKL lang = NULL;
    int valid = !paused && writing && target(&field, &lang) && field == originField &&
                GetForegroundWindow() == originRoot && eligible(field) && !down(VK_SHIFT) &&
                !down(VK_CONTROL) && !down(VK_MENU) && !down(VK_LWIN) && !down(VK_RWIN);
    if (!valid || !draft.pending) {
        discardDraft();
        return;
    }
    if (draftStatus() == AI_NONE)
        submitAI(writing, draft.text);
    if (waitingForDraft(now)) {
        if (!SetTimer(window, 2, 20, NULL))
            discardDraft();
        return;
    }
    Rewrite r = {0};
    if (finishDraft(now, valid, &r) && GetForegroundWindow() == originRoot) {
        if (!sendComposition(&r))
            MessageBeep(MB_ICONWARNING);
        SecureZeroMemory(&r, sizeof(r));
    } else if (valid)
        MessageBeep(MB_ICONWARNING);
}

static int process(const KBDLLHOOKSTRUCT *k) {
    DWORD vk = k->vkCode;
    if (paused || k->dwExtraInfo == TAG)
        return 0;
    if ((k->flags & LLKHF_INJECTED) || vk > 255) {
        discardDraft();
        return 0;
    }
    if (vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_CAPITAL)
        return 0;
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_LWIN || vk == VK_RWIN ||
        down(VK_CONTROL) || down(VK_MENU) || down(VK_LWIN) || down(VK_RWIN)) {
        if (writing && (draft.len || draft.blocked || (vk == 'V' && down(VK_CONTROL)))) {
            if (target(&focus, &layout) && eligible(focus))
                blockDraft();
            else
                discardDraft();
        } else
            discardDraft();
        return 0;
    }
    if (!target(&focus, &layout)) {
        discardDraft();
        focus = NULL;
        return 0;
    }
    if (previewWin && GetAncestor(focus, GA_ROOT) == previewWin) {
        discardDraft();
        return 0;
    }
    if (writing && vk == VK_RETURN && holding)
        return 1;
    if (writing && !draft.len && !eligible(focus)) {
        discardDraft();
        return 0;
    }
    if (writing && vk == VK_ESCAPE)
        return draftKey(27, GetTickCount64()) == HOLD_KEY;
    if (writing && vk == VK_RETURN && down(VK_SHIFT)) {
        if (draft.len)
            blockDraft();
        return 0;
    }
    if (k->time - last > 10000)
        reset(&token);
    last = k->time;
    int shift = down(VK_SHIFT), c = 0;
    if (writing && !shift && (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_DELETE))
        c = vk == VK_LEFT ? MOVE_LEFT : vk == VK_RIGHT ? MOVE_RIGHT : DELETE_FORWARD;
    else if (vk == VK_BACK || vk == VK_TAB || vk == VK_RETURN || vk == VK_SPACE) {
        if (shift && (vk == VK_BACK || vk == VK_TAB)) {
            if (writing && vk == VK_BACK && draft.len)
                blockDraft();
            else
                discardDraft();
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
            if (writing && (draft.len || draft.blocked))
                blockDraft();
            else
                discardDraft();
            return 0;
        }
        if (n == 1 && chars[0] >= 32 && chars[0] < 127)
            c = chars[0];
    }
    if (writing) {
        int result = draftKey(c, GetTickCount64());
        KillTimer(window, 5);
        if (result == PASS_KEY && draft.len && !draft.blocked)
            SetTimer(window, 5, 180, NULL);
        if (result == UNSAFE_DRAFT)
            MessageBeep(MB_ICONWARNING);
        if (result == SCHEDULE_REWRITE) {
            originRoot = GetForegroundWindow();
            originField = focus;
            if (!SetTimer(window, 2, 10, NULL)) {
                discardDraft();
                MessageBeep(MB_ICONWARNING);
            }
        }
        if (vk == VK_RETURN && result != PASS_KEY)
            holding = 1;
        return result != PASS_KEY;
    }
    Edit op;
    if (!step(engine, &token, c, &op))
        return 0;
    GUITHREADINFO gi = {0};
    gi.cbSize = sizeof(gi);
    if (!GetGUIThreadInfo(0, &gi) || gi.hwndFocus != focus) {
        discardDraft();
        return 0;
    }
    INPUT batch[2 * (RESULT_CAP + TOKEN_CAP + 2)];
    UINT n = compose(&op, batch);
    UINT sent = SendInput(n, batch, sizeof(INPUT));
    if (sent != n) {
        discardDraft();
        return 0;
    }
    return 1;
}
static LRESULT CALLBACK keyboardProc(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION) {
        if (w == WM_KEYUP && holding && ((KBDLLHOOKSTRUCT *)l)->vkCode == VK_RETURN &&
            ((KBDLLHOOKSTRUCT *)l)->dwExtraInfo != TAG) {
            holding = 0;
            return 1;
        }
        if (w == WM_KEYDOWN && process((KBDLLHOOKSTRUCT *)l))
            return 1;
        if (w == WM_SYSKEYDOWN)
            discardDraft();
    }
    return CallNextHookEx(NULL, code, w, l);
}
static LRESULT CALLBACK mouseProc(int code, WPARAM w, LPARAM l) {
    if (code == HC_ACTION &&
        (w == WM_LBUTTONDOWN || w == WM_RBUTTONDOWN || w == WM_MBUTTONDOWN || w == WM_XBUTTONDOWN))
        discardDraft();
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
    wcscpy(icon.szTip, paused          ? L"AKA · Ahjin’s Keyboard Assist | Paused"
                       : engine->slang ? L"AKA · Ahjin’s Keyboard Assist | Chat on"
                                       : L"AKA · Ahjin’s Keyboard Assist | On");
    if (writing && !paused) {
        WCHAR label[64];
        modeTitle(writing, label);
        wcscat(wcscpy(icon.szTip, L"AKA | "), label);
        int state = draftStatus();
        wcscat(icon.szTip, draft.blocked                              ? L" | Esc to reset"
                           : draft.pending                            ? L" | Queued - Esc cancels"
                           : state == AI_WAIT                         ? L" | Rewriting..."
                           : state == AI_READY                        ? L" | Ready - press Enter"
                           : state == AI_REFUSED || state == AI_ERROR ? L" | Held - edit your message"
                                                                      : L" | AI auto-send");
    }
    if (hotkey)
        wcscat(icon.szTip, L" | Ctrl+Alt+P");
    return Shell_NotifyIconW(action, &icon);
}
static void toggle(void) {
    discardDraft();
    paused = !paused;
    warmAI(!paused && writing);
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
static void updateExample(void) {
    if (!entryBox || !chooser || !example)
        return;
    int id = (int)SendMessageW(chooser, CB_GETCURSEL, 0, 0) + 1;
    WCHAR text[AKS_MAX + 1] = {0}, wout[AKS_OUT];
    char ascii[AKS_OUT], out[AKS_OUT];
    GetWindowTextW(entryBox, text, COUNT(text));
    if (WideCharToMultiByte(CP_UTF8, 0, text, -1, ascii, sizeof(ascii), NULL, NULL) &&
        MultiByteToWideChar(CP_UTF8, 0, previewAI(id, ascii, out), -1, wout, COUNT(wout))) {
        WCHAR old[AKS_OUT];
        GetWindowTextW(example, old, COUNT(old));
        if (wcscmp(old, wout))
            SetWindowTextW(example, wout);
    } else
        SetWindowTextW(example, L"No rewrite available. AKA will leave this draft unsent.");
}
static HWND child(HWND h, const WCHAR *type, const WCHAR *label, DWORD style, int x, int y, int w,
                  int height, int id) {
    HWND c = CreateWindowW(type, label, WS_VISIBLE | WS_CHILD | style, x, y, w, height, h,
                           (HMENU)(UINT_PTR)id, GetModuleHandleW(NULL), NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}
static LRESULT CALLBACK previewProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE: {
        child(h, L"STATIC", L"Local AI preview. Check wording before auto-send.", 0, 20, 18, 420, 22,
              0);
        entryBox = child(h, L"EDIT", L"hi how are u", ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP, 20, 48,
                         428, 28, 1);
        SendMessageW(entryBox, EM_SETLIMITTEXT, AKS_MAX, 0);
        chooser =
            child(h, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 20, 90, 290, 320, 2);
        for (int i = 1; i < FIRST_CUSTOM + styles.count; i++) {
            WCHAR title[64];
            modeTitle(i, title);
            SendMessageW(chooser, CB_ADDSTRING, 0, (LPARAM)title);
        }
        SendMessageW(chooser, CB_SETCURSEL, (writing ? writing : FORMAL) - 1, 0);
        example =
            child(h, L"EDIT", L"", ES_READONLY | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER,
                  20, 131, 428, 89, 3);
        child(h, L"BUTTON", L"Use Mode and Auto-Send", WS_TABSTOP, 20, 238, 226, 34, 4);
        child(h, L"BUTTON", L"Close", WS_TABSTOP, 340, 238, 108, 34, 5);
        SetTimer(h, 7, 120, NULL);
        updateExample();
        return 0;
    }
    case WM_TIMER:
        if (w == 7)
            updateExample();
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == 4) {
            writingMode(1 + (int)SendMessageW(chooser, CB_GETCURSEL, 0, 0));
            paused = 0;
            tray(NIM_MODIFY);
            DestroyWindow(h);
            return 0;
        }
        if (LOWORD(w) == 5) {
            DestroyWindow(h);
            return 0;
        }
        if (HIWORD(w) == EN_CHANGE || HIWORD(w) == CBN_SELCHANGE)
            updateExample();
        break;
    case WM_DESTROY:
        previewWin = NULL;
        entryBox = NULL;
        example = NULL;
        chooser = NULL;
        discardDraft();
        return 0;
    }
    return DefWindowProcW(h, msg, w, l);
}
static void preview(void) {
    if (!previewWin) {
        WNDCLASSW wc = {0};
        wc.lpszClassName = L"AKAPreview";
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpfnWndProc = previewProc;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
        RegisterClassW(&wc);
        previewWin = CreateWindowW(wc.lpszClassName, L"AKA - Preview a Rewrite",
                                   WS_CAPTION | WS_SYSMENU | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT,
                                   488, 336, NULL, NULL, wc.hInstance, NULL);
    }
    if (previewWin) {
        SetForegroundWindow(previewWin);
        SetFocus(entryBox);
    }
}

static void menu(void) {
    POINT pt;
    if (!GetCursorPos(&pt))
        return;
    HMENU h = CreatePopupMenu();
    if (!h)
        return;
    AppendMenuW(h, MF_STRING | MF_GRAYED, 0, L"AKA · Ahjin’s Keyboard Assist  6.0");
    HMENU choices = CreatePopupMenu();
    for (int i = 0; i < FIRST_CUSTOM + styles.count; i++) {
        WCHAR title[64];
        modeTitle(i, title);
        AppendMenuW(choices, MF_STRING | (writing == i ? MF_CHECKED : 0), MODE_BASE + i, title);
        if (i == 0 || i == PIRATE || i == TEXTING || i == DETECTIVE)
            AppendMenuW(choices, MF_SEPARATOR, 0, NULL);
    }
    AppendMenuW(choices, MF_SEPARATOR, 0, NULL);
    AppendMenuW(choices, MF_STRING, SENTENCES, L"Edit Saved Sentences...");
    AppendMenuW(choices, MF_STRING, EDITMODES, L"Edit Custom Modes...");
    AppendMenuW(choices, MF_STRING | MF_GRAYED, 0, L"Press Enter once | Sends when AI is ready");
    WCHAR title[64], caption[100];
    modeTitle(writing, title);
    wcscat(wcscpy(caption, L"Writing Mode  |  "), title);
    AppendMenuW(h, MF_POPUP, (UINT_PTR)choices, caption);
    AppendMenuW(h, MF_STRING, PREVIEW, L"Preview a Rewrite...");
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
    discardDraft();
    if (id >= MODE_BASE && id < MODE_BASE + FIRST_CUSTOM + styles.count) {
        writingMode(writing == id - MODE_BASE ? 0 : id - MODE_BASE);
        tray(NIM_MODIFY);
        return;
    }
    switch (id) {
    case PREVIEW:
        preview();
        break;
    case SENTENCES:
        ShellExecuteW(NULL, L"open", sentenceFile, NULL, NULL, SW_SHOWNORMAL);
        break;
    case EDITMODES:
        ShellExecuteW(NULL, L"open", modesFile, NULL, NULL, SW_SHOWNORMAL);
        break;
    case PAUSE:
        toggle();
        break;
    case RELOAD:
        if (previewWin)
            DestroyWindow(previewWin);
        writingMode(0);
        if (!loadConfig() || !loadModes())
            warn(L"Check settings.txt, custom.txt, modes.txt and sentences.txt. Fix any invalid entries and reload.");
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
    case WM_TIMER:
        if (w == 6) {
            static int previousState;
            int current = draft.pending ? -1 : draftStatus();
            if (current != previousState) {
                previousState = current;
                tray(NIM_MODIFY);
            }
        }
        if (w == 5) {
            KillTimer(window, 5);
            HWND field = NULL;
            HKL lang = NULL;
            if (writing && !paused && draft.len && !draft.pending && !draft.blocked &&
                target(&field, &lang) && field == focus && eligible(field) && draft.len)
                submitAI(writing, draft.text);
        }
        if (w == 2)
            commitDraft();
        if (w == 3 && !draft.pending && draft.changed && GetTickCount64() - draft.changed > 180000)
            blockDraft();
        return 0;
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
#ifndef AKS_FIXTURE
    if (!wcscmp(args, L"--ai-test")) {
        WCHAR path[4128];
        char modelpath[16384];
        wcscat(wcscpy(path, folder), L"AKA.gguf");
        if (!WideCharToMultiByte(CP_UTF8, 0, path, -1, modelpath, sizeof modelpath, NULL, NULL))
            return 9;
        return offlineAIcheck(modelpath);
    }
#endif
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
        warn(L"AKA or EDC Autocorrect is already running. Exit the older copy from the tray before "
             L"starting this version.");
        if (lock)
            CloseHandle(lock);
        return 1;
    }
    int status = 1;
    WCHAR path[4128];
    char utf8path[16384];
    wcscat(wcscpy(path, folder), L"AKA.gguf");
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES ||
        !WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8path, sizeof utf8path, NULL, NULL) ||
        !startAI(utf8path))
        warn(L"AI unavailable. Extract the full ZIP, keeping AKA.gguf beside AKA.exe.");
    if (!initConfig() || !loadModes()) {
        warn(L"Use a writable folder and check settings.txt, custom.txt, modes.txt and sentences.txt for invalid "
             L"lines. Use "
             L"plain English text.");
        goto done;
    }
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = handler;
    wc.hInstance = inst;
    wc.lpszClassName = L"AKAChatTray";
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
    SetTimer(window, 3, 30000, NULL);
    SetTimer(window, 6, 180, NULL);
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
    discardDraft();
    stopAI();
    free(engine);
    CloseHandle(lock);
    return status;
}
