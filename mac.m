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
#include "config.h"
static BOOL useDirectory(NSURL *directory) {
    NSFileManager *fm = NSFileManager.defaultManager;
    if (![fm createDirectoryAtURL:directory withIntermediateDirectories:YES attributes:nil error:nil])
        return NO;
    NSURL *s = [directory URLByAppendingPathComponent:@"settings.txt"];
    NSURL *f = [directory URLByAppendingPathComponent:@"custom.txt"];
    if (![s getFileSystemRepresentation:settings maxLength:sizeof(settings)] ||
        ![f getFileSystemRepresentation:fixes maxLength:sizeof(fixes)])
        return NO;
    return initConfig();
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
static void refresh(void) {
    BOOL ready = tap && CGEventTapIsEnabled(tap);
    statusItem.button.title = (!ready ? @"EDC !" : paused ? @"EDC Ⅱ" : @"EDC");
    statusItem.button.toolTip = (!ready   ? @"EDC needs Accessibility access"
                                 : paused ? @"Autocorrect paused"
                                          : @"EDC Autocorrect");
    permissionItem.hidden = ready;
    compatItem.state = compatibility ? NSControlStateValueOn : NSControlStateValueOff;
    pauseItem.enabled = ready;
    pauseItem.title = paused ? @"Resume Autocorrect" : @"Pause Autocorrect";
}
static void toggle(void) {
    reset(&token);
    paused = !paused;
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
    CFDataRef data = current ? TISGetInputSourceProperty(current, kTISPropertyUnicodeKeyLayoutData) : NULL;
    if (data) {
        const UCKeyboardLayout *map = (const UCKeyboardLayout *)CFDataGetBytePtr(data);
        UInt32 keyboard = LMGetKbdType();
        for (int shift = 0; shift < 2; shift++) {
            for (CGKeyCode code = 0; code <= kVK_ANSI_Grave; code++) {
                UInt32 dead = 0;
                UniChar chars[8];
                UniCharCount n = 0;
                OSStatus err = UCKeyTranslate(map, code, kUCKeyActionDown, shift ? shiftKey >> 8 : 0,
                                             keyboard, kUCKeyTranslateNoDeadKeysMask, &dead, 8, &n, chars);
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
    for (int j=0;j<26;j++) {
        if(!strokes['a'+j].available) strokes['a'+j] = (Stroke){letters[j],NO,YES};
        if(!strokes['A'+j].available) strokes['A'+j] = (Stroke){letters[j],YES,YES};
    }
    strokes[32] = (Stroke){kVK_Space,NO,YES};
    strokes[127] = (Stroke){kVK_Delete,NO,YES};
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
                for (size_t j = 0; j < count; j++) CFRelease(batch[j]);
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
    if (paused || !engine)
        return YES;
    if ((mods & ~kCGEventFlagMaskShift) || (mods && (key == kVK_Tab || key == kVK_Delete))) {
        reset(&token);
        return YES;
    }
    CGEventTimestamp now = CGEventGetTimestamp(event);
    pid_t pid = (pid_t)CGEventGetIntegerValueField(event, kCGEventTargetUnixProcessID);
    if ((now > previous && now - previous > 10000000000ULL) || (pid > 0 && activePid > 0 && activePid != pid))
        reset(&token);
    if (pid > 0) activePid = pid;
    previous = now;
    int c = translateKey(event, key);
    if (c < 0) {
        reset(&token);
        return YES;
    }
    Edit op;
    if (!step(engine, &token, c, &op))
        return YES;
    if (compatibility && emit == CGEventTapPostEvent && op.boundary != '\r' && op.boundary != '\t') {
        CGEventRef separator = op.boundary ? CGEventCreateCopy(event) : NULL;
        if (op.boundary && !separator) { reset(&token); return YES; }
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
            if (done) queueKey(proxy, separator);
            CFRelease(separator);
        }
        if (!done) reset(&token);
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
        reset(&token);
        if (type == kCGEventTapDisabledByTimeout && tap)
            CGEventTapEnable(tap, true);
        refresh();
        return event;
    }
    if (type != kCGEventKeyDown || IsSecureEventInputEnabled()) {
        reset(&token);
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
    reset(&token);
}
static BOOL startTap(void) {
    if (!AXIsProcessTrusted())
        return NO;
    if (tap && CGEventTapIsEnabled(tap))
        return YES;
    stopTap();
    CGEventMask mask = CGEventMaskBit(kCGEventKeyDown) | CGEventMaskBit(kCGEventLeftMouseDown) |
                       CGEventMaskBit(kCGEventRightMouseDown) | CGEventMaskBit(kCGEventOtherMouseDown);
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
    refresh();
    return CGEventTapIsEnabled(tap);
}
static void alert(NSString *title, NSString *detail) {
    NSAlert *a = [NSAlert new];
    a.messageText = title;
    a.informativeText = detail;
    [NSApp activateIgnoringOtherApps:YES];
    [a runModal];
}
@interface EDCApp : NSObject <NSApplicationDelegate, NSMenuDelegate>
@property(nonatomic, strong) NSURL *directory;
@property(nonatomic, strong) NSTimer *retry;
@end
@implementation EDCApp
- (NSMenuItem *)add:(NSString *)title action:(SEL)action {
    NSMenuItem *item = [statusItem.menu addItemWithTitle:title action:action keyEquivalent:@""];
    item.target = self;
    return item;
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    NSURL *support = [NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory
                                                          inDomains:NSUserDomainMask]
                         .firstObject;
    self.directory = [support URLByAppendingPathComponent:@"EDC Autocorrect" isDirectory:YES];
    if (!useDirectory(self.directory)) {
        alert(@"Check your EDC settings", @"Make sure settings.txt and custom.txt are readable and "
                                          @"contain valid rules. The settings folder will open now.");
        [self openFolder:nil];
        [NSApp terminate:nil];
        return;
    }
    prepareKeys();
    [NSDistributedNotificationCenter.defaultCenter addObserver:self
                                                     selector:@selector(layoutChanged:)
                                                         name:(__bridge NSString *)kTISNotifySelectedKeyboardInputSourceChanged
                                                       object:nil];
    statusItem = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@"EDC Autocorrect"];
    statusItem.menu = menu;
    menu.delegate = self;
    menu.autoenablesItems = NO;
    [self add:@"EDC Autocorrect 2.1" action:NULL].enabled = NO;
    compatibility = [NSUserDefaults.standardUserDefaults boolForKey:@"UseSessionQueue"];
    permissionItem = [self add:@"Enable Accessibility…" action:@selector(grant:)];
    pauseItem = [self add:@"Pause Autocorrect" action:@selector(togglePause:)];
    compatItem = [self add:@"Compatibility Mode" action:@selector(changeMode:)];
    [self add:@"Test Typing…" action:@selector(testTyping:)];
    pauseItem.keyEquivalent = @"p";
    pauseItem.keyEquivalentModifierMask = NSEventModifierFlagControl | NSEventModifierFlagOption;
    [menu addItem:NSMenuItem.separatorItem];
    [self add:@"Open Settings Folder" action:@selector(openFolder:)];
    [self add:@"Reload Settings and Custom Words" action:@selector(reload:)];
    loginItem = [self add:@"Open at Login" action:@selector(login:)];
    [menu addItem:NSMenuItem.separatorItem];
    [self add:@"Quit EDC Autocorrect" action:@selector(quit:)];
    [NSWorkspace.sharedWorkspace.notificationCenter
        addObserver:self
           selector:@selector(clear:)
               name:NSWorkspaceDidActivateApplicationNotification
             object:nil];
    refresh();
    if (!startTap()) {
        NSAlert *a = [NSAlert new];
        a.messageText = @"Allow EDC to correct typing";
        a.informativeText = @"In Privacy & Security → Accessibility, enable EDC Autocorrect. Use + to "
                            @"add this copy if needed. If the old version is listed, remove it and add "
                            @"this version. Corrections stay local. Control–Option–P pauses EDC.";
        [a addButtonWithTitle:@"Open Settings"];
        [a addButtonWithTitle:@"Later"];
        [NSApp activateIgnoringOtherApps:YES];
        if ([a runModal] == NSAlertFirstButtonReturn)
            [self grant:nil];
    }
}
- (void)menuNeedsUpdate:(NSMenu *)menu {
    refresh();
    loginItem.state = SMAppService.mainAppService.status == SMAppServiceStatusEnabled
                          ? NSControlStateValueOn
                          : NSControlStateValueOff;
}
- (void)grant:(id)sender {
    if (startTap())
        return;
    AXIsProcessTrustedWithOptions((__bridge CFDictionaryRef)
                                      @{(__bridge NSString *)kAXTrustedCheckOptionPrompt : @YES});
    [NSWorkspace.sharedWorkspace
        openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.preference.security?Privacy_"
                                     @"Accessibility"]];
    [self.retry invalidate];
    __block int attempts = 0;
    self.retry = [NSTimer scheduledTimerWithTimeInterval:2
                                                 repeats:YES
                                                   block:^(NSTimer *timer) {
                                                     if (startTap() || ++attempts >= 60) {
                                                         [timer invalidate];
                                                         refresh();
                                                     }
                                                   }];
}
- (void)layoutChanged:(id)sender {
    prepareKeys();
}
- (void)clear:(id)sender {
    reset(&token);
}
- (void)changeMode:(id)sender {
    reset(&token);
    compatibility = !compatibility;
    [NSUserDefaults.standardUserDefaults setBool:compatibility forKey:@"UseSessionQueue"];
    refresh();
}
- (void)testTyping:(id)sender {
    if (!startTap()) {
        [self grant:nil];
        return;
    }
    if (paused) {
        alert(@"Autocorrect is paused", @"Choose Resume Autocorrect in the EDC menu and try again.");
        return;
    }
    reset(&token);
    NSAlert *a = [NSAlert new];
    a.messageText = @"Test system-wide typing";
    a.informativeText = @"Type ik ix hllo and press Space after each word. With the default rules, "
                         @"you should see idk idc hello. If the result looks wrong, switch Compatibility Mode in the EDC menu and retry.";
    NSTextField *field = [[NSTextField alloc] initWithFrame:NSMakeRect(0,0,360,30)];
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
    if (!initConfig())
        alert(@"Couldn’t reload EDC",
              @"Check settings.txt and custom.txt. Your previous rules are still active.");
    else if (!tap)
        [self grant:nil];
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
    [NSDistributedNotificationCenter.defaultCenter removeObserver:self];
    [self.retry invalidate];
    stopTap();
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
        if (argc == 2 && !strcmp(argv[1], "--self-test"))
            return selfTest();
        NSApplication *app = NSApplication.sharedApplication;
        __attribute__((objc_precise_lifetime)) EDCApp *delegate = [EDCApp new];
        app.delegate = delegate;
        [app run];
        (void)delegate;
    }
    return 0;
}
