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
static float model(V p,bool c){
    if(c){
        // Rounded clamshell with recessed lid seam and USB port.
        V q=simd_max(simd_abs(p)-V{12,2,0},V{});
        float d=(simd_length(q/V{28,27,18})-1)*18;
        d+=.48f*sat(1-fabsf(p.y-8)*1.6f);
        return max(d,-box(p-V{0,-29,0}, V{6,2,2},1.95));
    }
    V s=p-V{-6,-5,0};
    float stem=box(s, V{6.8f,31,6.6f},6.5);
    V h=p-V{3,19,0};
    h.xy=rot(h.xy,.20);
    float head=oval(h, V{17,15,13.8});
    return blend(stem,head,5);
}
static V shade(V p,V n,V eye,bool c){
    V r=2*simd_dot(n,eye)*n-eye;
    V light=simd_normalize(V{-.55,.85,.58});
    float diffuse=simd_dot(n,light);
    float base=.79+.145*diffuse+.065*n.y;
    float rim=powf(1-sat(simd_dot(n,eye)),3);
    V color=V{.961,.981,1}*base+V{.045,.055,.07}*rim;
    float spec=.38*powf(sat(simd_dot(r,light)),14)
        +.28*expf(-100*(r.x-.78f)*(r.x-.78f))*sat(r.z*3)
        +.15*expf(-90*(r.y+.65f)*(r.y+.65f));
    color+=spec;
    color-=.20f*rim;
    if(c){
        if(fabsf(p.y-8)<.45f) color*=.46f;
        if(p.y< -27 && fabsf(p.x)<5.9 && fabsf(p.z)<1.9) color*=.18f;
        if(p.z>17 && simd_length(p.xy-P{0,-5})<1.38) color=V{.19,.82,.46};
        if(p.z< -17 && fabsf(p.x)<16 && fabsf(p.y-7)<2) color*=.64f;
    }else{
        V h=p-V{3,19,0};
        h.xy=rot(h.xy,.20);
        bool grille=h.x>10 && simd_length((h.yz-P{0,2})/P{8,5.6})<1;
        bool vent=h.z>9 && simd_length(P{max(0.f,fabsf(h.x+3)-3),h.y-5})<1.65;
        bool mic=h.z< -9 && simd_length(h.xy-P{-6,0})<1.45;
        if(grille || vent || mic) color=V{.09,.11,.14}+spec*.24f+.055f*sinf(h.y*5)*cosf(h.z*5);
        if(p.y< -34.8) color*=.65f;
        if(p.y< -35.6 && fabsf(p.x+6)<2) color*=.16f;
        if(p.y< -26 && p.z>5 && fabsf(p.x+6)<1 && p.y> -29) color*=.2f;
    }
    return color;
}
static V transform(V p,bool c,float a){
    if(!c) p.xy=rot(p.xy,-.17);
    p.yz=rot(p.yz,-.18);
    p.xz=rot(p.xz,a);
    return p;
}
static constexpr int W=576,H=176;
static void render(unsigned char *pixels,float angle){
    for(int j=0;j<H;j++) for(int i=0;i<192;i++){
        float x=(i+.5f)*.5f-48,y=44-(j+.5f)*.5f;
        for(int k=0;k<2;k++){
            bool c=k;
            float a=angle+(c?.28f:-.68f);
            V eye=transform(V{0,0,1},c,a);
            V sum={};
            int hits=0;
            for(int sample=0;sample<4;sample++){
            V p=transform(V{x+(sample%2?.125f:-.125f),y+(sample<2?.125f:-.125f),48},c,a);
            bool hit=false;
            for(int step=0;step<80;step++){
                float d=model(p,c);
                if(d<.015f){hit=true;break;}
                p-=eye*(d*.85f);
                if(simd_dot(eye,p)< -47)break;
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
            V rgb=sum*.25f;
            auto out=pixels+4*(j*W+i+k*384);
            for(int b=0;b<3;b++)out[b]=roundf(255*sat(rgb[b]));
            out[3]=roundf(255*hits*.25f);
            if(!c)memcpy(pixels+4*(j*W+383-i),out,4);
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
