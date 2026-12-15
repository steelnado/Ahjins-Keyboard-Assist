#define AKS_FIXTURE 1
// Regression test for permission changes. Neither checks live TCC nor taps input.
#import <Cocoa/Cocoa.h>
#import <Carbon/Carbon.h>
#include <assert.h>
static BOOL trusted, failConnect, listener;
static int checks, attempts;
static void noop(CFMachPortRef port, void *msg, CFIndex size, void *info) {}
static CFMachPortRef createTestPort(CGEventMask mask) {
    assert(mask);
    assert(trusted);
    attempts++;
    listener = NO;
    return failConnect ? NULL : CFMachPortCreate(NULL, noop, NULL, NULL);
}
#define AXIsProcessTrusted() (++checks, trusted)
#define CGEventTapCreate(where,place,options,events,callback,data) createTestPort(events)
#define CGEventTapIsEnabled(port) (listener)
#define CGEventTapEnable(port,value) (listener=(value))
#define main AKSmain
#import "../mac.m"
#undef main

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        permissionItem = [[NSMenuItem alloc] initWithTitle:@"" action:nil keyEquivalent:@""];
        AKSApp *app = [AKSApp new];
        refresh();
        [app monitorAccess];
        NSTimer *monitor = app.accessMonitor;
        [app monitorAccess];
        assert(app.accessMonitor == monitor);
        for (int i=0; i<240; i++)
            [monitor fire];
        assert(checks>=241 && monitor.valid && !tap && !attempts);
        assert(!permissionItem.hidden && [permissionItem.title containsString:@"Accessibility"]);
        trusted=YES;
        failConnect=YES;
        [monitor fire];
        assert(attempts==1 && !tap && !permissionItem.hidden && accessibilityGranted);
        assert([permissionItem.title containsString:@"Retry"]);
        failConnect=NO;
        // Let the production timer fire automatically. No menu action or restart.
        NSDate *end=[NSDate dateWithTimeIntervalSinceNow:3];
        while(!tap && end.timeIntervalSinceNow>0)
            [NSRunLoop.mainRunLoop runMode:NSDefaultRunLoopMode beforeDate:end];
        assert(listenerReady() && permissionItem.hidden && attempts==2);
        for(int i=0;i<10;++i)[monitor fire];
        assert(attempts==2);
        paused=YES;
        draft.pending=1;
        heldReturn=YES;
        trusted=NO;
        [monitor fire];
        assert(!tap && !source && !draft.pending && !heldReturn && paused);
        assert(!permissionItem.hidden && !accessibilityGranted);
        trusted=YES;
        [monitor fire];
        assert(listenerReady() && permissionItem.hidden && paused && attempts==3);
        listener=NO;
        onInput(NULL,kCGEventTapDisabledByTimeout,NULL,NULL);
        [monitor fire];
        assert(listenerReady() && attempts==4);
        CFMachPortInvalidate(tap);
        [monitor fire];
        assert(listenerReady() && attempts==5);
        [app applicationWillTerminate:[NSNotification notificationWithName:NSApplicationWillTerminateNotification object:NSApp]];
        assert(!monitor.valid && !tap && !source);
        puts("PASS: late permission, retry, automatic connection, revoke, regrant, pause, tap timeout, invalid port, shutdown");
    }
    return 0;
}
