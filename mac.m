#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#import <ServiceManagement/ServiceManagement.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "engine.h"

static Engine *engine;
static Token token;
static char settings[PATH_MAX], fixes[PATH_MAX];
typedef char PathChar;
static int seed(const char *path, const char *text) {
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
        return errno == EEXIST;
    size_t n = strlen(text);
    ssize_t written = write(fd, text, n);
    int rc = close(fd);
    return !rc && written == (ssize_t)n;
}
#include "draft.h"
#ifndef AKS_FIXTURE
#include "ai-test.h"
#endif
static char modesFile[PATH_MAX], sentenceFile[PATH_MAX];
static NSMenu *writingMenu;
static NSMenuItem *writingItem;
static pid_t draftPID;
static BOOL heldReturn;
static BOOL loadModes(void) {
    return seed(modesFile, defaultModes) && readStyles(fopen(modesFile, "rb")) &&
           seed(sentenceFile, defaultSentences) && readSentences(fopen(sentenceFile, "rb"));
}
static uint64_t msClock(void) {
    return (uint64_t)(NSProcessInfo.processInfo.systemUptime * 1000.0);
}
static pid_t frontPID(void) {
    return NSWorkspace.sharedWorkspace.frontmostApplication.processIdentifier;
}
static BOOL canEdit(pid_t pid) {
    if (pid <= 0 || frontPID() != pid || IsSecureEventInputEnabled())
        return NO;
    NSString *name = NSWorkspace.sharedWorkspace.frontmostApplication.bundleIdentifier.lowercaseString;
    if (!name)
        return NO;
    for (NSString *s in @[
             @"terminal", @"iterm", @"wezterm", @"alacritty", @"kitty", @"ghostty", @"1password",
             @"bitwarden", @"keychainaccess"
         ])
        if ([name containsString:s])
            return NO;
    return YES;
}
// Guard the send with the focused accessibility element when macOS exposes it.
// Never fetch the field's content or read the system clipboard.
static id inputElement(pid_t pid) {
    AXUIElementRef app = AXUIElementCreateApplication(pid);
    if (!app)
        return nil;
    AXUIElementSetMessagingTimeout(app, 0.075);
    CFTypeRef el = NULL;
    AXUIElementCopyAttributeValue(app, kAXFocusedUIElementAttribute, &el);
    CFRelease(app);
    return CFBridgingRelease(el);
}
static BOOL protectedElement(id element) {
    if (!element)
        return NO;
    AXUIElementRef el = (__bridge AXUIElementRef)element;
    AXUIElementSetMessagingTimeout(el, 0.075);
    CFTypeRef type = NULL;
    AXUIElementCopyAttributeValue(el, kAXSubroleAttribute, &type);
    NSString *subrole = CFBridgingRelease(type);
    return [subrole isEqualToString:@"AXSecureTextField"];
}

static BOOL useDirectory(NSURL *directory) {
    NSFileManager *fm = NSFileManager.defaultManager;
    if (![fm createDirectoryAtURL:directory withIntermediateDirectories:YES attributes:nil error:nil])
        return NO;
    NSURL *s = [directory URLByAppendingPathComponent:@"settings.txt"];
    NSURL *f = [directory URLByAppendingPathComponent:@"custom.txt"];
    if (![s getFileSystemRepresentation:settings maxLength:sizeof(settings)] ||
        ![f getFileSystemRepresentation:fixes maxLength:sizeof(fixes)])
        return NO;
    NSURL *m = [directory URLByAppendingPathComponent:@"modes.txt"];
    if (![m getFileSystemRepresentation:modesFile maxLength:sizeof(modesFile)])
        return NO;
    if (![[directory URLByAppendingPathComponent:@"sentences.txt"]
          getFileSystemRepresentation:sentenceFile maxLength:sizeof(sentenceFile)])return NO;
    return initConfig() && loadModes();
}

static const int64_t marker = 0x45444332;
static CFMachPortRef tap;
static CFRunLoopSourceRef source;
static BOOL paused, compatibility;
static NSMenuItem *compatItem;
static CGEventTimestamp previous;
static pid_t activePid;
static NSStatusItem *statusItem;
static NSMenuItem *pauseItem, *permissionItem, *loginItem;
static BOOL accessibilityGranted;
static BOOL listenerReady(void) {
    return tap && source && CFMachPortIsValid(tap) && CFRunLoopSourceIsValid(source) &&
           CGEventTapIsEnabled(tap);
}
static void refresh(void) {
    BOOL ready = accessibilityGranted && listenerReady();
    statusItem.button.title = (!ready ? @"AKA !" : paused ? @"AKA Ⅱ" : @"AKA");
    statusItem.button.toolTip =
        (!accessibilityGranted ? @"AKA needs Accessibility access"
         : !ready              ? @"Accessibility enabled. Reconnecting the keyboard listener…"
         : paused              ? @"Autocorrect paused"
                               : @"AKA · Ahjin’s Keyboard Assist");
    if (ready && !paused && writing) {
        int state = draftStatus();
        statusItem.button.title = draft.blocked                              ? @"AKA · Esc"
                                  : draft.pending                            ? @"AKA · Queued"
                                  : state == AI_WAIT                         ? @"AKA · AI"
                                  : state == AI_READY                        ? @"AKA · Ready"
                                  : state == AI_REFUSED || state == AI_ERROR ? @"AKA · Held"
                                                                             : @"AKA ✦";
        statusItem.button.toolTip =
            draft.blocked         ? @"Reset with Escape and start in an empty box."
            : draft.pending       ? @"Sending when the AI is ready. Escape cancels."
            : state == AI_WAIT    ? @"Rewriting on this Mac. Press Enter once to queue sending."
            : state == AI_READY   ? @"Press Enter to send the rewrite."
            : state == AI_REFUSED ? @"No reliable rewrite. Edit the draft or try a different style."
            : state == AI_ERROR   ? @"AI model unavailable. Check the app resources."
                                  : @"Local AI · Enter to rewrite and send";
    }
    if (writingItem)
        writingItem.title = [NSString stringWithFormat:@"Writing Mode · %s", styleName(writing)];
    permissionItem.title = accessibilityGranted ? @"Retry Keyboard Listener" : @"Enable Accessibility…";
    permissionItem.hidden = ready;
    compatItem.state = compatibility ? NSControlStateValueOn : NSControlStateValueOff;
    pauseItem.enabled = ready;
    pauseItem.title = paused ? @"Resume Autocorrect" : @"Pause Autocorrect";
}
static void toggle(void) {
    discardDraft();
    paused = !paused;
    warmAI(!paused && writing);
    refresh();
}

