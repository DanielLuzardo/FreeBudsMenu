// SE 2 SPP protocol. See README for the device profile and command references.
static uint16_t checksum(const uint8_t *p, NSUInteger n) {
    uint16_t crc=0;
    for(NSUInteger i=0;i<n;i++){
        crc^=p[i]<<8;
        for(int j=0;j<8;j++) crc=(crc<<1)^((crc&0x8000)?0x1021:0);
    }
    return crc;
}
static NSData *packet(unsigned cmd, NSArray *payload){
    uint8_t raw[64]={90,0,3+payload.count,0,cmd>>8,cmd};
    if(payload.count>56) return nil;
    NSUInteger n=6;
    for(NSNumber *b in payload) raw[n++]=b.unsignedCharValue;
    uint16_t crc=checksum(raw,n);
    raw[n]=crc>>8;
    raw[n+1]=crc;
    return [NSData dataWithBytes:raw length:n+2];
}
static NSDictionary *fields(const uint8_t *p,NSUInteger n){
    if(n<8 || p[0]!=90 || p[1]*256+p[2]+5!=n || p[3] ||
       checksum(p,n-2)!=p[n-2]*256+p[n-1]) return nil;
    NSMutableDictionary *result=[NSMutableDictionary dictionary];
    for(NSUInteger i=6;i<n-2;){
        if(i+2>n-2 || i+2+p[i+1]>n-2) return nil;
        result[@(p[i])]=[NSData dataWithBytes:p+i+2 length:p[i+1]];
        i+=2+p[i+1];
    }
    return result;
}
enum { EQ=0x2b4a, Lag=0x2b6c, DoubleTap=0x120, TripleTap=0x126 };
static NSArray *request(int cmd){
    switch(cmd){
        case EQ:return @[@1,@0,@2,@0,@3,@0,@4,@0,@5,@0,@6,@0,@7,@0,@8,@0];
        case Lag:return @[@2,@0];
        default:return @[@1,@0,@2,@0];
    }
}
static NSData *change(int cmd,int tag,int value){
    return packet(cmd==Lag?cmd:cmd-1,@[@(cmd==EQ||cmd==Lag?1:tag),@1,@(value)]);
}
