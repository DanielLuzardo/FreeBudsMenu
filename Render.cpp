// Orthographic turntable renderer. Distances are in menu points.
#include <simd/simd.h>
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <dispatch/dispatch.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
using namespace std;
using V=simd_float3;
using P=simd_float2;
static float sat(float x){return clamp(x,0.f,1.f);}
static float blend(float a,float b,float k){
    float h=sat(.5f+.5f*(b-a)/k);
    return b+(a-b)*h-k*h*(1-h);
}
static P rot(P p,float a){return p*cosf(a)+P{-p.y,p.x}*sinf(a);}
static float box(V p,V r,float k){
    V q=simd_abs(p)-r+k;
    return simd_length(simd_max(q,V{}))+min(simd_reduce_max(q),0.f)-k;
}
static float oval(V p,V r){return (simd_length(p/r)-1)*simd_reduce_min(r);}
static V lidSpace(V p){
    p-=V{0,30,-21};
    p.yz=rot(p.yz,.48f);
    return p;
}
static float model(V p,bool c){
    if(c){
        V q=p;
        q.y=min(0.f,p.y+5);
        q.x=max(0.f,fabsf(p.x)-18);
        float body=(simd_length(q/V{27,27,22})-1)*22;
        body=max(body,p.y-30);
        V well=p-V{0,31,0};
        well.x=fabsf(well.x)-19;
        body=max(body,-oval(well,V{15,15,14}));
        V l=lidSpace(p);
        l.x=max(0.f,fabsf(l.x)-21);
        float cap=oval(l,V{23,22,12});
        cap=max(cap,-oval(l-V{0,0,9},V{21,20,10}));
        return min(body,max(cap,l.z-4));
    }
    V s=p-V{-11,-24,-3};
    float stem=box(s,V{5.8,28,5.8},5.7);
    V h=p;
    h.xy=rot(h.xy,.14);
    float head=oval(h,V{16.6,13.2,13});
    return blend(stem,max(head,h.x-14),5);
}
static bool mark(P xy){
    static const int rows[][7]={
        {17,17,17,31,17,17,17},{17,17,17,17,17,17,14},
        {4,10,17,17,31,17,17},{17,17,17,21,21,21,10},
        {31,16,16,30,16,16,31},{14,4,4,4,4,4,14}
    };
    int x=floorf((xy.x+14)*1.25f),y=floorf((15-xy.y)*1.25f);
    return x>=0 && x<35 && y>=0 && y<7 && x%6<5 && (rows[x/6][y]>>(4-x%6)&1);
}
static V shade(V p,V n,V eye,bool c){
    V r=2*simd_dot(n,eye)*n-eye;
    float diffuse=simd_dot(n,simd_normalize(V{-.45,.85,.7}));
    float base=.89+.118*diffuse+.04*n.y;
    float rim=powf(1-sat(simd_dot(n,eye)),3);
    V color=V{.985,.99,1}*base;
    float spec=.17*powf(sat(simd_dot(r,simd_normalize(V{-.5,.85,.5}))),9)
        +.16*expf(-80*(r.x-.78f)*(r.x-.78f))*sat(r.z*3)
        +.12*expf(-90*(r.y+.65f)*(r.y+.65f));
    color+=spec-.075f*rim;
    if(c){
        if(p.z>20 && mark(p.xy))color*=.84f;
        if(p.z>16 && simd_length(p.xy-P{0,-23})<1.1) color=V{.25,.88,.53};
        if(p.y< -31 && fabsf(p.x)<6 && fabsf(p.z)<2) color*=.45f;
        if(p.z< -10 && p.y>30 && lidSpace(p).z> -2)color*=.90f;
        if(p.y>15 && p.y<29.9 && fabsf(p.z)<14 && fabsf(p.x)<34)color*=.82f;
    }else{
        bool vent=fabsf(p.x-(6.5f-.14f*(p.y-3)*(p.y-3)))<.56f && fabsf(p.y-3)<4 && p.z>7;
        if(vent || (p.x>13.95 && simd_length(p.yz)<5.4) || (p.z< -10 && simd_length(p.xy)<2))
            color=V{.10,.12,.15}+spec;
        if(p.y< -45 && simd_length(P{p.x+11,p.y+49})<2.1 && p.z> -1)
            color=V{.18,.19,.21}+spec+.45f*sat((p.y+49)*.6f);
        if(p.y< -50.7)color*=.78f;
    }
    return color;
}
static V local(V p,int part,float a){
    if(part==2){
        p.xy=rot(p.xy,-.34);
        p.yz=rot(p.yz,.10);
        p.xz=rot(p.xz,a-.10f);
    }else{
        if(part) p.x=-p.x;
        p.xy=rot(p.xy,part?-.18f:-.74f);
        p.xz=rot(p.xz,a+.22f);
    }
    return p;
}
static constexpr int W=360,H=400;
static void render(unsigned char *pixels,float angle){
    for(int k=2;k>=0;k--){
        bool c=k==2;
        P center=c?P{5,-34}:(k?P{8,58}:P{-42,59});
        if(!c) center.x+=(k?1:-1)*10*(1-cosf(angle));
        V eye=local(V{0,0,1},k,angle);
        for(int j=0;j<H;j++)for(int i=0;i<W;i++){
            P pt=P{(i+.5f-W/2)*.45f,(H/2-j-.5f)*.45f}-center;
            if(simd_length(pt)>(c?65:56) || (!c && pt.y>20)) continue;
            V sum={}; int hits=0;
            for(int sample=0;sample<4;sample++){
                V p=local(V{pt.x+(sample%2?.11f:-.11f),pt.y+(sample<2?.11f:-.11f),70},k,angle);
                bool hit=false;
                for(int step=0;step<95;step++){
                    float d=model(p,c);
                    if(d<.015f){hit=true;break;}
                    p-=eye*(d*.85f);
                    if(simd_dot(eye,p)< -68)break;
                }
                if(!hit) continue;
                V n={};
                for(int b=0;b<3;b++){
                    V v={};v[b]=.03f;
                    n[b]=model(p+v,c)-model(p-v,c);
                }
                sum+=simd_clamp(shade(p,simd_normalize(n),eye,c),V{},V{1,1,1});
                hits++;
            }
            if(!hits)continue;
            auto out=pixels+4*(j*W+i);
            for(int b=0;b<3;b++)out[b]=roundf(255*sat(sum[b]*.25f)+out[b]*(1-hits*.25f));
            out[3]=roundf(255*hits*.25f+out[3]*(1-hits*.25f));
        }
    }
}
int main(int argc,char **argv){
    int frames=argc>1?atoi(argv[1]):60;
    __block int failed=0;
    dispatch_apply(frames,dispatch_get_global_queue(0,0),^(size_t index){
        auto pixels=(unsigned char*)calloc(W*H,4);
        float t=float(index)/frames;
        render(pixels,2*M_PI*(t-sinf(t*2*M_PI)/(2*M_PI)));
        auto cs=CGColorSpaceCreateDeviceRGB();
        auto ctx=CGBitmapContextCreate(pixels,W,H,8,W*4,cs,kCGImageAlphaPremultipliedLast);
        auto image=CGBitmapContextCreateImage(ctx);
        char name[64]; snprintf(name,sizeof name,"turn%02zu.png",index);
        auto url=CFURLCreateFromFileSystemRepresentation(NULL,(UInt8*)name,strlen(name),false);
        auto dest=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,NULL);
        CGImageDestinationAddImage(dest,image,NULL);
        if(!CGImageDestinationFinalize(dest)) __sync_fetch_and_add(&failed,1);
        CFRelease(dest); CFRelease(url); CGImageRelease(image); CGContextRelease(ctx);
        CGColorSpaceRelease(cs); free(pixels);
    });
    return failed?1:0;
}