// Set the real physical key as well as Unicode. AppKit and Chromium use both
// representations. The mapping follows the active keyboard layout.
typedef struct {
    CGKeyCode code;
    BOOL shifted, available;
} Stroke;
static Stroke strokes[128];
static char layoutChars[2][128];

static void prepareKeys(void) {
    memset(strokes, 0, sizeof(strokes));
    memset(layoutChars, 0, sizeof(layoutChars));
    TISInputSourceRef current = TISCopyCurrentKeyboardLayoutInputSource();
    CFDataRef data =
        current ? TISGetInputSourceProperty(current, kTISPropertyUnicodeKeyLayoutData) : NULL;
    if (data) {
        const UCKeyboardLayout *map = (const UCKeyboardLayout *)CFDataGetBytePtr(data);
        UInt32 keyboard = LMGetKbdType();
        for (int shift = 0; shift < 2; shift++) {
            for (CGKeyCode code = 0; code <= kVK_ANSI_Grave; code++) {
                UInt32 dead = 0;
                UniChar chars[8];
                UniCharCount n = 0;
                OSStatus err =
                    UCKeyTranslate(map, code, kUCKeyActionDown, shift ? shiftKey >> 8 : 0, keyboard,
                                   kUCKeyTranslateNoDeadKeysMask, &dead, 8, &n, chars);
                if (err || n != 1 || chars[0] < 32 || chars[0] >= 127)
                    continue;
                layoutChars[shift][code] = (char)chars[0];
                if (!strokes[chars[0]].available)
                    strokes[chars[0]] = (Stroke){code, shift, YES};
            }
        }
    }
    if (current)
        CFRelease(current);
    static const CGKeyCode letters[] = {
        kVK_ANSI_A, kVK_ANSI_B, kVK_ANSI_C, kVK_ANSI_D, kVK_ANSI_E, kVK_ANSI_F, kVK_ANSI_G,
        kVK_ANSI_H, kVK_ANSI_I, kVK_ANSI_J, kVK_ANSI_K, kVK_ANSI_L, kVK_ANSI_M, kVK_ANSI_N,
        kVK_ANSI_O, kVK_ANSI_P, kVK_ANSI_Q, kVK_ANSI_R, kVK_ANSI_S, kVK_ANSI_T, kVK_ANSI_U,
        kVK_ANSI_V, kVK_ANSI_W, kVK_ANSI_X, kVK_ANSI_Y, kVK_ANSI_Z};
    for (int j = 0; j < 26; j++) {
        if (!strokes['a' + j].available)
            strokes['a' + j] = (Stroke){letters[j], NO, YES};
        if (!strokes['A' + j].available)
            strokes['A' + j] = (Stroke){letters[j], YES, YES};
    }
    strokes[32] = (Stroke){kVK_Space, NO, YES};
    strokes[127] = (Stroke){kVK_Delete, NO, YES};
    reset(&token);
}

static CGEventRef keyEvent(UniChar ch, BOOL pressed) {
    if (ch > 127)
        return NULL;
    Stroke s = strokes[ch];
    CGEventRef event = CGEventCreateKeyboardEvent(NULL, s.available ? s.code : (CGKeyCode)0, pressed);
    if (event) {
        CGEventSetFlags(event, s.shifted ? kCGEventFlagMaskShift : 0);
        CGEventSetIntegerValueField(event, kCGEventSourceUserData, marker);
        CGEventSetIntegerValueField(event, kCGKeyboardEventAutorepeat, 0);
        // A bare keycode 51 can be ignored by NSTextInputContext. U+007F
        // is the Mac backward-delete character, including in Chromium.
        CGEventKeyboardSetUnicodeString(event, 1, &ch);
    }
    return event;
}

