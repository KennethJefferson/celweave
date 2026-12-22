#include "model.h"
#include <cmath>
#include <numbers>

namespace cw {
void finishScene(Image& im,const Motion& clip,int f) {
    const auto& s=clip.scene;
    if(!s.light && !s.bloom && !s.particles)return;
    double phase=f*2*std::numbers::pi/clip.count;
    double sx=.5+cos(phase)*.4,sy=.4+sin(phase)*.25;
    if(s.light) for(int j=0;j<im.h;j++) for(int i=0;i<im.w;i++) {
        auto& px=im.px[j*im.w+i];
        if(!(px>>24))continue;
        auto t=std::hypot((i+.5)/im.w-sx,(j+.5)/im.h-sy);
        double amount=(.74-t)*s.light*.022;
        auto shade=[&](int bit,double warmth){
            return Pixel(std::clamp(int(((px>>bit)&255)*(1+amount*warmth)),0,255))<<bit;
        };
        px=(px&0xff000000)|shade(16,1)|shade(8,.78)|shade(0,.44);
    }
    for(int i=0;i<s.particles;i++) {
        int y=int(im.h*std::fmod(1.+i*.617-f/double(clip.count),1.));
        int x=int((.5+.43*sin(i*7.12)+.05*sin(phase+3*i))*im.w);
        int a=int(160+94*sin(phase+2*i));
        im.put(x,y,over((Pixel(a)<<24)|0xffcf57,im.get(x,y)));
        if(i%5==0) im.put(x,y+1,over(0x97fff488,im.get(x,y+1)));
    }
    if(s.bloom) {
        Image highlights(im.w,im.h);
        for(size_t i=0;i<im.px.size();i++) {
            auto c=im.px[i];unsigned l=((c>>16)&255)+((c>>8)&255)+(c&255);
            if(l>505) highlights.px[i]=((l-505)*(c>>24)/260)<<24;
        }
        for(int j=0;j<im.h;j++) for(int i=0;i<im.w;i++) {
            int sum=0;
            for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++)sum+=highlights.get(i+x,j+y)>>24;
            if(sum>0) im.put(i,j,over(0xffffe7aa,im.get(i,j),sum*s.bloom/2500));
        }
    }
}
}
