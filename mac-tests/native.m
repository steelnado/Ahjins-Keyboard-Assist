#define AKS_FIXTURE 1
#define main appmain
#import "../mac.m"
#undef main
static NSTextView *view;
static int sends;
static void localSend(pid_t pid, CGEventRef e) {
    if (CGEventGetType(e) != kCGEventKeyDown)
        return;
    if (CGEventGetIntegerValueField(e, kCGKeyboardEventKeycode) == kVK_Return) {
        sends++;
        return;
    }
    [view keyDown:[NSEvent eventWithCGEvent:e]];
}
static void deliver(CGEventTapProxy p, CGEventRef e) {
    if (CGEventGetType(e) == kCGEventKeyDown) {
        NSEvent *k = [NSEvent eventWithCGEvent:e];
        [view keyDown:k];
    }
}
int main() {
    @autoreleasepool {
        [NSApplication sharedApplication];
        NSWindow *w = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 800, 200)
                                                  styleMask:NSWindowStyleMaskTitled
                                                    backing:NSBackingStoreBuffered
                                                      defer:NO];
        view = [[NSTextView alloc] initWithFrame:w.contentView.bounds];
        [w.contentView addSubview:view];
        [w makeFirstResponder:view];
        [view setAutomaticSpellingCorrectionEnabled:NO];
        [view setAutomaticTextReplacementEnabled:NO];
        prepareKeys();
        engine = build("edc", 5, 1);
        CGKeyCode ks[] = {kVK_ANSI_I, kVK_ANSI_K, kVK_Space,  kVK_ANSI_I, kVK_ANSI_X, kVK_Space,
                          kVK_ANSI_H, kVK_ANSI_L, kVK_ANSI_L, kVK_ANSI_O, kVK_Space};
        for (unsigned i = 0; i < COUNT(ks); i++) {
            CGEventRef e = CGEventCreateKeyboardEvent(NULL, ks[i], true);
            CGEventSetFlags(e, 0);
            UniChar x = "ik ix hllo "[i];
            CGEventKeyboardSetUnicodeString(e, 1, &x);
            if (handleKey(NULL, e, deliver))
                deliver(NULL, e);
            CFRelease(e);
        }
        printf("native test text result [%s]\n", view.string.UTF8String);
        if (![view.string isEqualToString:@"idk idc hello "])
            return 1;
        [view setString:@"hi how are u"];
        [view setSelectedRange:NSMakeRange(view.string.length, 0)];
        writingMode(BARD);
        for (const char *s = "hi how are u"; *s; s++)
            draftKey(*s, msClock());
        uint64_t start = msClock();
        if (draftKey('\r', start) != SCHEDULE_REWRITE)
            return 2;
        fixtureWaiting = 1;
        __block BOOL done = NO;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 850 * NSEC_PER_MSEC),
                       dispatch_get_main_queue(), ^{
                         Rewrite r = {0};
                         if (finishDraft(msClock(), 1, &r) || !draft.pending)
                             abort();
                         fixtureWaiting = 0;
                         if (finishDraft(msClock(), 1, &r))
                             sendComposition(0, &r, localSend);
                         if (finishDraft(msClock(), 1, &r) || draft.pending)
                             abort();
                         done = YES;
                       });
        while (!done && msClock() - start < 2100) {
            [NSRunLoop.mainRunLoop runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.005]];
        }
        printf("Local Mac field after %llu ms [%s], %d Return\n", msClock() - start,
               view.string.UTF8String, sends);
        return sends != 1 || ![view.string isEqualToString:@"Good morrow! How dost thou fare?"];
    }
}
