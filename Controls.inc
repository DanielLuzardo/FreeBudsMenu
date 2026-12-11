-(void)addControls:(NSMenu *)menu {
    controls=[NSMutableArray array];
    NSArray *tap=@[@1,@"Reproducir o pausar",@2,@"Siguiente pista",@7,@"Pista anterior",@0,@"Asistente",@255,@"Desactivar"];
    NSArray *groups=@[
        @[@"Sonido",@(EQ),@2,@[@1,@"Predeterminado",@2,@"Realzar graves",@3,@"Realzar agudos",@9,@"Realzar voces"]],
        @[@"Baja latencia",@(Lag),@2,@[@1,@"Activada",@0,@"Desactivada"]],
        @[@"Doble toque · Izquierdo",@(DoubleTap),@1,tap],
        @[@"Doble toque · Derecho",@(DoubleTap),@2,tap],
        @[@"Doble toque · Llamadas",@(DoubleTap),@4,@[@0,@"Responder",@255,@"Desactivar"]],
        @[@"Triple toque · Izquierdo",@(TripleTap),@1,tap],
        @[@"Triple toque · Derecho",@(TripleTap),@2,tap]];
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
    [menu addItemWithTitle:@"Gestos" action:nil keyEquivalent:@""].submenu=gestures;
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
        [self show:nil status:@"Error de Bluetooth · Reintentando…"];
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
