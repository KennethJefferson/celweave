#include "model.h"
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <cmath>

namespace cw {
using namespace winrt::Windows::Data::Json;
namespace {
int integer(const JsonObject& obj,const wchar_t* key,int fallback,int lo,int hi) {
    auto n=obj.GetNamedNumber(key,double(fallback));
    require(n>=lo && n<=hi && n==std::floor(n),"Extension value is outside its range.");
    return int(n);
}
Name label(const JsonObject& obj,const wchar_t* key) {
    Name s=obj.GetNamedString(key).c_str();
    require(s.size()<=96,"Use extension labels up to 96 characters.");
    return s;
}
}
void applyRecipe(Project& p,const std::string& source) try {
    // Only explicitly supported document operations can be invoked by an extension.
    auto steps=JsonObject::Parse(wide(source.starts_with("\xef\xbb\xbf")?source.substr(3):source)).GetNamedArray(L"steps");
    require(steps.Size()<=512,"Maximum 512 extension steps.");
    auto result=p;
    for(unsigned i=0;i<steps.Size();i++) {
        auto args=steps.GetObjectAt(i);
        Name op=label(args,L"op");
        int clip=integer(args,L"motion",0,0,int(result.motions.size())-1);
        int index=integer(args,L"layer",0,0,int(result.layers.size())-1);
        auto& m=result.motions[clip];
        auto& l=result.layers[index];
        int f=integer(args,L"frame",0,0,m.count-1);
        int d=integer(args,L"direction",0,0,7);
        auto& c=cel(result,index,clip,f,d);
        if(op==L"fps")m.fps=integer(args,L"value",m.fps,1,60);
        else if(op==L"scene") {
            auto& s=m.scene;
            s.light=integer(args,L"light",s.light,0,100);
            s.bloom=integer(args,L"bloom",s.bloom,0,100);
            s.particles=integer(args,L"particles",s.particles,0,200);
            s.panX=integer(args,L"x",s.panX,-2048,2048);
            s.panY=integer(args,L"y",s.panY,-2048,2048);
        } else if(op==L"outfit")result.wear(integer(args,L"value",0,0,int(result.looks.size())-1));
        else if(op==L"preset")result.remember(label(args,L"name"));
        else if(op==L"random")result.randomize(integer(args,L"seed",111,0,INT_MAX));
        else if(op==L"kit")result.kit();
        else if(op==L"wing")result.rigSample();
        else if(op==L"event")m.markers[f*8+d].event=label(args,L"name");
        else if(op==L"visible")result.equip(index,args.GetNamedBoolean(L"value"));
        else if(op==L"layer")result.addLayer(label(args,L"name"));
        else if(op==L"motion")result.addClip({label(args,L"name"),integer(args,L"frames",8,1,64),integer(args,L"fps",12,1,60)});
        else if(op==L"lock")l.locked=args.GetNamedBoolean(L"value");
        else {
            require(!l.locked,"Cannot change locked artwork.");
            if(op==L"effects"){
                auto& s=l.fx;
                s.outline=integer(args,L"outline",s.outline,0,2);
                s.blend=integer(args,L"blend",s.blend,0,4);
                s.brightness=integer(args,L"brightness",s.brightness,-100,100);
                s.glow=integer(args,L"glow",s.glow,0,6);
                s.shadow=integer(args,L"shadow",s.shadow,0,8);
                l.alpha=integer(args,L"alpha",l.alpha,0,255);
                l.parallax=integer(args,L"parallax",l.parallax,0,300);
                if(args.HasKey(L"tint")) l.tint=0xff000000|integer(args,L"tint",0,0,0xffffff);
            } else if(op==L"key"){
                auto k=result.sample(index,clip,f,d); k.on=true;
                k.angle=integer(args,L"angle",k.angle,-3600,3600);
                k.scale=integer(args,L"scale",k.scale,1,800);
                k.opacity=integer(args,L"opacity",k.opacity,0,100);
                k.dx=integer(args,L"x",k.dx,-4096,4096);k.dy=integer(args,L"y",k.dy,-4096,4096);
                k.curve=integer(args,L"ease",k.curve,-100,100);k.bend=integer(args,L"bend",k.bend,-512,512);
                if(args.HasKey(L"vertex")){
                    int n=integer(args,L"vertex",0,0,8);
                    k.mesh.offset[2*n]=int16_t(integer(args,L"warpX",0,-512,512));
                    k.mesh.offset[2*n+1]=int16_t(integer(args,L"warpY",0,-512,512));
                }
                c.key=k;
            } else if(op==L"pixel") {
                auto x=integer(args,L"x",0,0,result.w-1),y=integer(args,L"y",0,0,result.h-1);
                auto color=integer(args,L"rgb",0,0,0xffffff);
                c.edit(result.w,result.h).put(x,y,0xff000000|color);
                result.propagate(index,clip,f,d);
            } else if(op==L"move") {
                c.x=integer(args,L"x",0,-result.w,result.w);c.y=integer(args,L"y",0,-result.h,result.h);
            } else throw std::runtime_error("Unknown extension operation.");
        }
    }
    p=std::move(result);
} catch(const winrt::hresult_error&) {throw std::runtime_error("Invalid extension JSON or missing parameter.");}
}
