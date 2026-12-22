#include "model.h"
#include <windows.h>
#include <fstream>
#include <sstream>
#include <cmath>

namespace cw {
std::string utf8(const Name& name) {
    int size=WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),nullptr,0,nullptr,nullptr);
    std::string str(size,0);
    WideCharToMultiByte(CP_UTF8,0,name.data(),int(name.size()),str.data(),size,nullptr,nullptr);
    return str;
}
Name wide(const std::string& str) {
    int size=MultiByteToWideChar(CP_UTF8,0,str.data(),int(str.size()),nullptr,0);
    Name result(size,0);
    MultiByteToWideChar(CP_UTF8,0,str.data(),int(str.size()),result.data(),size);
    return result;
}
std::string quotedJson(const Name& name) {
    std::string result="\"";
    for(unsigned char c:utf8(name)) {
        if(c=='"'||c=='\\') result+='\\';
        if(c<32) {
            char hex[8]; sprintf_s(hex,"\\u%04x",unsigned(c));result+=hex;
        } else result+=char(c);
    }
    return result+"\"";
}
namespace {
struct Packed {
    int x=0,y=0,w=1,h=1,ox=0,oy=0;
};
void metadata(const Project& p,int clip,const Path& dest,const std::vector<Packed>& frames) {
    auto& m=p.motions[clip];
    std::ofstream data(dest,std::ios::binary);
    data<<"{\"character\":"<<quotedJson(p.title)<<",\"clip\":"<<quotedJson(m.name)<<",\"fps\":"<<m.fps
        <<",\"frameSize\":["<<p.w<<","<<p.h<<"],\"motionIndex\":"<<clip<<",\"states\":[";
    for(int i=0;i<4;i++) data<<(i?",":"")<<p.states[i];
    data<<"],\"frames\":[\n";
    for(int d=0;d<8;d++) for(int f=0;f<m.count;f++) {
        const auto& a=m.markers[f*8+d];
        auto& r=frames[d*m.count+f];
        data<<(f||d?",\n":"")<<"{\"direction\":"<<quotedJson(facing[d])<<",\"frame\":"<<f
            <<",\"rect\":["<<r.x<<","<<r.y<<","<<r.w<<","<<r.h<<"],\"offset\":["<<r.ox<<","<<r.oy
            <<"],\"event\":"<<quotedJson(a.event)<<",\"hitbox\":["<<a.x<<","<<a.y<<","<<a.w<<","<<a.h
            <<"],\"weapon\":["<<a.handX<<","<<a.handY<<"]}";
    }
    data<<"\n]}\n"; data.close();require(data.good(),"Could not write JSON data.");
}
void atlas(const Project& p,int clip,const Path& out) {
    int n=p.motions[clip].count;
    int width=std::max(p.w+2,std::min(4096,int(sqrt(double(n*8*p.w*p.h)))));
    int x=1,y=1,row=0,right=0;
    std::vector<Packed> frames;
    for(int d=0;d<8;d++) for(int f=0;f<n;f++) {
        auto im=p.compose(clip,f,d);
        int left=p.w,top=p.h,last=-1,bottom=-1;
        for(int j=0;j<p.h;j++) for(int i=0;i<p.w;i++) if(im.px[j*p.w+i]>>24) {
            left=std::min(i,left);top=std::min(j,top);last=std::max(i,last);bottom=std::max(j,bottom);
        }
        if(last<0) left=top=last=bottom=0;
        int w=last-left+1,h=bottom-top+1;
        if(x+w>width) {x=1;y+=row+2;row=0;}
        frames.push_back({x,y,w,h,left,top});
        row=std::max(row,h);x+=w+2;right=std::max(right,x);
    }
    Image packed(right,y+row+1);
    for(int d=0;d<8;d++) for(int f=0;f<n;f++) {
        auto im=p.compose(clip,f,d);
        auto r=frames[d*n+f];
        for(int j=0;j<r.h;j++) std::copy_n(im.px.begin()+(r.oy+j)*im.w+r.ox,r.w,
                                               packed.px.begin()+(r.y+j)*packed.w+r.x);
    }
    png(packed,out/L"atlas.png"); metadata(p,clip,out/L"atlas.json",frames);
}
void renderOnce(const Project& p,int clip,const Path& dir,Preset preset) {
    std::filesystem::create_directories(dir);
    auto& m=p.motions.at(clip);
    auto n=std::to_wstring(m.count);
    if(preset==Preset::Atlas) {atlas(p,clip,dir);return;}
    if(preset==Preset::RPG) {
        Image sheet(3*p.w,4*p.h);
        int row=0;
        for(int d:{0,6,2,4}) {
            for(int j=0;j<3;j++) draw(sheet,p.compose(clip,j*m.count/3,d),j*p.w,row*p.h);
            ++row;
        }
        png(sheet,dir/L"$Character.png"); return;
    }
    std::vector<Packed> slots;
    for(int d=0;d<8;d++) for(int f=0;f<m.count;f++) slots.push_back({f*p.w,d*p.h,p.w,p.h});
    metadata(p,clip,dir/L"sheet.json",slots);
    png(p.sheet(clip),dir/L"sheet.png");
    if(preset==Preset::GameMaker)
        for(int d=0;d<8;d++) png(p.sheet(clip,d),dir/(Name(facing[d])+L"_strip"+n+L".png"));
    if(preset==Preset::Unity) {
        for(int d=0;d<8;d++) for(int f=0;f<m.count;f++) {
            Name number=(f<10?L"0":L"")+std::to_wstring(f);
            png(p.compose(clip,f,d),dir/(Name(facing[d])+L"_"+number+L".png"));
        }
    }
    if(preset==Preset::Godot) {
        std::ofstream gd(dir/L"sprite_frames.gd",std::ios::binary);
        gd<<"@tool\nextends EditorScript\n\nfunc _run():\n"
            "    var base = get_script().resource_path.get_base_dir()\n"
            "    var image = load(base.path_join(\"sheet.png\"))\n"
            "    var clips = SpriteFrames.new()\n    clips.remove_animation(\"default\")\n"
            "    var dirs = [\"S\", \"SE\", \"E\", \"NE\", \"N\", \"NW\", \"W\", \"SW\"]\n"
            "    for row in 8:\n        clips.add_animation(dirs[row])\n"
            "        clips.set_animation_speed(dirs[row], "<<m.fps<<")\n"
            "        for col in "<<m.count<<":\n            var tex = AtlasTexture.new()\n"
            "            tex.atlas = image\n            tex.region = Rect2(col * "<<p.w<<", row * "<<p.h<<", "<<p.w<<", "<<p.h<<")\n"
            "            clips.add_frame(dirs[row], tex)\n"
            "    ResourceSaver.save(clips, base.path_join(\"animation.tres\"))\n";
        gd.close();require(gd.good(),"Could not save the Godot script.");
    }
}
}
void gameExport(const Project& p,int clip,const Path& dir,Preset preset) {
    require(!std::filesystem::exists(dir)||std::filesystem::is_empty(dir),"Use an empty output directory.");
    if(preset!=Preset::Batch) { renderOnce(p,clip,dir,preset);return; }
    auto copy=p;
    std::filesystem::create_directories(dir);
    std::ofstream manifest(dir/L"outfits.json");
    manifest<<"[\"Current\"";
    for(auto& look:p.looks) manifest<<","<<quotedJson(look.name);
    manifest<<"]";manifest.close();require(manifest.good(),"Could not write outfits.");
    for(int i=-1;i<int(p.looks.size());i++) {
        if(i>=0) copy.wear(i);
        for(int j=0;j<int(p.motions.size());j++)
            renderOnce(copy,j,dir/(L"Outfit-"+std::to_wstring(i+1))/(L"Motion-"+std::to_wstring(j)),Preset::Atlas);
    }
}
}
