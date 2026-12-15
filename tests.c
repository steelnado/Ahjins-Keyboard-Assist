#define AKS_FIXTURE 1
#undef NDEBUG
#include <assert.h>
#include <time.h>
#ifdef _WIN32
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
// Exercise key translation and edit delivery using only local, hidden EDIT controls.
// Redirect focus queries, modifier state and SendInput in the test build.
static HWND activeTestField;
static int shouldFail, holdCtrl, holdShift;
static BOOL testGuiInfo(DWORD thread, GUITHREADINFO *info) {
    (void)thread;
    info->hwndFocus = activeTestField;
    return TRUE;
}
static SHORT testAsync(int k) {
    return ((k == VK_CONTROL && holdCtrl) || (k == VK_SHIFT && holdShift)) ? (SHORT)0x8000 : 0;
}
static SHORT testLocks(int k) {
    (void)k;
    return 0;
}
static int sentCount;
static UINT testSend(UINT n, INPUT *events, int size) {
    assert(size == sizeof(INPUT) && n % 2 == 0);
    if (shouldFail)
        return 0;
    if (events[n - 2].ki.wVk == VK_RETURN) {
        UINT i = 0;
        while (i + 1 < n && events[i].ki.wVk == VK_RIGHT) {
            DWORD pos = 0;
            SendMessageW(activeTestField, EM_GETSEL, (WPARAM)&pos, 0);
            assert((int)pos < GetWindowTextLengthW(activeTestField));
            SendMessageW(activeTestField, EM_SETSEL, pos + 1, pos + 1);
            i += 2;
        }
        if (events[i].ki.wVk == VK_SHIFT) {
            UINT left = 0;
            i++;
            while (i < n && events[i].ki.wVk == VK_LEFT) {
                left++;
                i += 2;
            }
            assert(events[i].ki.wVk == VK_SHIFT);
            int size = GetWindowTextLengthW(activeTestField);
            DWORD caret = 0;
            SendMessageW(activeTestField, EM_GETSEL, (WPARAM)&caret, 0);
            assert(size >= (int)left && (int)caret == size);
            SendMessageW(activeTestField, EM_SETSEL, size - left, size);
            i++;
        }
        for (; i < n - 2; i += 2)
            SendMessageW(activeTestField, WM_CHAR, events[i].ki.wScan, 1);
        sentCount++;
        return n;
    }
    for (UINT i = 0; i < n; i += 2) {
        KEYBDINPUT k = events[i].ki;
        SendMessageW(activeTestField, WM_CHAR, k.wVk ? k.wVk : k.wScan, 1);
    }
    return n;
}
#define GetGUIThreadInfo testGuiInfo
#define GetAsyncKeyState testAsync
#define GetKeyState testLocks
#define SendInput testSend
#define GetForegroundWindow() activeTestField
#define wWinMain testAppMain
#include "app.c"
#undef wWinMain
static HWND field;
static void feed_control(int c) {
    SendMessageW(field, WM_CHAR, (WPARAM)c, 1);
}
#else
#include "engine.h"
#endif

