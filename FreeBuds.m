#import <malloc/malloc.h>
#import <Cocoa/Cocoa.h>
#import <IOBluetooth/IOBluetooth.h>

#import <ServiceManagement/ServiceManagement.h>
#import "Controls.h"
static NSArray *levels(const uint8_t *p, NSUInteger n) {
    NSData *value=fields(p,n)[@2];
    if(value.length!=3 || p[4]!=1 || (p[5]!=8 && p[5]!=39)) return nil;
    const uint8_t *v=value.bytes;
    return @[@(v[0]),@(v[1]),@(v[2])];
}
#import "Panel.h"
@interface Monitor : NSObject <NSMenuDelegate, NSApplicationDelegate, IOBluetoothRFCOMMChannelDelegate> {
    NSMutableArray<NSMenuItem *> *controls;
    NSMenuItem *loginItem;
    NSStatusItem *bar;
    BudPanel *panel;
    NSArray *reading;
    NSString *message;
    IOBluetoothRFCOMMChannel *link;
    NSMutableData *buffer;
    NSDate *last;
    BOOL ready;
}
@end
@implementation Monitor
#import "Controls.inc"
-(void)applicationDidFinishLaunching:(NSNotification *)note {
    bar=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    bar.button.image=[NSImage imageWithSystemSymbolName:@"airpods" accessibilityDescription:@"FreeBuds"] ?: [NSImage imageWithSystemSymbolName:@"headphones" accessibilityDescription:@"FreeBuds"];
    bar.button.imagePosition=NSImageOnly;
    bar.button.title=@"";
    NSMenu *menu=[NSMenu new];
    menu.delegate=self;
    bar.menu=menu;
    [menu addItemWithTitle:@"FreeBuds" action:nil keyEquivalent:@""];
    [menu addItem:NSMenuItem.separatorItem];
    [self addControls:menu];
    [menu addItemWithTitle:@"Refresh" action:@selector(refresh) keyEquivalent:@"r"].target=self;
    [menu addItemWithTitle:@"Bluetooth Settings…" action:@selector(settings) keyEquivalent:@""].target=self;
    [menu addItem:NSMenuItem.separatorItem];
    loginItem=[menu addItemWithTitle:@"Launch at Login" action:@selector(toggleLogin:) keyEquivalent:@""];
    loginItem.target=self;
    [menu addItemWithTitle:@"Quit FreeBuds" action:@selector(terminate:) keyEquivalent:@"q"];
    buffer=[NSMutableData data];
    NSTimer *poll=[NSTimer scheduledTimerWithTimeInterval:10 repeats:YES block:^(NSTimer *t){
        if(!self->last || self->last.timeIntervalSinceNow < -29) [self refresh];
    }];
    poll.tolerance=1;
    [self refresh];
}
-(void)toggleLogin:(id)sender {
    SMAppService *service=SMAppService.mainAppService;
    if(service.status==SMAppServiceStatusRequiresApproval){
        [SMAppService openSystemSettingsLoginItems];
        return;
    }
    NSError *error=nil;
    BOOL enabled=service.status==SMAppServiceStatusEnabled;
    BOOL success=enabled ? [service unregisterAndReturnError:&error] : [service registerAndReturnError:&error];
    if(!success){
        NSAlert *alert=[NSAlert new];
        alert.messageText=@"Couldn’t change Launch at Login";
        alert.informativeText=error.localizedDescription ?: @"Check Login Items in System Settings.";
        [alert addButtonWithTitle:@"OK"];
        [alert addButtonWithTitle:@"Open Login Items"];
        if([alert runModal]==NSAlertSecondButtonReturn) [SMAppService openSystemSettingsLoginItems];
    }else if(service.status==SMAppServiceStatusRequiresApproval){
        [SMAppService openSystemSettingsLoginItems];
    }
}
-(void)menuNeedsUpdate:(NSMenu *)menu {
    SMAppServiceStatus status=SMAppService.mainAppService.status;
    loginItem.state=status==SMAppServiceStatusEnabled ? NSControlStateValueOn:NSControlStateValueOff;
    loginItem.title=status==SMAppServiceStatusRequiresApproval ? @"Launch at Login — Approval Required…" : @"Launch at Login";
    if(panel) return;
    panel=[[BudPanel alloc] initWithFrame:NSMakeRect(0,0,300,223)];
    panel.toolTip=@"To refresh the case battery, leave one earbud inside with the lid open.";
    [self updatePanel];
    [menu itemAtIndex:0].view=panel;
    if(!link || ready) [self refresh];
    if(ready) [self readSettings];
}
-(void)menuDidClose:(NSMenu *)menu {
    [panel.timer invalidate];
    [menu itemAtIndex:0].view=nil;
    panel=nil;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        if(!self->panel) malloc_zone_pressure_relief(NULL,0);
    });
}
-(void)settings {
    [NSWorkspace.sharedWorkspace openURL:[NSURL URLWithString:@"x-apple.systempreferences:com.apple.BluetoothSettings"]];
}
-(void)show:(NSArray *)values status:(NSString *)status {
    reading=values;
    message=status;
    [self updatePanel];
}
-(void)updatePanel {
    if(!panel) return;
    panel.status=reading ? [@"Updated at " stringByAppendingString:[NSDateFormatter localizedStringFromDate:last dateStyle:NSDateFormatterNoStyle timeStyle:NSDateFormatterShortStyle]] : message;
    panel.values=reading;
    panel.needsDisplay=YES;
}
-(void)disconnect {
    [link setDelegate:nil];
    [link closeChannel];
    link=nil;
    last=nil;
    [self resetControls];
    ready=NO;
    buffer.length=0;
}
-(void)refresh {
    if(link && (!ready || (last && last.timeIntervalSinceNow < -60))) [self disconnect];
    if(ready){ [self query]; return; }
    for(IOBluetoothDevice *d in IOBluetoothDevice.pairedDevices){
        NSString *name=[d.name.lowercaseString stringByReplacingOccurrencesOfString:@" " withString:@""];
        if(![name containsString:@"freebudsse2"] || !d.isConnected) continue;
        [self show:nil status:@"Reading battery levels…"];
        IOBluetoothRFCOMMChannel *channel=nil;
        IOReturn result=[d openRFCOMMChannelAsync:&channel withChannelID:1 delegate:self];
        if(result) [self show:nil status:@"Couldn’t open the Bluetooth channel"];
        else link=channel;
        return;
    }
    [self show:nil status:@"Connect your FreeBuds to this Mac"];
}
-(void)query {
    static uint8_t q[]={90,0,9,0,1,8,1,0,2,0,3,0,251,185};
    if([link writeAsync:q length:sizeof(q) refcon:NULL]!=0){
        [self disconnect];
        [self show:nil status:@"Read failed · Retrying…"];
    }
}
-(void)rfcommChannelOpenComplete:(IOBluetoothRFCOMMChannel *)c status:(IOReturn)status {
    if(c!=link) return;
    if(status){ [self disconnect]; [self show:nil status:@"Connection failed · Retrying…"]; return; }
    ready=YES;
    [self readSettings];
    last=[NSDate dateWithTimeIntervalSinceNow:-40];
    [self query];
}
-(void)rfcommChannelClosed:(IOBluetoothRFCOMMChannel *)c {
    if(c==link){ link=nil; [self disconnect]; [self show:nil status:@"Disconnected"]; }
}
-(void)rfcommChannelData:(IOBluetoothRFCOMMChannel *)c data:(void *)data length:(size_t)length {
    if(c!=link) return;
    [buffer appendBytes:data length:length];
    while(buffer.length>=3){
        const uint8_t *p=buffer.bytes;
        NSUInteger n=p[1]*256+p[2]+5;
        if(p[0]!=90 || n>4096 || n<8) n=1;
        if(buffer.length<n) break;
        if(n>=8 && (p[4]!=1 || (p[5]!=8 && p[5]!=39))){
            [self receiveSettings:p[4]*256+p[5] fields:fields(p,n)];
        }
        NSArray *a=levels(p,n);
        if(a){
            last=NSDate.date;
            [self show:a status:nil];
        }
        [buffer replaceBytesInRange:NSMakeRange(0,n) withBytes:NULL length:0];
    }
}
@end
int main(int argc,char **argv){
    @autoreleasepool {
        if(argc==2 && !strcmp(argv[1],"--login-status")){
            printf("Launch at Login: %s\n",SMAppService.mainAppService.status==SMAppServiceStatusEnabled?"enabled":"inactive");
            return 0;
        }
        if(argc>1 && !strcmp(argv[1],"--test")){
            uint8_t p[]={90,0,20,0,1,8,1,1,97,2,3,97,97,23,3,3,0,0,0,4,2,20,10,92,135};
            NSArray *a=levels(p,sizeof(p));
            NSLog(@"%@",a);
            if(![packet(0x108,@[@1,@0,@2,@0,@3,@0]) isEqual:
                [NSData dataWithBytes:(uint8_t[]){90,0,9,0,1,8,1,0,2,0,3,0,251,185} length:14]]) return 2;
            for(NSNumber *number in @[@(EQ),@(Lag),@(DoubleTap),@(TripleTap)]){
                int cmd=number.intValue;
                NSData *d=change(cmd,2,1);
                const uint8_t *b=d.bytes;
                if(b[4]*256+b[5]!=(cmd==Lag?cmd:cmd-1) || !fields(b,d.length)[cmd>=0x200?@1:@2]) return 3;
            }
            p[11]++;
            return ![a isEqual:@[@97,@97,@23]] || levels(p,sizeof(p))!=nil;
        }
        NSApplication *app=NSApplication.sharedApplication;
        Monitor *m=[Monitor new];
        app.delegate=m;
        [app run];
        return m?0:1;
    }
}
