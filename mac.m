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
static BOOL paused;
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
    pauseItem.enabled = ready;
    pauseItem.title = paused ? @"Resume Autocorrect" : @"Pause Autocorrect";
}
static void toggle(void) {
    reset(&token);
    paused = !paused;
    refresh();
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
            CGEventRef event = CGEventCreateKeyboardEvent(NULL, del ? kVK_Delete : kVK_ANSI_A, down);
            if (!event) {
                for (size_t j = 0; j < count; j++)
                    CFRelease(batch[j]);
                return NO;
            }
            CGEventSetFlags(event, 0);
            CGEventSetIntegerValueField(event, kCGEventSourceUserData, marker);
            if (!del) {
                UniChar ch = (unsigned char)edit->insert[i - edit->erase];
                CGEventKeyboardSetUnicodeString(event, 1, &ch);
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
    if (n == 1 && u[0] >= 0xf700 && u[0] <= 0xf8ff)
        return -1;
    return 0;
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
    if (now - previous > 10000000000ULL || activePid != pid)
        reset(&token);
    activePid = pid;
    previous = now;
    int c = translateKey(event, key);
    if (c < 0) {
        reset(&token);
        return YES;
    }
    Edit op;
    if (!step(engine, &token, c, &op))
        return YES;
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
    statusItem = [NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSMenu *menu = [[NSMenu alloc] initWithTitle:@"EDC Autocorrect"];
    statusItem.menu = menu;
    menu.delegate = self;
    menu.autoenablesItems = NO;
    [self add:@"EDC Autocorrect" action:NULL].enabled = NO;
    permissionItem = [self add:@"Enable Accessibility…" action:@selector(grant:)];
    pauseItem = [self add:@"Pause Autocorrect" action:@selector(togglePause:)];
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
                            @"add the app if needed. EDC keeps corrections local and saves no typing "
                            @"history. Use Control–Option–P to pause.";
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
- (void)clear:(id)sender {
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
        CGKeyCode key = c == '\b' ? kVK_Delete : c == ' ' ? kVK_Space : kVK_ANSI_A;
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
