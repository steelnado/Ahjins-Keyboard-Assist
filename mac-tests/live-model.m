#include <node_api.h>
#import <Cocoa/Cocoa.h>
static void deliver(CGEventTapProxy p, CGEventRef e);
static void localPost(CGEventTapLocation loc, CGEventRef e);
#define CGEventTapPostEvent deliver
#define CGEventPost localPost
#define main edcMain
#include "../mac.m"
#undef main
// Only deliver to this test process's own in-memory editor.
static NSResponder *editor;
static NSView *findEditor(NSView *v) {
    if ([NSStringFromClass(v.class) containsString:@"RenderWidgetHostView"])
        return v;
    for (NSView *node in v.subviews) {
        NSView *hit = findEditor(node);
        if (hit)
            return hit;
    }
    return nil;
}
static void deliver(CGEventTapProxy p, CGEventRef e) {
    NSEvent *k = [NSEvent eventWithCGEvent:e];
    if (k.type == NSEventTypeKeyDown)
        [editor keyDown:k];
    else if (k.type == NSEventTypeKeyUp)
        [editor keyUp:k];
}
static void localPost(CGEventTapLocation loc, CGEventRef e) {
    if (CGEventGetIntegerValueField(e, kCGEventSourceUserData) != marker)
        abort();
    if (CGEventGetType(e) == kCGEventKeyDown && !handleKey(NULL, e, deliver))
        abort();
    deliver(NULL, e);
}
static void sendLocal(pid_t pid, CGEventRef event) {
    deliver(NULL, event);
}
static napi_value run(napi_env env, napi_callback_info info) {
    napi_value args[3], result;
    size_t count = 3;
    napi_get_cb_info(env, info, &count, args, NULL, NULL);
    int32_t style = 0;
    napi_get_value_int32(env, args[2], &style);
    if (style == 0) {
        stopAI();
        free(engine);
        engine = NULL;
        napi_get_undefined(env, &result);
        return result;
    }
    void *data = NULL;
    size_t len = 0;
    napi_get_buffer_info(env, args[0], &data, &len);
    if (!data || len != sizeof(void *))
        return NULL;
    NSView *v = (__bridge NSView *)*(void **)data;
    NSView *found = findEditor(v.window.contentView);
    if (found)
        [v.window makeFirstResponder:found];
    editor = v.window.firstResponder;
    if (!editor)
        return NULL;
    char text[200] = {0};
    napi_get_value_string_utf8(env, args[1], text, sizeof(text), &len);
    if (!engine) {
        if (!startAI(getenv("AKS_TEST_MODEL")))
            abort();
        prepareKeys();
        engine = build("edc", 5, 1);
        FILE *f = tmpfile();
        fputs(defaultModes, f);
        rewind(f);
        if (!readStyles(f))
            abort();
    }
    writingMode(style);
    for (size_t j = 0; j < len; j++) {
        UniChar c = text[j] == '\b' ? 127 : text[j];
        if (c == 1) {
            draftKey(MOVE_LEFT, 1000 + j);
            for (int d = 1; d >= 0; --d) {
                CGEventRef left = CGEventCreateKeyboardEvent(NULL, kVK_LeftArrow, d);
                CGEventSetFlags(left, kCGEventFlagMaskNumericPad | kCGEventFlagMaskSecondaryFn);
                UniChar u = NSLeftArrowFunctionKey;
                CGEventKeyboardSetUnicodeString(left, 1, &u);
                deliver(NULL, left);
                CFRelease(left);
            }
            continue;
        }
        for (int d = 1; d >= 0; d--) {
            CGEventRef e = CGEventCreateKeyboardEvent(NULL, strokes[c].code, d);
            CGEventSetFlags(e, strokes[c].shifted ? kCGEventFlagMaskShift : 0);
            CGEventKeyboardSetUnicodeString(e, 1, &c);
            if (d && draftKey(c, 1000 + j) != PASS_KEY)
                abort();
            deliver(NULL, e);
            CFRelease(e);
        }
    }
    submitAI(writing, draft.text);
    uint64_t begin = clockMs();
    while (readAI(writing, draft.text, NULL) == AI_WAIT && clockMs() - begin < 15000)
        usleep(10000);
    if (readAI(writing, draft.text, NULL) != AI_READY) {
        napi_throw_error(env, NULL, "test rewrite held");
        return NULL;
    }
    if (draftKey('\r', 2000) != SCHEDULE_REWRITE)
        abort();
    Rewrite rewriteResult = {0};
    if (finishDraft(2339, 1, &rewriteResult) || !finishDraft(2340, 1, &rewriteResult))
        abort();
    if (!sendComposition(0, &rewriteResult, sendLocal))
        abort();
    napi_create_string_utf8(env, rewriteResult.text, NAPI_AUTO_LENGTH, &result);
    editor = nil;
    return result;
}
static napi_value init(napi_env env, napi_value exports) {
    napi_value fn;
    napi_create_function(env, "run", NAPI_AUTO_LENGTH, run, NULL, &fn);
    return fn;
}
NAPI_MODULE(edctest, init)
