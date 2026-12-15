#import <Cocoa/Cocoa.h>

static NSColor *rgb(unsigned c) {
    return [NSColor colorWithSRGBRed:((c >> 16) & 255) / 255.
                               green:((c >> 8) & 255) / 255.
                                blue:(c & 255) / 255.
                               alpha:1];
}
static NSBezierPath *box(CGFloat x, CGFloat y, CGFloat w, CGFloat h, CGFloat r) {
    return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x, y, w, h) xRadius:r yRadius:r];
}
static void fill(NSBezierPath *p, unsigned color) {
    [rgb(color) setFill];
    [p fill];
}
static void gradient(NSBezierPath *p, unsigned a, unsigned b) {
    NSGradient *g = [[NSGradient alloc] initWithStartingColor:rgb(a) endingColor:rgb(b)];
    [g drawInBezierPath:p angle:-75];
}
static void draw(void) {
    [NSGraphicsContext saveGraphicsState];
    NSShadow *s = [NSShadow new];
    s.shadowOffset = NSMakeSize(0, -18);
    s.shadowBlurRadius = 28;
    s.shadowColor = [NSColor colorWithWhite:0 alpha:0.32];
    [s set];
    fill(box(86,86,852,852,202),0x101321);
    [NSGraphicsContext restoreGraphicsState];
    gradient(box(86,86,852,852,202),0x536786,0x0a0d1a);
    gradient(box(98,100,828,828,190),0x242c49,0x101321);
    // The left leg and falling stroke form a keycap A. The lower row
    // follows the same angle, with a split space bar and an accent key.
    NSBezierPath *mark=[NSBezierPath bezierPath];
    CGFloat pts[][2]={{219,317},{428,746},{551,746},{761,317},{625,317},
                      {488,610},{355,317}};
    for(int i=0;i<7;i++){
        NSPoint p=NSMakePoint(pts[i][0],pts[i][1]);
        if(i)[mark lineToPoint:p];else[mark moveToPoint:p];
    }
    [mark closePath];
    gradient(mark,0xd5fff2,0x53e5b9);
    fill(box(431,317,116,68,19),0x91f9d2);
    fill(box(224,216,110,49,15),0x9284ff);
    fill(box(353,216,275,49,15),0xbaaaff);
    fill(box(647,216,110,49,15),0x9284ff);
    NSBezierPath *star=[NSBezierPath bezierPath];
    [star moveToPoint:NSMakePoint(738,835)];
    [star curveToPoint:NSMakePoint(860,711) controlPoint1:NSMakePoint(756,745) controlPoint2:NSMakePoint(775,723)];
    [star curveToPoint:NSMakePoint(738,590) controlPoint1:NSMakePoint(777,697) controlPoint2:NSMakePoint(755,675)];
    [star curveToPoint:NSMakePoint(615,711) controlPoint1:NSMakePoint(722,675) controlPoint2:NSMakePoint(697,696)];
    [star curveToPoint:NSMakePoint(738,835) controlPoint1:NSMakePoint(699,725) controlPoint2:NSMakePoint(719,746)];
    [star closePath];gradient(star,0xf4eaff,0xb09aff);
}
static void render(int pixels, NSString *path) {
    NSBitmapImageRep *im = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:NULL
                                                                   pixelsWide:pixels
                                                                   pixelsHigh:pixels
                                                                bitsPerSample:8
                                                              samplesPerPixel:4
                                                                     hasAlpha:YES
                                                                     isPlanar:NO
                                                               colorSpaceName:NSDeviceRGBColorSpace
                                                                  bytesPerRow:0
                                                                 bitsPerPixel:0];
    [NSGraphicsContext saveGraphicsState];
    NSGraphicsContext.currentContext = [NSGraphicsContext graphicsContextWithBitmapImageRep:im];
    NSAffineTransform *xf = [NSAffineTransform transform];
    [xf scaleBy:pixels / 1024.];
    [xf concat];
    draw();
    [NSGraphicsContext restoreGraphicsState];
    NSData *d = [im representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
    if (![d writeToFile:path atomically:YES])
        exit(1);
}
int main(void) {
    @autoreleasepool {
        for (NSNumber *size in @[ @16, @32, @128, @256, @512 ]) {
            int n = size.intValue;
            render(n, [NSString stringWithFormat:@"AKA.iconset/icon_%dx%d.png", n, n]);
            render(2 * n, [NSString stringWithFormat:@"AKA.iconset/icon_%dx%d@2x.png", n, n]);
        }
    }
    return 0;
}
