#include "model.h"

namespace cw {
void Project::linkFrames(int layer,int clip,int frame,int dir) {
    auto& track=layers.at(layer).clips.at(clip);
    auto& src=track.at(frame*8+dir);
    if(src.link) { src.link=0; return; }
    src.link=dir+1;
    for(int i=dir;i<int(track.size());i+=8) {
        track[i].art=src.art; track[i].link=src.link;
    }
}
void Project::propagate(int layer,int clip,int frame,int dir) {
    auto& track=layers.at(layer).clips.at(clip);
    auto& src=track.at(frame*8+dir);
    if(src.link) for(auto& c:track) if(c.link==src.link) c.art=src.art;
}
static Pixel blendPixel(Pixel src,Pixel dst,const Effects& fx,int opacity) {
    int a=int(src>>24),b=int(dst>>24);
    if(!a) return dst;
    if(fx.clip) {
        if(!b) return dst;
        opacity=(opacity*b+127)/255;
    }
    Pixel value=src&0xff000000;
    for(int k:{0,8,16}) {
        int s=std::clamp(int((src>>k)&255)+fx.brightness,0,255);
        int d=(dst>>k)&255,v=s;
        switch(fx.blend) {
        case 1:v=(s*d+127)/255;break;
        case 2:v=255-((255-s)*(255-d)+127)/255;break;
        case 3:v=d<128?(2*s*d+127)/255:255-(2*(255-d)*(255-s)+127)/255;break;
        case 4:v=std::min(s+d,255);break;
        }
        value|=Pixel((v*b+s*(255-b)+127)/255)<<k;
    }
    return over(value,dst,opacity);
}
void composite(Image& out,const Image& art,int x,int y,const Layer& l,int opacity) {
    auto& fx=l.fx;
    if(opacity<0) opacity=l.alpha;
    int radius=std::max(fx.glow,fx.outline);
    if(!l.tint && !radius && !fx.shadow && !fx.brightness && !fx.clip && !fx.blend) {
        draw(out,art,x,y,opacity); return;
    }
    // Generate the halo from the original alpha, never from a partially rendered effect.
    for(int j=0;j<out.h;++j) for(int i=0;i<out.w;++i) {
        Pixel& dst=out.px[j*out.w+i];
        auto src=art.get(i-x,j-y);
        if(l.tint && (src>>24)) {
            unsigned lum=(((src>>16)&255)*3+((src>>8)&255)*6+(src&255))/10;
            auto tone=[&](int k) {
                unsigned t=(l.tint>>k)&255;
                return (lum<128?lum*t/128:t+(255-t)*(lum-128)/127)<<k;
            };
            src=(src&0xff000000)|tone(16)|tone(8)|tone(0);
        }
        if(fx.clip && !(dst>>24)) continue;
        if((src>>24)<255) {
            if(fx.shadow) {
                Pixel a=art.get(i-x-fx.shadow,j-y-fx.shadow)>>24;
                if(a) dst=over(((a/2)<<24)|0x090922,dst,opacity);
            }
            if(radius) {
                int alpha=0,edge=0;
                for(int v=-radius;v<=radius;v++) for(int u=-radius;u<=radius;u++) {
                    int dist=std::max(abs(v),abs(u));
                    int a=art.get(i-x+u,j-y+v)>>24;
                    if(dist<=fx.outline) edge=std::max(edge,a);
                    if(dist<=fx.glow) alpha=std::max(alpha,a*(fx.glow+1-dist)/(fx.glow+1));
                }
                if(fx.glow && alpha) dst=over((Pixel(alpha/2)<<24)|0x84fcec,dst,opacity);
                if(fx.outline && edge) dst=over((Pixel(edge)<<24)|0x151123,dst,opacity);
            }
        }
        if(src>>24) dst=blendPixel(src,dst,fx,opacity);
    }
}
}