// Generate only the changed suffix. The physical space, punctuation, Tab or
// Return follows these events naturally when the event tap returns it.
typedef void (*Emit)(CGEventTapProxy, CGEventRef);
static BOOL sendEdit(CGEventTapProxy proxy, const Edit *edit, Emit emit) {
    CGEventRef batch[2 * (TOKEN_CAP + RESULT_CAP + 2)];
    size_t count = 0;
    size_t end = edit->erase + strlen(edit->insert);
    for (size_t i = 0; i < end; i++) {
        BOOL del = i < edit->erase;
        for (int down = 1; down >= 0; down--) {
            UniChar ch = del ? 0x7f : (unsigned char)edit->insert[i - edit->erase];
            CGEventRef event = keyEvent(ch, down);
            if (!event) {
                for (size_t j = 0; j < count; j++)
                    CFRelease(batch[j]);
                return NO;
            }
            batch[count++] = event;
        }
    }
    for (size_t i = 0; i < count; i++) {
        emit(proxy, batch[i]);
        CFRelease(batch[i]);
    }
    return YES;
}
static int translateKey(CGEventRef event, CGKeyCode key) {
    switch (key) {
    case kVK_Delete:
        return '\b';
    case kVK_Return:
    case kVK_ANSI_KeypadEnter:
        return '\r';
    case kVK_Tab:
        return '\t';
    case kVK_Space:
        return ' ';
    case kVK_Escape:
    case kVK_ForwardDelete:
    case kVK_LeftArrow:
    case kVK_RightArrow:
    case kVK_UpArrow:
    case kVK_DownArrow:
    case kVK_Home:
    case kVK_End:
    case kVK_PageUp:
    case kVK_PageDown:
        return -1;
    }
    UniChar u[4];
    UniCharCount n = 0;
    CGEventKeyboardGetUnicodeString(event, 4, &n, u);
    if (n == 1 && u[0] >= 32 && u[0] < 127)
        return u[0];
    if ((n == 0 || (n == 1 && !u[0])) && key < 128) {
        CGEventFlags flags = CGEventGetFlags(event);
        char c = layoutChars[!!(flags & kCGEventFlagMaskShift)][key];
        if (letter(c) && (flags & kCGEventFlagMaskAlphaShift))
            c = c == upper(c) ? lower(c) : upper(c);
        return c;
    }
    if (n == 1 && u[0] >= 0xf700 && u[0] <= 0xf8ff)
        return -1;
    return 0;
}
// Some web editors do not receive events posted from inside the tap.
// In compatibility mode, send one marked sequence through the session queue.
// The copied printable separator goes last. Never synthesize Return or Tab.
static void queueKey(CGEventTapProxy proxy, CGEventRef event) {
    (void)proxy;
    CGEventPost(kCGSessionEventTap, event);
}
// One batch selects exactly the typed suffix and replaces it, then presses Return.
// Letters use the active layout. The app never selects an entire document.
typedef void (*DispatchKey)(pid_t, CGEventRef);
static BOOL sendComposition(pid_t pid, const Rewrite *r, DispatchKey send) {
    size_t n = strlen(r->text), size = 2 * (r->advance + r->erase + n + 1);
    CGEventRef *events = calloc(size, sizeof(CGEventRef));
    if (!events)
        return NO;
    BOOL ok = YES;
    for (size_t i = 0; i < size; i++) {
        size_t j = i / 2;
        BOOL down = !(i & 1);
        if (j < r->advance + r->erase || j == r->advance + r->erase + n) {
            BOOL right = j < r->advance;
            j -= right ? 0 : r->advance;
            BOOL left = !right && j < r->erase;
            CGEventRef ev = CGEventCreateKeyboardEvent(NULL,
                                                       right  ? kVK_RightArrow
                                                       : left ? kVK_LeftArrow
                                                              : kVK_Return,
                                                       down);
            if (ev) {
                CGEventSetFlags(ev, right  ? (kCGEventFlagMaskNumericPad | kCGEventFlagMaskSecondaryFn)
                                    : left ? (kCGEventFlagMaskShift | kCGEventFlagMaskNumericPad |
                                              kCGEventFlagMaskSecondaryFn)
                                           : 0);
                CGEventSetIntegerValueField(ev, kCGEventSourceUserData, marker);
                UniChar u = right ? NSRightArrowFunctionKey : left ? NSLeftArrowFunctionKey : '\r';
                CGEventKeyboardSetUnicodeString(ev, 1, &u);
            }
            events[i] = ev;
        } else
            events[i] = keyEvent((unsigned char)r->text[j - r->advance - r->erase], down);
        if (!events[i]) {
            ok = NO;
            break;
        }
    }
    if (ok && send == CGEventPostToPid)
        ok = canEdit(pid);
    if (ok)
        for (size_t i = 0; i < size; i++)
            send(pid, events[i]);
    for (size_t i = 0; i < size; i++)
        if (events[i])
            CFRelease(events[i]);
    free(events);
    return ok;
}
static uint64_t generation;
static void updateIndicator(void) {
    dispatch_async(dispatch_get_main_queue(), ^{
      refresh();
    });
}
static void pollRewrite(pid_t pid, uint64_t ticket, id original) {
    if (ticket != generation || !draft.pending) {
        refresh();
        return;
    }
    uint64_t now = msClock();
    if (!writing || paused || frontPID() != pid || IsSecureEventInputEnabled()) {
        discardDraft();
        refresh();
        return;
    }
    if (waitingForDraft(now)) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 20 * NSEC_PER_MSEC), dispatch_get_main_queue(),
                       ^{
                         pollRewrite(pid, ticket, original);
                       });
        return;
    }
    id current = inputElement(pid);
    BOOL same = canEdit(pid) && !paused && AXIsProcessTrusted() && listenerReady() &&
                !protectedElement(current) &&
                ((!original && !current) || (original && current && [original isEqual:current]));
    CGEventFlags held = CGEventSourceFlagsState(kCGEventSourceStateCombinedSessionState);
    if (held & (kCGEventFlagMaskShift | kCGEventFlagMaskCommand | kCGEventFlagMaskControl |
                kCGEventFlagMaskAlternate))
        same = NO;
    Rewrite r = {0};
    if (finishDraft(msClock(), same, &r)) {
        if (!sendComposition(pid, &r, CGEventPostToPid))
            NSBeep();
    } else if (same)
        NSBeep();
    refresh();
}
static void waitForRewrite(pid_t pid) {
    uint64_t ticket = ++generation;
    updateIndicator();
    dispatch_async(dispatch_get_main_queue(), ^{
      if (ticket != generation || !draft.pending)
          return;
      id original = inputElement(pid);
      if (!canEdit(pid) || protectedElement(original)) {
          discardDraft();
          refresh();
          return;
      }
      submitAI(writing, draft.text);
      uint64_t now = msClock(), target = draft.due;
      uint64_t delay = target > now ? target - now : 0;
      dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (delay + 1) * NSEC_PER_MSEC),
                     dispatch_get_main_queue(), ^{
                       pollRewrite(pid, ticket, original);
                     });
    });
}