static unsigned long long oldEvents, newEvents, fixedCount;
static void expect(Engine *e, const char *s, const char *result) {
    char buf[RESULT_CAP];
    const char *out = correct(e, s, buf) ? buf : s;
    if (strcmp(out, result)) {
        fprintf(stderr, "Expected %s -> %s, got %s\n", s, result, out);
        abort();
    }
}
static void sequence(Engine *e, const char *typed, const char *expected) {
    Token t = {0};
    Edit ed;
    char text[1024] = {0};
#ifdef _WIN32
    SetWindowTextW(field, L"");
#endif
    size_t n = 0;
    for (const char *p = typed; *p; p++) {
        if (step(e, &t, *p, &ed)) {
            assert(n >= ed.erase);
            n -= ed.erase;
            strcpy(text + n, ed.insert);
            n += strlen(ed.insert);
            if (ed.boundary)
                text[n++] = (char)ed.boundary;
#ifdef _WIN32
            INPUT events[2 * (RESULT_CAP + TOKEN_CAP + 2)];
            UINT count = compose(&ed, events);
            assert(count == 2 * (ed.erase + strlen(ed.insert) + (ed.boundary != 0)));
            for (UINT i = 0; i < count; i += 2) {
                KEYBDINPUT k = events[i].ki;
                assert(k.dwExtraInfo == TAG && !(k.dwFlags & KEYEVENTF_KEYUP));
                assert(events[i + 1].ki.dwFlags & KEYEVENTF_KEYUP);
                feed_control(k.wVk ? k.wVk : k.wScan);
            }
#endif
        } else {
            if (*p == '\b') {
                if (n)
                    n--;
            } else
                text[n++] = *p;
#ifdef _WIN32
            feed_control(*p);
#endif
        }
        text[n] = 0;
    }
    if (strcmp(text, expected)) {
        fprintf(stderr, "Sequence '%s': got '%s', expected '%s'\n", typed, text, expected);
        abort();
    }
#ifdef _WIN32
    char actual[1024];
    GetWindowTextA(field, actual, COUNT(actual));
    if (strcmp(actual, expected)) {
        fprintf(stderr, "EDIT control mismatch: '%s' vs '%s'\n", actual, expected);
        abort();
    }
#endif
}
static void checkAll(Engine *e) {
    char buf[RESULT_CAP], key[TOKEN_CAP];
    const char *p = words;
    for (size_t i = 0; i < COUNT(freq); i++) {
        size_t n = 0;
        while (*p) {
            if (!(bit(*p) & e->missing))
                key[n++] = *p;
            p++;
        }
        p++;
        key[n] = 0;
        if (!n || *key == '\'')
            continue;
        Entry *x = lookup(e, key, 0);
        assert(x && x->bestFreq >= freq[i]);
        if (!correct(e, key, buf))
            continue;
        Edit op;
        plan(key, buf, ' ', &op);
        assert(op.erase <= n);
        assert(!strncmp(buf, key, n - op.erase) && !strcmp(buf + n - op.erase, op.insert));
        assert(!correct(e, buf, (char[RESULT_CAP]){0}));
        oldEvents += 2 * (n + strlen(buf) + 1);
        newEvents += 2 * (op.erase + strlen(op.insert) + 1);
        fixedCount++;
    }
    assert(fixedCount > 10000 && newEvents < oldEvents);
    printf("100000 dictionary rows, %llu corrections: %llu full-rewrite vs %llu suffix-only events, "
           "%.1f%% fewer\n",
           fixedCount, oldEvents, newEvents, 100.0 * (1.0 - (double)newEvents / oldEvents));
}
static int runTests(void) {
    Engine *e = build("edc", 5, 1);
    assert(e);
    char list[sizeof(protected_words)];
    strcpy(list, protected_words);
    int total = 0;
    for (char *s = strtok(list, " "); s; s = strtok(NULL, " ")) {
        expect(e, s, s);
        total++;
    }
    for (size_t i = 0; i < COUNT(aliases); i++)
        expect(e, aliases[i].typed, aliases[i].term);
    printf("%d protected terms, %zu shortcuts\n", total, COUNT(aliases));
    checkAll(e);
    expect(e, "i", "i");
    expect(e, "I", "I");
    expect(e, "IDK", "IDK");
    expect(e, "Idk", "Idk");
    expect(e, "IK", "IDK");
    expect(e, "Ik", "Idk");
    expect(e, "iK", "iK");
    expect(e, "Ix", "Idc");
    expect(e, "IX", "IDC");
    expect(e, "w", "we");
    expect(e, "W", "W");
    expect(e, "hllo", "hello");
    expect(e, "on't", "don't");
    expect(e, "hlp", "help");
    sequence(e, "ik ix i IDK IDC idc ikr fr rn idk!", "idk idc i IDK IDC idc ikr fr rn idk!");
    sequence(e, "hllo, IK! IX? bro. lol!", "hello, IDK! IDC? bro. lol!");
    sequence(e, "'ik' lowky noap skibii ggz ", "'idk' lowkey nocap skibidi ggez ");
    sequence(e, "ik \b ix \b ", "ik ix ");
    sequence(e, "hlx\blo hllo.\b!", "hello hllo!");
    sequence(e, "#ik @ix ik@ix.com https://ik.ix/a ik_foo x123ik ik2 foo/ik ",
             "#ik @ix ik@ix.com https://ik.ix/a ik_foo x123ik ik2 foo/ik ");
    sequence(e, "frfr ngl rn gn ty ppl rizz lowkey fr tbh ig afaik imo gg W u r k y ",
             "frfr ngl rn gn ty ppl rizz lowkey fr tbh ig afaik imo gg W u r k y ");
    char longword[121];
    memset(longword, 'a', 116);
    strcpy(longword + 116, "ik ");
    sequence(e, longword, longword);
    Token t = {0};
    Edit ed;
    step(e, &t, 'i', &ed);
    reset(&t);
    step(e, &t, 'k', &ed);
    assert(!step(e, &t, ' ', &ed));
    for (unsigned i = 0; i < 50000; i++) {
        for (const char *s = "ik ix hllo fr "; *s; s++)
            step(e, &t, *s, &ed);
        assert(!t.n && !t.undo);
    }
    assert(custom(e, "ik", "ik"));
    expect(e, "ik", "ik");
    assert(custom(e, "ik", "okay"));
    expect(e, "IK", "OKAY");
    assert(custom(e, "ix", "I agree"));
    sequence(e, "ix!", "I agree!");
    char k[32];
    for (size_t i = 3; i < LIMIT; i++) {
        sprintf(k, "key%zu", i);
        assert(custom(e, k, "fixed"));
    }
    expect(e, "key4095", "fixed");
    assert(!custom(e, "another", "fixed"));
    free(e);
    e = build("e", 5, 1);
    assert(e);
    expect(e, "hllo", "hello");
    expect(e, "ik", "ik");
    free(e);
    e = build("", 5, 1);
    assert(e);
    expect(e, "hllo", "hllo");
    expect(e, "ix", "ix");
    free(e);
    e = build("edc", 100, 0);
    assert(e);
    expect(e, "an", "an");
    free(e);
    puts("All tests passed.");
    return 0;
}

