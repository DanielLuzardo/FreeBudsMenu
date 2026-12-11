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
    _start=0;
    if(!self.window || NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion) return;
    _start=NSProcessInfo.processInfo.systemUptime;
    __weak BudPanel *panel=self;
    _timer=[NSTimer timerWithTimeInterval:1./30 repeats:YES block:^(NSTimer *t){
        BudPanel *v=panel;
        v.needsDisplay=YES;
        if(!v || NSProcessInfo.processInfo.systemUptime-v.start>=2.0) [t invalidate];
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
-(void)drawRect:(NSRect)rect {
    NSColor *ink=NSColor.labelColor, *muted=NSColor.secondaryLabelColor;
    label(@"HUAWEI FreeBuds SE 2",150,295,[NSFont boldSystemFontOfSize:15],ink);
    label(_status,150,276,[NSFont systemFontOfSize:11],muted);
    double elapsed=NSProcessInfo.processInfo.systemUptime-_start;
    int index=(_start>0 && elapsed<2.0)?(int)(elapsed*30):0;
    NSString *name=[NSString stringWithFormat:@"turn%02d",index];
    NSURL *url=[NSBundle.mainBundle URLForResource:name withExtension:@"png"];
    NSImage *frame=[[NSImage alloc] initWithContentsOfURL:url];
    [frame drawInRect:NSMakeRect(60,76,180,200)];
    for(int i=0;i<3;i++){
        double x=54+96*i;
        label(@[@"Left",@"Right",@"Case"][i],x,59,[NSFont systemFontOfSize:12],muted);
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