static BOOL handleKey(CGEventTapProxy proxy, CGEventRef event, Emit emit) {
    if (CGEventGetIntegerValueField(event, kCGEventSourceUserData) == marker)
        return YES;
    CGKeyCode key = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
    CGEventFlags flags = CGEventGetFlags(event);
    CGEventFlags mods = flags & (kCGEventFlagMaskCommand | kCGEventFlagMaskControl |
                                 kCGEventFlagMaskAlternate | kCGEventFlagMaskShift);
    if (key == kVK_ANSI_P && mods == (kCGEventFlagMaskControl | kCGEventFlagMaskAlternate)) {
        if (!CGEventGetIntegerValueField(event, kCGKeyboardEventAutorepeat))
            toggle();
        return NO;
    }
    if (writing && (key == kVK_Return || key == kVK_ANSI_KeypadEnter) && heldReturn &&
        CGEventGetIntegerValueField(event, kCGKeyboardEventAutorepeat))
        return NO;
    if (paused || !engine)
        return YES;
    if (writing && frontPID() != draftPID) {
        discardDraft();
        draftPID = frontPID();
    }
    if ((mods & ~kCGEventFlagMaskShift) || (mods && (key == kVK_Tab || key == kVK_Delete))) {
        if (writing &&
            (draft.len || draft.blocked || ((mods & kCGEventFlagMaskCommand) && key == kVK_ANSI_V)) &&
            canEdit(draftPID)) {
            blockDraft();
            updateIndicator();
        } else
            discardDraft();
        return YES;
    }
    CGEventTimestamp now = CGEventGetTimestamp(event);
    pid_t pid = (pid_t)CGEventGetIntegerValueField(event, kCGEventTargetUnixProcessID);
    if ((now > previous && now - previous > 10000000000ULL) ||
        (pid > 0 && activePid > 0 && activePid != pid))
        reset(&token);
    if (pid > 0)
        activePid = pid;
    previous = now;
    int c = translateKey(event, key);
    if (writing) {
        if (c == '\r' && mods) {
            if (draft.len)
                blockDraft();
            return YES;
        }
        pid_t front = frontPID();
        if (front != draftPID) {
            discardDraft();
            draftPID = front;
        }
        if (!mods && key == kVK_LeftArrow)
            c = MOVE_LEFT;
        if (!mods && key == kVK_RightArrow)
            c = MOVE_RIGHT;
        if (!mods && key == kVK_ForwardDelete)
            c = DELETE_FORWARD;
        if (c < 0 && key != kVK_Escape) {
            if (draft.len)
                blockDraft();
            return YES;
        }
        if (!draft.len && !draft.blocked && !canEdit(front))
            return YES;
        BOOL pending = draft.pending, blocked = draft.blocked;
        int result = draftKey(key == kVK_Escape ? 27 : c, msClock());
        // Prepare on a pause. Only Enter can create a send ticket.
        if (result == PASS_KEY && draft.len && !draft.blocked) {
            uint64_t ticket = ++generation;
            dispatch_after(
                dispatch_time(DISPATCH_TIME_NOW, 180 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
                  if (ticket == generation && !paused && writing && draft.len && !draft.blocked &&
                      !draft.pending && canEdit(front) && !protectedElement(inputElement(front)))
                      submitAI(writing, draft.text);
                });
        }
        if (result == UNSAFE_DRAFT) {
            NSBeep();
            updateIndicator();
        }
        if (result == SCHEDULE_REWRITE)
            waitForRewrite(front);
        else if ((pending && !draft.pending) || blocked != draft.blocked)
            updateIndicator();
        if (result != PASS_KEY && c == '\r')
            heldReturn = YES;
        return result == PASS_KEY;
    }
    if (c < 0) {
        reset(&token);
        return YES;
    }
    Edit op;
    if (!step(engine, &token, c, &op))
        return YES;
    if (compatibility && emit == CGEventTapPostEvent && op.boundary != '\r' && op.boundary != '\t') {
        CGEventRef separator = op.boundary ? CGEventCreateCopy(event) : NULL;
        if (op.boundary && !separator) {
            reset(&token);
            return YES;
        }
        if (separator) {
            CGEventSetIntegerValueField(separator, kCGEventSourceUserData, marker);
            if (CGEventGetIntegerValueField(separator, kCGEventSourceUserData) != marker) {
                CFRelease(separator);
                reset(&token);
                return YES;
            }
        }
        BOOL done = sendEdit(proxy, &op, queueKey);
        if (separator) {
            if (done)
                queueKey(proxy, separator);
            CFRelease(separator);
        }
        if (!done)
            reset(&token);
        return !done;
    }
    if (!sendEdit(proxy, &op, emit)) {
        reset(&token);
        return YES;
    }
    return op.boundary != 0;
}
static CGEventRef onInput(CGEventTapProxy proxy, CGEventType type, CGEventRef event, void *context) {
    (void)context;
    if (type == kCGEventTapDisabledByTimeout || type == kCGEventTapDisabledByUserInput) {
        discardDraft();
        heldReturn = NO;
        ++generation;
        // The monitor checks trust before reconnecting outside this callback.
        refresh();
        return event;
    }
    if (type == kCGEventKeyUp) {
        if (heldReturn && CGEventGetIntegerValueField(event, kCGEventSourceUserData) != marker) {
            CGKeyCode code = (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode);
            if (code == kVK_Return || code == kVK_ANSI_KeypadEnter) {
                heldReturn = NO;
                return NULL;
            }
        }
        return event;
    }
    if (type != kCGEventKeyDown || IsSecureEventInputEnabled()) {
        discardDraft();
        return event;
    }
    return handleKey(proxy, event, CGEventTapPostEvent) ? event : NULL;
}
static void stopTap(void) {
    if (source) {
        CFRunLoopRemoveSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
        CFRelease(source);
        source = NULL;
    }
    if (tap) {
        CFMachPortInvalidate(tap);
        CFRelease(tap);
        tap = NULL;
    }
    ++generation;
    heldReturn = NO;
    draftPID = 0;
    discardDraft();
}
static BOOL connectListener(void) {
    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventKeyUp) |
                       CGEventMaskBit(kCGEventLeftMouseDown) | CGEventMaskBit(kCGEventRightMouseDown) |
                       CGEventMaskBit(kCGEventOtherMouseDown);
    tap = CGEventTapCreate(kCGSessionEventTap, kCGHeadInsertEventTap, kCGEventTapOptionDefault, mask,
                           onInput, NULL);
    if (!tap)
        return NO;
    source = CFMachPortCreateRunLoopSource(NULL, tap, 0);
    if (!source) {
        stopTap();
        return NO;
    }
    CFRunLoopAddSource(CFRunLoopGetMain(), source, kCFRunLoopCommonModes);
    CGEventTapEnable(tap, true);
    if (listenerReady())
        return YES;
    stopTap();
    return NO;
}
// Main run loop only. Never prompt from polling or reopen Settings automatically.
static BOOL startTap(void) {
    BOOL wasGranted = accessibilityGranted;
    accessibilityGranted = AXIsProcessTrusted();
    if (!accessibilityGranted) {
        if (wasGranted || tap || source) {
            stopTap();
            refresh();
        }
        return NO;
    }
    if (listenerReady())
        return YES;
    if (tap || source)
        stopTap();
    BOOL connected = connectListener();
    refresh();
    return connected;
}
static void alert(NSString *title, NSString *detail) {
    NSAlert *a = [NSAlert new];
    a.messageText = title;
    a.informativeText = detail;
    [NSApp activateIgnoringOtherApps:YES];
    [a runModal];
}
@interface AKSApp : NSObject <NSApplicationDelegate, NSMenuDelegate>
@property(nonatomic, strong) NSURL *directory;
@property(nonatomic, strong) NSTimer *accessMonitor;
@property(nonatomic, weak) NSAlert *permissionAlert;
@end
@implementation AKSApp
- (NSMenuItem *)add:(NSString *)title action:(SEL)action {
    NSMenuItem *item = [statusItem.menu addItemWithTitle:title action:action keyEquivalent:@""];
    item.target = self;
    return item;
}
- (void)checkAccess {
    startTap();
    NSAlert *a = self.permissionAlert;
    if (accessibilityGranted && a && NSApp.modalWindow == a.window)
        [NSApp stopModalWithCode:NSAlertSecondButtonReturn];
}
- (void)monitorAccess {
    if (self.accessMonitor.valid)
        return;
    __weak AKSApp *owner = self;
    self.accessMonitor = [NSTimer timerWithTimeInterval:1.0
                                                repeats:YES
                                                  block:^(NSTimer *timer) {
                                                    (void)timer;
                                                    [owner checkAccess];
                                                  }];
    self.accessMonitor.tolerance = 0.1;
    NSRunLoop *loop = NSRunLoop.mainRunLoop;
    [loop addTimer:self.accessMonitor forMode:NSRunLoopCommonModes];
    [loop addTimer:self.accessMonitor forMode:NSModalPanelRunLoopMode];
    [self checkAccess];
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    NSURL *support = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                          inDomains:NSUserDomainMask]
                         .firstObject;
    self.directory = [support URLByAppendingPathComponent:@"AKA" isDirectory:YES];
    NSFileManager *fm = NSFileManager.defaultManager;
    if (![fm fileExistsAtPath:self.directory.path]) {
        [fm createDirectoryAtURL:self.directory
            withIntermediateDirectories:YES
                             attributes:nil
                                  error:nil];
        NSURL *old = [support URLByAppendingPathComponent:@"AKS" isDirectory:YES];
        if (![fm fileExistsAtPath:old.path])
            old = [support URLByAppendingPathComponent:@"EDC Autocorrect" isDirectory:YES];
        for (NSString *name in @[ @"settings.txt", @"custom.txt", @"modes.txt" ])
            [fm copyItemAtURL:[old URLByAppendingPathComponent:name]
                        toURL:[self.directory URLByAppendingPathComponent:name]
                        error:nil];
    }
    if (!useDirectory(self.directory)) {
        alert(@"Check your AKA settings",
              @"Make sure settings.txt, custom.txt, modes.txt and sentences.txt are readable and "
              @"contain valid rules. The settings folder will open now.");
        [self openFolder:nil];
        [NSApp terminate:nil];
        return;
    }
    NSString *modelPath = [NSBundle.mainBundle pathForResource:@"AKA" ofType:@"gguf"];
    if (!modelPath || !startAI(modelPath.fileSystemRepresentation))
        alert(@"Local AI unavailable",
              @"Check that AKA.gguf is in the app resources. Automatic sending is disabled.");
    prepareKeys();
    [NSDistributedNotificationCenter.defaultCenter
        addObserver:self
           selector:@selector(layoutChanged:)
               name:(__bridge NSString *)kTISNotifySelectedKeyboardInputSourceChanged
             object:nil];
    statusItem = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@"AKA · Ahjin’s Keyboard Assist"];
    NSImage *mark = [NSApp.applicationIconImage copy];
    mark.size = NSMakeSize(20,20);
    statusItem.button.image = mark;
    statusItem.button.imagePosition = NSImageLeft;
    statusItem.menu = menu;
    menu.delegate = self;
    menu.autoenablesItems = NO;
    [NSTimer scheduledTimerWithTimeInterval:30
                                    repeats:YES
                                      block:^(NSTimer *timer) {
                                        (void)timer;
                                        if (!draft.pending && draft.changed && msClock() > draft.changed + 180000)
                                            blockDraft();
                                      }];
    [NSTimer scheduledTimerWithTimeInterval:0.15
                                    repeats:YES
                                      block:^(NSTimer *timer) {
                                        (void)timer;
                                        static int previousState;
                                        int current = draftStatus();
                                        if (current != previousState) {
                                            previousState = current;
                                            refresh();
                                        }
                                      }];
    [self add:@"AKA · Ahjin’s Keyboard Assist 6.0" action:NULL].enabled = NO;
    compatibility = [NSUserDefaults.standardUserDefaults boolForKey:@"UseSessionQueue"];
    permissionItem = [self add:@"Enable Accessibility…" action:@selector(grant:)];
    pauseItem = [self add:@"Pause Autocorrect" action:@selector(togglePause:)];
    writingItem = [self add:@"Writing Mode" action:NULL];
    writingMenu = [[NSMenu alloc] initWithTitle:@"Writing Mode"];
    writingItem.submenu = writingMenu;
    writingItem.enabled = YES;
    [self rebuildModes];
    [self add:@"Preview a Rewrite…" action:@selector(previewStyle:)];
    compatItem = [self add:@"Compatibility Mode" action:@selector(changeMode:)];
    [self add:@"Test Typing…" action:@selector(testTyping:)];
    pauseItem.keyEquivalent = @"p";
    pauseItem.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagOption;
    [menu addItem:NSMenuItem.separatorItem];
    [self add:@"Open Settings Folder" action:@selector(openFolder:)];
    [self add:@"Reload Settings and Custom Words" action:@selector(reload:)];
    loginItem = [self add:@"Open at Login" action:@selector(login:)];
    [menu addItem:NSMenuItem.separatorItem];
    [self add:@"Quit AKA · Ahjin’s Keyboard Assist" action:@selector(quit:)];
    [NSWorkspace.sharedWorkspace.notificationCenter
        addObserver:self
           selector:@selector(clear:)
               name:NSWorkspaceDidActivateApplicationNotification
             object:nil];
    refresh();
    [self monitorAccess];
    if (!accessibilityGranted) {
        NSAlert *a = [NSAlert new];
        a.messageText = @"Allow AKA to correct typing";
        a.informativeText =
            @"In Privacy & Security → Accessibility, enable AKA · Ahjin’s Keyboard Assist. Use + to "
            @"add this copy if needed. If the old version is listed, remove it and add "
            @"this version. AKA will connect automatically when access is granted.";
        [a addButtonWithTitle:@"Open Settings"];
        [a addButtonWithTitle:@"Later"];
        [NSApp activateIgnoringOtherApps:YES];
        self.permissionAlert = a;
        NSModalResponse choice = [a runModal];
        self.permissionAlert = nil;
        if (choice == NSAlertFirstButtonReturn)
            [self grant:nil];
    }
}
- (void)menuNeedsUpdate:(NSMenu *)menu {
    [self checkAccess];
    refresh();
    loginItem.state = SMAppService.mainAppService.status == SMAppServiceStatusEnabled
                          ? NSControlStateValueOn
                          : NSControlStateValueOff;
}
- (void)grant:(id)sender {
    if (startTap() || accessibilityGranted)
        return;
    AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)
                                      @{(__bridge NSString *)kAXTrustedCheckOptionPrompt : @YES});
    [NSWorkspace.sharedWorkspace
        openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_"
                                     @"Accessibility"]];
}
- (void)rebuildModes {
    [writingMenu removeAllItems];
    for (int i = 0; i < FIRST_CUSTOM + styles.count; i++) {
        NSMenuItem *item = [writingMenu addItemWithTitle:[NSString stringWithUTF8String:styleName(i)]
                                                  action:@selector(chooseStyle:)
                                           keyEquivalent:@""];
        item.target = self;
        item.tag = i;
        item.state = writing == i ? NSControlStateValueOn : NSControlStateValueOff;
        if (!i || i == PIRATE || i == TEXTING || i == DETECTIVE)
            [writingMenu addItem:NSMenuItem.separatorItem];
    }
    [writingMenu addItem:NSMenuItem.separatorItem];
    NSMenuItem *edit = [writingMenu addItemWithTitle:@"Edit Custom Modes…"
                                              action:@selector(editStyles:)
                                       keyEquivalent:@""];
    edit.target = self;
    [writingMenu addItemWithTitle:@"Edit Saved Sentences…" action:@selector(editSentences:)
                    keyEquivalent:@""].target = self;
    [writingMenu addItemWithTitle:@"Press Enter once · Sends when AI is ready"
                           action:NULL
                    keyEquivalent:@""]
        .enabled = NO;
    refresh();
}
- (void)chooseStyle:(NSMenuItem *)sender {
    writingMode(writing == sender.tag ? 0 : (int)sender.tag);
    [self rebuildModes];
}
- (void)editSentences:(id)sender {
    [NSWorkspace.sharedWorkspace openURL:[self.directory URLByAppendingPathComponent:@"sentences.txt"]];
}
- (void)editStyles:(id)sender {
    [NSWorkspace.sharedWorkspace openURL:[self.directory URLByAppendingPathComponent:@"modes.txt"]];
}
- (void)previewStyle:(id)sender {
    BOOL before = paused;
    paused = YES;
    discardDraft();
    refresh();
    NSAlert *a = [NSAlert new];
    a.messageText = @"Preview a local AI rewrite";
    a.informativeText = @"Runs on this Mac. Check the wording before enabling auto-send.";
    NSView *panel = [[NSView alloc] initWithFrame:NSMakeRect(0, 0, 410, 170)];
    NSTextField *field = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 137, 406, 28)];
    field.stringValue = @"hi how are u";
    NSPopUpButton *popup = [[NSPopUpButton alloc] initWithFrame:NSMakeRect(-2, 96, 298, 32)
                                                      pullsDown:NO];
    for (int i = 1; i < FIRST_CUSTOM + styles.count; i++)
        [popup addItemWithTitle:[NSString stringWithUTF8String:styleName(i)]];
    [popup selectItemAtIndex:(writing ? writing : FORMAL) - 1];
    NSScrollView *scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(0, 0, 406, 86)];
    scroll.hasVerticalScroller = YES;
    scroll.drawsBackground = NO;
    NSTextView *result = [[NSTextView alloc] initWithFrame:NSMakeRect(0, 0, 380, 86)];
    result.editable = NO;
    result.drawsBackground = NO;
    result.verticallyResizable = YES;
    result.selectable = YES;
    result.textColor = NSColor.labelColor;
    scroll.documentView = result;
    result.font = [NSFont systemFontOfSize:15 weight:NSFontWeightMedium];
    [panel addSubview:field];
    [panel addSubview:popup];
    [panel addSubview:scroll];
    void (^render)(void) = ^{
      char out[AKS_OUT];
      NSString *formatted =
          [NSString stringWithUTF8String:previewAI((int)popup.indexOfSelectedItem + 1,
                                                   field.stringValue.UTF8String, out)];
      if (![formatted isEqualToString:result.string])
          result.string = formatted;
    };
    render();
    NSTimer *timer = [NSTimer timerWithTimeInterval:0.15
                                            repeats:YES
                                              block:^(NSTimer *t) {
                                                (void)t;
                                                render();
                                              }];
    [NSRunLoop.mainRunLoop addTimer:timer forMode:NSModalPanelRunLoopMode];
    a.accessoryView = panel;
    a.window.initialFirstResponder = field;
    [a addButtonWithTitle:@"Use Mode & Auto-Send"];
    [a addButtonWithTitle:@"Close"];
    [NSApp activateIgnoringOtherApps:YES];
    NSModalResponse response = [a runModal];
    [timer invalidate];
    invalidateAI();
    paused = before;
    if (response == NSAlertFirstButtonReturn) {
        writingMode((int)popup.indexOfSelectedItem + 1);
        paused = NO;
        [self rebuildModes];
    }
    refresh();
}