#ifdef _WIN32
static void typeSample(const char *s) {
    static DWORD stamp = 100;
    for (; *s; s++) {
        KBDLLHOOKSTRUCT key = {0};
        holdShift = *s >= 'A' && *s <= 'Z';
        key.vkCode = (DWORD)upper(*s);
        key.scanCode = MapVirtualKeyW(key.vkCode, MAPVK_VK_TO_VSC);
        key.time = ++stamp;
        if (!process(&key))
            SendMessageW(activeTestField, WM_CHAR, *s, 1);
        holdShift = 0;
    }
}
static void verifyField(const char *wanted) {
    char actual[256];
    GetWindowTextA(activeTestField, actual, COUNT(actual));
    if (strcmp(actual, wanted)) {
        fprintf(stderr, "Expected [%s], got [%s]\n", wanted, actual);
        abort();
    }
    SetWindowTextW(activeTestField, L"");
}
static void modeTest(HWND second) {
    FILE *file = tmpfile();
    assert(file);
    fputs(defaultModes, file);
    rewind(file);
    assert(readStyles(file));
    assert(styles.count == 2);
    window = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 10, 10, NULL, NULL,
                             GetModuleHandleW(NULL), NULL);
    assert(window);
    // A genuine user32 timer and a hidden field. All outputs stay inside the test.
    activeTestField = field;
    focus = field;
    writingMode(BARD);
    fixtureWaiting = 1;
    uint64_t start = GetTickCount64();
    typeSample("hi how are u\r");
    holding = 0;
    assert(draft.pending && !sentCount);
    char got[128];
    GetWindowTextA(field, got, 128);
    assert(!strcmp(got, "hi how are u"));
    MSG m;
    while (GetTickCount64() - start < 2500 && !sentCount) {
        if (fixtureWaiting) {
            assert(draft.pending && !sentCount);
            if (GetTickCount64() - start >= 850)
                fixtureWaiting = 0;
        }
        if (PeekMessageW(&m, window, WM_TIMER, WM_TIMER, PM_REMOVE))
            commitDraft();
        Sleep(5);
    }
    uint64_t duration = GetTickCount64() - start;
    commitDraft();
    assert(!draft.pending && sentCount == 1 && duration >= 850 && duration < 2500);
    printf("Windows timed send after %llu ms\n", (unsigned long long)duration);
    verifyField("Good morrow! How dost thou fare?");
    for (int mode = 1; mode < FIRST_CUSTOM + styles.count; mode++) {
        writingMode(mode);
        typeSample("hi how are u\r");
        holding = 0;
        assert(draft.pending);
        draft.due = GetTickCount64();
        commitDraft();
        char wanted[AKS_OUT];
        assert(rewrite(mode, "hi how are u", wanted));
        verifyField(wanted);
    }
    assert(sentCount == FIRST_CUSTOM + styles.count);
    writingMode(FORMAL);
    typeSample("hi how are u");
    draftKey(MOVE_LEFT, GetTickCount64());
    SendMessageW(field, EM_SETSEL, 11, 11);
    typeSample("\r");
    holding = 0;
    draft.due = GetTickCount64();
    commitDraft();
    verifyField("Good day. How are you today?");
    typeSample("I like to play games\r");
    holding = 0;
    draft.due = GetTickCount64();
    commitDraft();
    verifyField("I enjoy playing games.");
    int n = sentCount;
    writingMode(FORMAL);
    typeSample("hi\r");
    holding = 0;
    activeTestField = second;
    draft.due = GetTickCount64();
    commitDraft();
    activeTestField = field;
    verifyField("hi");
    assert(n == sentCount);
    typeSample("hi\r");
    holding = 0;
    typeSample("\x1b");
    commitDraft();
    assert(!draft.pending && sentCount == n);
    verifyField("hi");
    typeSample("hi\r");
    holding = 0;
    typeSample(" there");
    commitDraft();
    verifyField("hi there");
    assert(!draft.pending && sentCount == n);
    writingMode(0);
    DestroyWindow(window);
    window = NULL;
    puts("All styles, cancellation, draft preservation and field switches passed.");
}

