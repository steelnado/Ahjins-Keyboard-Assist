#define main appmain
#import "../mac.m"
#undef main
static NSTextView *view;
static void deliver(CGEventTapProxy p,CGEventRef e){
    if(CGEventGetType(e)==kCGEventKeyDown) {
NSEvent *k=[NSEvent eventWithCGEvent:e];
[view keyDown:k];
}
}
int main(){@autoreleasepool{
    [NSApplication sharedApplication];
    NSWindow *w=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,800,200) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
    view=[[NSTextView alloc] initWithFrame:w.contentView.bounds];
    [w.contentView addSubview:view]; [w makeFirstResponder:view];[view setAutomaticSpellingCorrectionEnabled:NO]; [view setAutomaticTextReplacementEnabled:NO];
    prepareKeys();engine=build("edc",5,1);
    CGKeyCode ks[]={kVK_ANSI_I,kVK_ANSI_K,kVK_Space,kVK_ANSI_I,kVK_ANSI_X,kVK_Space,kVK_ANSI_H,kVK_ANSI_L,kVK_ANSI_L,kVK_ANSI_O,kVK_Space};
    for(unsigned i=0;i<COUNT(ks);i++){
        CGEventRef e=CGEventCreateKeyboardEvent(NULL,ks[i],true); CGEventSetFlags(e,0);UniChar x="ik ix hllo "[i];CGEventKeyboardSetUnicodeString(e,1,&x);
        if(handleKey(NULL,e,deliver)) deliver(NULL,e);
        CFRelease(e);
    }
    printf("native test text result [%s]\n",view.string.UTF8String);
    return ![view.string isEqualToString:@"idk idc hello "];
}}