- (void)layoutChanged:(id)sender {
    prepareKeys();
    discardDraft();
}
- (void)clear:(id)sender {
    discardDraft();
    refresh();
}
- (void)changeMode:(id)sender {
    reset(&token);
    compatibility = !compatibility;
    [NSUserDefaults.standardUserDefaults setBool:compatibility forKey:@"UseSessionQueue"];
    refresh();
}
- (void)testTyping:(id)sender {
    if (writing) {
        [self previewStyle:sender];
        return;
    }
    if (!startTap()) {
        if (accessibilityGranted)
            alert(@"Accessibility is enabled",
                  @"AKA is reconnecting the keyboard listener automatically.");
        else
            [self grant:nil];
        return;
    }
    if (paused) {
        alert(@"Autocorrect is paused", @"Choose Resume Autocorrect in the AKA menu and try again.");
        return;
    }
    reset(&token);
    NSAlert *a = [NSAlert new];
    a.messageText = @"Test system-wide typing";
    a.informativeText = @"Type ik ix hllo and press Space after each word. With the default rules, "
                        @"you should see idk idc hello. If the result looks wrong, switch "
                        @"Compatibility Mode in the AKA menu and retry.";
    NSTextField *field = [[NSTextField alloc] initWithFrame:NSMakeRect(0, 0, 360, 30)];
    field.font = [NSFont systemFontOfSize:16];
    field.placeholderString = @"Type here";
    a.accessoryView = field;
    [a addButtonWithTitle:@"Done"];
    a.window.initialFirstResponder = field;
    [NSApp activateIgnoringOtherApps:YES];
    [a runModal];
    reset(&token);
}
- (void)togglePause:(id)sender {
    toggle();
}
- (void)openFolder:(id)sender {
    [NSWorkspace.sharedWorkspace openURL:self.directory];
}
- (void)reload:(id)sender {
    writingMode(0);
    if (!initConfig() || !loadModes())
        alert(@"Couldn’t reload AKA",
              @"Check settings.txt, custom.txt, modes.txt and sentences.txt. Correct any invalid entries and reload.");
    else
        [self rebuildModes];
}
- (void)login:(id)sender {
    SMAppService *app = SMAppService.mainAppService;
    NSError *error = nil;
    BOOL ok = app.status == SMAppServiceStatusEnabled ? [app unregisterAndReturnError:&error]
                                                      : [app registerAndReturnError:&error];
    if (!ok)
        alert(@"Couldn’t change Open at Login",
              error.localizedDescription ?: @"Check Login Items in System Settings.");
    else if (app.status == SMAppServiceStatusRequiresApproval)
        [SMAppService openSystemSettingsLoginItems];
}
- (void)quit:(id)sender {
    [NSApp terminate:nil];
}
- (void)applicationWillTerminate:(NSNotification *)note {
    discardDraft();
    [NSDistributedNotificationCenter.defaultCenter removeObserver:self];
    [self.accessMonitor invalidate];
    self.accessMonitor = nil;
    stopTap();
    stopAI();
    free(engine);
    engine = NULL;
}
@end

