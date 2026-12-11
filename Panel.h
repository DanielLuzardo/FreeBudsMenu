@interface BudPanel : NSView
@property(copy) NSArray *values;
@property(copy) NSString *status;
@property double start;
@property(strong) NSTimer *timer;
@end

@implementation BudPanel
-(void)viewDidMoveToWindow {
    [super viewDidMoveToWindow];
    [_timer invalidate];
    if(!self.window || NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion) return;
    _start=NSProcessInfo.processInfo.systemUptime;
    __weak BudPanel *panel=self;
    _timer=[NSTimer timerWithTimeInterval:1./60 repeats:YES block:^(NSTimer *t){
        BudPanel *v=panel;
        v.needsDisplay=YES;
        if(!v || NSProcessInfo.processInfo.systemUptime-v.start>1.2) [t invalidate];
    }];
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSEventTrackingRunLoopMode];
}
static void label(NSString *s,double x,double y,NSFont *font,NSColor *color){
    NSDictionary *attrs=@{NSFontAttributeName:font, NSForegroundColorAttributeName:color};
    [s drawAtPoint:NSMakePoint(round(x-[s sizeWithAttributes:attrs].width/2),y) withAttributes:attrs];
}
static NSBezierPath *shape(double x,double y,double w,double h,double r){
    return [NSBezierPath bezierPathWithRoundedRect:NSMakeRect(x,y,w,h) xRadius:r yRadius:r];
}
static void pearl(NSBezierPath *path,double angle){
    NSColor *blue=[NSColor colorWithSRGBRed:.65 green:.72 blue:.81 alpha:1];
    [[[NSGradient alloc] initWithColors:@[blue,NSColor.whiteColor, [NSColor colorWithWhite:.95 alpha:1],blue]] drawInBezierPath:path angle:angle];
    [[blue colorWithAlphaComponent:.6] setStroke];
    path.lineWidth=.6;
    [path stroke];
}
-(void)drawRect:(NSRect)rect {
    NSColor *ink=NSColor.labelColor, *muted=NSColor.secondaryLabelColor;
    label(@"HUAWEI FreeBuds SE 2",150,183,[NSFont boldSystemFontOfSize:15],ink);
    label(_status,150,164,[NSFont systemFontOfSize:11],muted);
    double t=MIN(1,(NSProcessInfo.processInfo.systemUptime-_start)/1.2);
    for(int i=0;i<3;i++){
        double x=54+96*i;
        [[NSColor.shadowColor colorWithAlphaComponent:.10] setFill];
        [[NSBezierPath bezierPathWithOvalInRect:NSMakeRect(x-19,80,38,5)] fill];
        [NSGraphicsContext saveGraphicsState];
        NSAffineTransform *a=[NSAffineTransform transform];
        [a translateXBy:x yBy:90+(i==2?3:9)*pow(sin(M_PI*t),2)];
        if(i<2){
            [a scaleXBy:i?-1:1 yBy:1];
            [a rotateByDegrees:12];
            [a concat];
            pearl(shape(-6,0,13,48,6),0);
            pearl(shape(-10,34,32,28,14),55);
            [[NSColor colorWithWhite:.15 alpha:1] setFill];
            [shape(13,40,8,15,4) fill];
            [shape(-4,53,9,3,1.5) fill];
            [shape(-2,3,5,2,1) fill];
        } else {
            [a concat];
            pearl(shape(-36,1,72,54,23),72);
            [[NSColor colorWithWhite:.3 alpha:.5] setFill];
            [shape(-35,36,70,1,.5) fill];
            label(@"HUAWEI",0,21,[NSFont boldSystemFontOfSize:6],NSColor.darkGrayColor);
        }
        [NSGraphicsContext restoreGraphicsState];
        label(@[@"Izquierdo",@"Derecho",@"Caja"][i],x,59,[NSFont systemFontOfSize:12],muted);
        int n=[_values[i] intValue];
        BOOL valid=n>0 && n<=100;
        label(valid?[NSString stringWithFormat:@"%d%%",n]:@"—",x,34,[NSFont monospacedDigitSystemFontOfSize:18 weight:NSFontWeightSemibold],ink);
        [NSColor.separatorColor setFill];
        [shape(x-29,23,58,5,2.5) fill];
        if(valid){
            [(n<=15?NSColor.systemRedColor:NSColor.systemGreenColor) setFill];
            [shape(x-29,23,MAX(2,58*n/100.),5,2.5) fill];
        }
    }
}
@end
