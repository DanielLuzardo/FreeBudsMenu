-(void)addControls:(NSMenu *)menu {
    controls=[NSMutableArray array];
    NSArray *tap=@[@1,@"Play or Pause",@2,@"Next Track",@7,@"Previous Track",@0,@"Voice Assistant",@255,@"Disable"];
    NSArray *groups=@[
        @[@"Sound",@(EQ),@2,@[@1,@"Default",@2,@"Bass Boost",@3,@"Treble Boost",@9,@"Voice Boost"]],
        @[@"Low Latency",@(Lag),@2,@[@1,@"On",@0,@"Off"]],
        @[@"Double Tap · Left",@(DoubleTap),@1,tap],
        @[@"Double Tap · Right",@(DoubleTap),@2,tap],
        @[@"Double Tap · Calls",@(DoubleTap),@4,@[@0,@"Answer",@255,@"Disable"]],
        @[@"Triple Tap · Left",@(TripleTap),@1,tap],
        @[@"Triple Tap · Right",@(TripleTap),@2,tap]];
    NSMenu *gestures=[NSMenu new];
    for(NSArray *g in groups){
        NSMenu *parent=[g[1] intValue]<0x200?gestures:menu;
        NSMenu *options=[NSMenu new];
        options.autoenablesItems=NO;
        [parent addItemWithTitle:g[0] action:nil keyEquivalent:@""].submenu=options;
        NSArray *items=g[3];
        for(int i=0;i<items.count;i+=2){
            NSMenuItem *item=[options addItemWithTitle:items[i+1] action:@selector(selectSetting:) keyEquivalent:@""];
            item.target=self;
            item.enabled=NO;
            item.representedObject=@[g[1],g[2],items[i]];
            [controls addObject:item];
        }
    }
    [menu addItemWithTitle:@"Gestures" action:nil keyEquivalent:@""].submenu=gestures;
    [menu addItem:NSMenuItem.separatorItem];
}
-(void)resetControls {
    for(NSMenuItem *item in controls){ item.enabled=NO; item.state=NSControlStateValueOff; }
}
-(void)receiveSettings:(int)cmd fields:(NSDictionary *)data {
    for(NSMenuItem *item in controls){
        NSArray *entry=item.representedObject;
        if([entry[0] intValue]!=cmd) continue;
        NSData *current=data[entry[1]];
        if(current.length!=1) continue;
        uint8_t v=[entry[2] unsignedCharValue];
        NSData *supported=data[@3];
        item.enabled=cmd>=0x200 || [entry[1] intValue]==4 || !supported.length ||
            memchr(supported.bytes,v,supported.length)!=NULL;
        item.state=*(const uint8_t *)current.bytes==v ? NSControlStateValueOn:NSControlStateValueOff;
    }
}
-(void)sendPacket:(NSData *)data {
    if(!ready || !data) return;
    if([link writeSync:(void *)data.bytes length:(UInt16)data.length]!=0){
        [self disconnect];
        [self show:nil status:@"Bluetooth error · Retrying…"];
    }
}
-(void)readSettings {
    IOBluetoothRFCOMMChannel *channel=link;
    int delay=0;
    for(NSNumber *number in @[@(EQ),@(Lag),@(DoubleTap),@(TripleTap)]){
        int cmd=number.intValue;
        delay+=180;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,delay*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            if(self->link==channel && self->ready) [self sendPacket:packet(cmd,request(cmd))];
        });
    }
}
-(void)selectSetting:(NSMenuItem *)item {
    if(!ready || !item.enabled || item.state==NSControlStateValueOn) return;
    NSArray *entry=item.representedObject;
    int cmd=[entry[0] intValue];
    for(NSMenuItem *choice in item.menu.itemArray){ choice.enabled=NO; choice.state=NSControlStateValueOff; }
    IOBluetoothRFCOMMChannel *channel=link;
    [self sendPacket:change(cmd,[entry[1] intValue],[entry[2] intValue])];
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,NSEC_PER_SEC),dispatch_get_main_queue(),^{
        if(self->link==channel && self->ready) [self sendPacket:packet(cmd,request(cmd))];
    });
}