// Offline tests use synthetic events in memory. No event tap, Accessibility
// prompt or keystrokes sent to other processes.
static char testText[512];
static size_t testLen;
static void collect(CGEventTapProxy proxy, CGEventRef event) {
    (void)proxy;
    if (CGEventGetType(event) != kCGEventKeyDown)
        return;
    int c = translateKey(event, (CGKeyCode)CGEventGetIntegerValueField(event, kCGKeyboardEventKeycode));
    if (c == '\b') {
        if (testLen)
            testLen--;
    } else if (c > 0 && testLen < sizeof(testText) - 1)
        testText[testLen++] = (char)c;
    testText[testLen] = 0;
}
static BOOL sample(const char *input, const char *expected) {
    reset(&token);
    testLen = 0;
    testText[0] = 0;
    for (; *input; input++) {
        UniChar c = *input;
        CGKeyCode key = c == '\b' ? kVK_Delete : strokes[c].code;
        CGEventRef event = CGEventCreateKeyboardEvent(NULL, key, true);
        if (!event)
            return NO;
        CGEventSetFlags(event, 0);
        CGEventKeyboardSetUnicodeString(event, 1, &c);
        if (handleKey(NULL, event, collect))
            collect(NULL, event);
        CFRelease(event);
    }
    return !strcmp(testText, expected);
}
static int selfTest(void) {
    prepareKeys();
    NSURL *d = [[NSURL fileURLWithPath:NSTemporaryDirectory()]
        URLByAppendingPathComponent:NSUUID.UUID.UUIDString];
    BOOL ok = useDirectory(d) && sample("ik ix IK IX i idk idc!", "idk idc IDK IDC i idk idc!") &&
              sample("ik \b hllo, fr frfr ngl lowky ", "ik hello, fr frfr ngl lowkey ") &&
              sample("skibii noap bsti rizz ", "skibidi nocap bestie rizz ");
    for (size_t i = 0; ok && i < COUNT(aliases); i++) {
        char typed[128], wanted[128];
        snprintf(typed, sizeof(typed), "%s ", aliases[i].typed);
        snprintf(wanted, sizeof(wanted), "%s ", aliases[i].term);
        ok = sample(typed, wanted);
    }
    [NSFileManager.defaultManager removeItemAtURL:d error:nil];
    free(engine);
    puts(ok ? "Mac event tests passed" : "Mac event tests failed");
    return ok ? 0 : 1;
}
int main(int argc, char **argv) {
    @autoreleasepool {
#ifndef AKS_FIXTURE
        if (argc == 2 && !strcmp(argv[1], "--ai-test")) {
            NSString *path = [NSBundle.mainBundle pathForResource:@"AKA" ofType:@"gguf"];
            return offlineAIcheck(path.fileSystemRepresentation);
        }
#endif
        if (argc == 2 && !strcmp(argv[1], "--self-test"))
            return selfTest();
        NSApplication *app = NSApplication.sharedApplication;
        __attribute__((objc_precise_lifetime)) AKSApp *delegate = [AKSApp new];
        app.delegate = delegate;
        [app run];
        (void)delegate;
    }
    return 0;
}