static void processTest(void) {
    engine = build("edc", 5, 1);
    assert(engine);
    activeTestField = field;
    typeSample("ik ix IK IX hllo idk idc fr rn ");
    verifyField("idk idc IDK IDC hello idk idc fr rn ");
    typeSample("ik \b ix \b ");
    verifyField("ik ix ");
    typeSample("i");
    verifyField("i");
    HWND second = CreateWindowExW(0, L"EDIT", L"", ES_AUTOHSCROLL | WS_POPUP, 0, 0, 300, 24, NULL, NULL,
                                  GetModuleHandleW(NULL), NULL);
    assert(second);
    activeTestField = second;
    typeSample("k ");
    verifyField("k ");
    typeSample("ik");
    holdCtrl = 1;
    typeSample(" ");
    holdCtrl = 0;
    verifyField("ik ");
    paused = 1;
    typeSample("ik ");
    paused = 0;
    verifyField("ik ");
    shouldFail = 1;
    typeSample("ik ");
    shouldFail = 0;
    verifyField("ik ");
    activeTestField = CreateWindowExW(0, L"EDIT", L"", ES_PASSWORD | WS_POPUP, 0, 0, 300, 24, NULL,
                                      NULL, GetModuleHandleW(NULL), NULL);
    assert(activeTestField);
    typeSample("ik ix ");
    verifyField("ik ix ");
    assert(!token.n);
    DestroyWindow(activeTestField);
    modeTest(second);
    DestroyWindow(second);
    free(engine);
    engine = NULL;
    puts("Win32 translation, field switches, shortcuts, pause, blocked edits and password controls "
         "passed.");
}
static void putFile(const WCHAR *name, const char *s) {
    FILE *f = _wfopen(name, L"wb");
    assert(f);
    fputs(s, f);
    fclose(f);
}
int wmain(void) {
    setbuf(stdout, NULL);
    puts("Running Windows tests");
    assert(paths());
    wcscat(wcscpy(settings, folder), L"test-settings.tmp");
    wcscat(wcscpy(fixes, folder), L"test-custom.tmp");
    assert(GetFileAttributesW(settings) == INVALID_FILE_ATTRIBUTES &&
           GetFileAttributesW(fixes) == INVALID_FILE_ATTRIBUTES);
    assert(initConfig());
    expect(engine, "ik", "idk");
    putFile(settings, "# original-format file\r\nmissing=edc\r\nratio=5\r\n");
    putFile(fixes, "\xef\xbb\xbf# a comment\r\nIK = ik \r\nix=custom text\r\n");
    assert(loadConfig());
    expect(engine, "ik", "ik");
    expect(engine, "ix", "custom text");
    putFile(settings, "ratio=-1\n");
    assert(!loadConfig());
    expect(engine, "ix", "custom text");
    putFile(settings, "missing=edc\nslang=0\n");
    putFile(fixes, "invalid\n");
    assert(!loadConfig());
    putFile(fixes, "");
    assert(loadConfig());
    assert(!engine->slang);
    DeleteFileW(settings);
    DeleteFileW(fixes);
    free(engine);
    engine = NULL;
    field = CreateWindowExW(0, L"EDIT", L"", ES_AUTOHSCROLL | WS_POPUP, 0, 0, 300, 24, NULL, NULL,
                            GetModuleHandleW(NULL), NULL);
    assert(field);
    processTest();
    int status = runTests();
    DestroyWindow(field);
    return status;
}
#else
int main(void) {
    return runTests();
}
#endif
