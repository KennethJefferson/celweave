#include "model.h"
#include <random>
#include <map>

namespace cw {
int Project::findId(int uid) const {
    if(uid) for(int i=0;i<int(layers.size());i++) if(layers[i].uid==uid) return i;
    return -1;
}
std::pair<int,int> Project::offset(int layer,int m,int f,int dir) const {
    int x=0,y=0;
    for(size_t n=0;n<layers.size() && layer>=0;n++) {
        const auto& l=layers[layer];
        const auto& c=l.clips[m][f*8+dir];
        x+=c.x; y+=c.y;
        int parent=findId(l.parent);
        if(parent<0) break;
        auto& a=layers[parent].clips[m][f*8+dir];
        x+=a.pinX-c.pinX; y+=a.pinY-c.pinY;
        layer=parent;
    }
    return {x,y};
}
void Project::equip(int index,bool show) {
    auto& l=layers.at(index);
    if(show && !l.slot.empty()) for(auto& other:layers)
        if(other.slot==l.slot) other.visible=false;
    l.visible=show;
}
void Project::remember(Name name) {
    Look look{std::move(name),{}};
    for(auto& l:layers) look.parts.push_back({l.uid,l.tint,l.visible});
    for(auto& old:looks) if(old.name==look.name) { old=std::move(look); return; }
    require(looks.size()<64,"You can save up to 64 outfits.");
    looks.push_back(std::move(look));
}
void Project::wear(int index) {
    const auto& preset=looks.at(index);
    for(auto& layer:layers) layer.visible=false;
    for(auto part:preset.parts) {
        int i=findId(part.uid);
        if(i>=0) { layers[i].tint=part.tint; equip(i,part.visible); }
    }
}
void Project::randomize(uint32_t seed) {
    std::map<Name,std::vector<int>> options;
    std::mt19937 gen(seed);
    for(int i=0;i<int(layers.size());i++)
        if(!layers[i].slot.empty()) options[layers[i].slot].push_back(i);
    require(!options.empty(),"Assign a slot to an item first.");
    for(auto& [slot,items]:options) {
        int pick=items[gen()%items.size()]; equip(pick);
        if(items.size()==1) layers[pick].tint=0xff404040u|(gen()&0x00bfbfbfu);
    }
}
void Project::variant(int index,Pixel color) {
    auto& source=layers.at(index);
    require(layers.size()<maxLayers,"Limit of 32 layers reached.");
    if(source.slot.empty()) source.slot=source.name;
    Layer alt=source;
    alt.uid=nextId++; alt.tint=color; alt.locked=false;
    alt.name=alt.name.substr(0,90)+L" "+std::to_wstring(alt.uid);
    layers.push_back(std::move(alt)); equip(int(layers.size())-1);
}
void Project::kit() {
    require(layers.size()+4<=maxLayers,"The kit needs four free layers.");
    require(w>=32 && h>=32,"Use a canvas of at least 32 pixels.");
    remember(L"Before kit");
    int first=int(layers.size());
    for(int item=0;item<4;item++) {
        addLayer(item==0?L"Brass crown":item==1?L"Signal cap":item==2?L"Star charm":L"Ranger goggles");
        auto& l=layers.back();
        l.slot=item<2?L"Headwear":L"Accessory"; l.parent=layers[0].uid;
        l.group=L"Accessory kit"; l.turnBehind=item>=2;
        auto shape=std::make_shared<Image>(w,h);
        int x=w/2,y=h/2,scale=std::max(1,std::min(w,h)/64);
        auto line=[&](int a,int b,int u,int v,Pixel c,int r=1){
            stroke(*shape,x+a*scale,y+b*scale,x+u*scale,y+v*scale,c,r*scale);
        };
        if(item==0) {
            for(int i=-5;i<=5;i++) line(i,-8,i,-10-abs(i%4-0)/2,0xffffbb39);
            for(int i:{-5,0,5}) line(i,-10,i,-13,0xffffda67);
            line(-5,-7,5,-7,0xffb74d21); line(0,-10,0,-9,0xffef4637);
        } else if(item==1) {
            line(-5,-8,5,-8,0xff783345,4); line(-4,-10,4,-10,0xffd34b37,3);
            line(-2,-6,9,-6,0xfff3843d); line(1,-10,1,-8,0xfff5ca75);
        } else if(item==2) {
            line(-6,0,-6,6,0xffffb237); line(-8,4,-4,4,0xffffea70);
            line(-6,3,-6,5,0xfffff788,2);
        } else {
            line(-8,1,8,1,0xff3c2432,2);
            for(int a:{-3,4}) { line(a-1,1,a+1,1,0xff422537,5); line(a-1,1,a+1,1,0xff37c3be,3); line(a-1,0,a,0,0xffd7fcff); }
        }
        for(size_t m=0;m<motions.size();m++) for(size_t i=0;i<l.clips[m].size();i++) {
            auto& parent=layers[0].clips[m][i];
            if(!parent.pinX && !parent.pinY) { parent.pinX=x;parent.pinY=h/3; }
            Cel& c=l.clips[m][i]; c.art=shape; c.pinX=x; c.pinY=y;
        }
        equip(first+item);
    }
    remember(L"Ranger");
    equip(first);equip(first+2);remember(L"Royal");
}
}
