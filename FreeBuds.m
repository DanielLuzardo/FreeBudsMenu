#import <malloc/malloc.h>
#import <Cocoa/Cocoa.h>
#import <IOBluetooth/IOBluetooth.h>

static NSArray *levels(const uint8_t *p, NSUInteger n) {
    if(n<8 || p[0]!=90 || p[1]*256+p[2]+5!=n || p[3] || p[4]!=1 || (p[5]!=8 && p[5]!=39)) return nil;
    uint16_t crc=0;
    for(int i=0;i<n-2;i++){
        crc^=p[i]<<8;
        for(int j=0;j<8;j++) crc=(crc<<1)^((crc&0x8000)?0x1021:0);
    }
    if(crc!=p[n-2]*256+p[n-1]) return nil;
    for(int i=6;i+2<=n-2;i+=2+p[i+1]){
        if(i+2+p[i+1]>n-2) break;
        if(p[i]==2 && p[i+1]==3) return @[@(p[i+2]),@(p[i+3]),@(p[i+4])];
    }
    return nil;
}
#import "Panel.h"
@interface Monitor : NSObject <NSMenuDelegate, NSApplicationDelegate, IOBluetoothRFCOMMChannelDelegate> {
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
    [menu addItemWithTitle:@"Actualizar" action:@selector(refresh) keyEquivalent:@"r"].target=self;
    [menu addItemWithTitle:@"Ajustes de Bluetooth…" action:@selector(settings) keyEquivalent:@""].target=self;
    [menu addItemWithTitle:@"Salir" action:@selector(terminate:) keyEquivalent:@"q"];
    buffer=[NSMutableData data];
    NSTimer *poll=[NSTimer scheduledTimerWithTimeInterval:10 repeats:YES block:^(NSTimer *t){
        if(!self->last || self->last.timeIntervalSinceNow < -29) [self refresh];
    }];
    poll.tolerance=1;
    [self refresh];
}
-(void)menuNeedsUpdate:(NSMenu *)menu {
    if(panel) return;
    panel=[[BudPanel alloc] initWithFrame:NSMakeRect(0,0,300,215)];
    panel.toolTip=@"Para actualizar la caja, deja un auricular dentro con la tapa abierta.";
    [self updatePanel];
    [menu itemAtIndex:0].view=panel;
    if(!link || ready) [self refresh];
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
    panel.status=reading ? [@"Lectura a las " stringByAppendingString:[NSDateFormatter localizedStringFromDate:last dateStyle:NSDateFormatterNoStyle timeStyle:NSDateFormatterShortStyle]] : message;
    panel.values=reading;
    panel.needsDisplay=YES;
}
-(void)disconnect {
    [link setDelegate:nil];
    [link closeChannel];
    link=nil;
    last=nil;
    ready=NO;
    buffer.length=0;
}
-(void)refresh {
    if(link && (!ready || (last && last.timeIntervalSinceNow < -60))) [self disconnect];
    if(ready){ [self query]; return; }
    for(IOBluetoothDevice *d in IOBluetoothDevice.pairedDevices){
        NSString *name=[d.name.lowercaseString stringByReplacingOccurrencesOfString:@" " withString:@""];
        if(![name containsString:@"freebudsse2"] || !d.isConnected) continue;
        [self show:nil status:@"Leyendo batería…"];
        IOBluetoothRFCOMMChannel *channel=nil;
        IOReturn result=[d openRFCOMMChannelAsync:&channel withChannelID:1 delegate:self];
        if(result) [self show:nil status:@"No se pudo abrir el canal Bluetooth"];
        else link=channel;
        return;
    }
    [self show:nil status:@"Conecta los FreeBuds al Mac"];
}
-(void)query {
    static uint8_t q[]={90,0,9,0,1,8,1,0,2,0,3,0,251,185};
    if([link writeAsync:q length:sizeof(q) refcon:NULL]!=0){
        [self disconnect];
        [self show:nil status:@"Error de lectura · Reintentando…"];
    }
}
-(void)rfcommChannelOpenComplete:(IOBluetoothRFCOMMChannel *)c status:(IOReturn)status {
    if(c!=link) return;
    if(status){ [self disconnect]; [self show:nil status:@"Sin conexión · Reintentando…"]; return; }
    ready=YES;
    last=[NSDate dateWithTimeIntervalSinceNow:-40];
    [self query];
}
-(void)rfcommChannelClosed:(IOBluetoothRFCOMMChannel *)c {
    if(c==link){ link=nil; [self disconnect]; [self show:nil status:@"Desconectados"]; }
}
-(void)rfcommChannelData:(IOBluetoothRFCOMMChannel *)c data:(void *)data length:(size_t)length {
    if(c!=link) return;
    [buffer appendBytes:data length:length];
    while(buffer.length>=3){
        const uint8_t *p=buffer.bytes;
        NSUInteger n=p[1]*256+p[2]+5;
        if(p[0]!=90 || n>4096 || n<8) n=1;
        if(buffer.length<n) break;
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
        if(argc>1 && !strcmp(argv[1],"--test")){
            uint8_t p[]={90,0,20,0,1,8,1,1,97,2,3,97,97,23,3,3,0,0,0,4,2,20,10,92,135};
            NSArray *a=levels(p,sizeof(p));
            NSLog(@"%@",a);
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
