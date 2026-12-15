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
    fill(box(100, 100, 824, 824, 185), 0x0c2846);
    [NSGraphicsContext restoreGraphicsState];
    gradient(box(100, 100, 824, 824, 185), 0x146786, 0x091d40);
    gradient(box(110, 110, 804, 804, 176), 0x113a60, 0x061a34);
    fill(box(222, 225, 580, 554, 125), 0x05213f);
    gradient(box(222, 256, 580, 534, 125), 0xf6fffd, 0x4cb5bb);
    gradient(box(234, 310, 556, 480, 112), 0xffffff, 0xbefff3);
    NSBezierPath *tick = [NSBezierPath bezierPath];
    [tick moveToPoint:NSMakePoint(362, 548)];
    [tick lineToPoint:NSMakePoint(470, 448)];
    [tick lineToPoint:NSMakePoint(665, 650)];
    tick.lineCapStyle = NSLineCapStyleRound;
    tick.lineJoinStyle = NSLineJoinStyleRound;
    tick.lineWidth = 90;
    [rgb(0x067475) setStroke];
    [tick stroke];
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
            render(n, [NSString stringWithFormat:@"AKS.iconset/icon_%dx%d.png", n, n]);
            render(2 * n, [NSString stringWithFormat:@"AKS.iconset/icon_%dx%d@2x.png", n, n]);
        }
    }
    return 0;
}
