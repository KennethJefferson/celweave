#include "model.h"
#include <cmath>

namespace cw {
Image::Image(int width,int height):w(width),h(height) {
    require(w>0 && h>0 && w<=32768 && h<=32768 && size_t(w)*h<=maxPixels,"Image exceeds 64 megapixels or the side limit.");
    px.resize(size_t(w)*h);
}
Pixel over(Pixel a, Pixel b, int opacity) {
    const unsigned fa=(int(a>>24)*opacity+127)/255;
    if (fa==0) return b;
    if (fa==255) return a;
    const unsigned ba=((b>>24)*(255-fa)+127)/255;
    const unsigned alpha=fa+ba;
    auto ch=[&](int s) { return ((((a>>s)&255)*fa+((b>>s)&255)*ba+alpha/2)/alpha)<<s; };
    return (alpha<<24)|ch(16)|ch(8)|ch(0);
}
void draw(Image& dest,const Image& src,int x,int y,int opacity) {
    int left=std::max(0,-x),right=std::min(src.w,dest.w-x);
    for (int j=std::max(0,-y);j<std::min(src.h,dest.h-y);++j) {
        for (int i=left;i<right;++i) {
            Pixel a=src.px[j*src.w+i];
            if (a>>24) {
                auto& b=dest.px[(j+y)*dest.w+i+x];
                b=over(a,b,opacity);
            }
        }
    }
}
void stroke(Image& im,int x,int y,int tx,int ty,Pixel color,int size) {
    const int dx=abs(tx-x),dy=-abs(ty-y),sx=x<tx?1:-1,sy=y<ty?1:-1;
    int err=dx+dy;
    while (true) {
        for (int i=0;i<size;i++) for (int j=0;j<size;j++) im.put(x+i-size/2,y+j-size/2,color);
        if (x==tx && y==ty) break;
        int twice=err*2;
        if (twice>=dy) { err+=dy; x+=sx; }
        if (twice<=dx) { err+=dx; y+=sy; }
    }
}
void fill(Image& im,int x,int y,Pixel ink) {
    if (!im.inside(x,y)) return;
    Pixel prev=im.get(x,y);
    if (prev==ink) return;
    std::vector<int> todo;
    auto visit=[&](int a,int b) {
        if (im.inside(a,b) && im.get(a,b)==prev) {
            im.put(a,b,ink);
            todo.push_back(b*im.w+a);
        }
    };
    visit(x,y);
    while (!todo.empty()) {
        int i=todo.back(); todo.pop_back();
        int a=i%im.w,b=i/im.w;
        visit(a-1,b); visit(a+1,b); visit(a,b-1); visit(a,b+1);
    }
}
Image& Cel::edit(int w,int h) {
    if (!art) art=std::make_shared<Image>(w,h);
    else if (art.use_count()>1) art=std::make_shared<Image>(*art);
    return *art;
}
void Project::addLayer(Name name) {
    require(layers.size()<maxLayers,"Limit of 32 layers reached.");
    Layer l;
    l.uid=nextId++;
    l.name=std::move(name);
    for (auto& m:motions) l.clips.emplace_back(m.count*directions);
    layers.push_back(std::move(l));
}
void Project::addClip(Motion m,int copy) {
    require(motions.size()<maxMotions,"Limit of 16 motions reached.");
    require(m.count>=1 && m.count<=maxFrames && m.fps>=1 && m.fps<=60,"Invalid animation length or speed.");
    if (copy>=0) {
        m.count=motions.at(copy).count;
        m.markers=motions.at(copy).markers;
        m.scene=motions.at(copy).scene;
    } else m.markers.resize(m.count*8);
    for (auto& l:layers) {
        Track t=copy<0 ? Track(m.count*directions) : l.clips.at(copy);
        l.clips.push_back(std::move(t));
    }
    motions.push_back(std::move(m));
}
void Project::changeFrame(int clip,int frame,int delta,bool duplicate) {
    auto& n=motions.at(clip).count;
    require(frame>=0 && frame<n && abs(delta)==1 && n+delta>=1 && n+delta<=maxFrames,"A motion needs 1 to 64 frames.");
    for (auto& l:layers) {
        auto& t=l.clips[clip];
        auto it=t.begin()+frame*directions;
        if (delta<0) t.erase(it,it+directions);
        else {
            Track add(directions);
            if (duplicate) {
                std::copy_n(it,directions,add.begin());
                for(auto& c:add) c.link=0;
            }
            t.insert(it+directions,add.begin(),add.end());
        }
    }
    auto& marks=motions[clip].markers;
    auto first=marks.begin()+frame*8;
    if(delta<0) marks.erase(first,first+8);
    else {
        std::vector<Marker> add(8);
        if(duplicate) std::copy_n(first,8,add.begin());
        marks.insert(first+8,add.begin(),add.end());
    }
    n+=delta;
}
void Project::swapFrame(int clip,int a,int b) {
    auto& marks=motions.at(clip).markers;
    for(int d=0;d<8;d++) std::swap(marks.at(a*8+d),marks.at(b*8+d));
    for (auto& l:layers) for(int d=0;d<directions;++d)
        std::swap(l.clips.at(clip).at(a*directions+d),l.clips[clip].at(b*directions+d));
}
Image Project::compose(int clip,int frame,int dir,Preview mode,int selected) const {
    Image out(w,h);
    std::vector<int> order;
    for (int i=0;i<int(layers.size());i++) order.push_back(i);
    auto depth=[&](int i) {
        const auto& l=layers[i];
        return l.clips[clip][frame*directions+dir].depth - (l.turnBehind && dir>=3 && dir<=5 ? 100:0);
    };
    std::stable_sort(order.begin(),order.end(),[&](int a,int b){return depth(a)<depth(b);});
    for (int i:order) {
        auto& l=layers[i];
        if (mode==Preview::Outfit && !l.visible) continue;
        if (mode==Preview::Solo && i!=selected) continue;
        if (mode==Preview::Pair && i && i!=selected) continue;
        if (mode==Preview::Base && i) continue;
        if(l.clips.at(clip).at(frame*directions+dir).art) render(out,i,clip,frame,dir);
    }
    if(mode==Preview::Outfit) finishScene(out,motions[clip],frame);
    return out;
}
Image Project::sheet(int clip,int dir,int solo) const {
    const int n=motions.at(clip).count, rows=dir<0?directions:1;
    Image out(w*n,h*rows);
    for(int y=0;y<rows;y++) for(int i=0;i<n;i++)
        draw(out,compose(clip,i,dir<0?y:dir,solo<0?Preview::Outfit:Preview::Solo,solo),i*w,y*h);
    return out;
}
void Project::importLayer(const Image& src,Name name,int clip,int dir) {
    addLayer(std::move(name));
    try { replaceArt(src,int(layers.size())-1,clip,dir,-1); }
    catch(...) { layers.pop_back(); throw; }
}
void Project::replaceArt(const Image& src,int layer,int clip,int dir,int frame) {
    const int n=motions.at(clip).count;
    bool still=src.w<=w && src.h<=h;
    require(still || (src.w==w*n && (src.h==h || src.h==h*directions)),
            "Use a single image within the canvas, a horizontal strip matching the frame count, or eight such rows.");
    auto& track=layers.at(layer).clips.at(clip);
    if (still) {
        auto img=std::make_shared<Image>(w,h);
        draw(*img,src,(w-src.w)/2,(h-src.h)/2);
        if(frame<0) std::fill(track.begin(),track.end(),Cel{img});
        else track.at(frame*directions+dir)=Cel{img};
    } else {
        for (int row=0;row<src.h/h;row++) for(int i=0;i<n;i++) {
            auto& c=track.at(i*directions+(src.h==h?dir:row));
            c={std::make_shared<Image>(w,h)};
            draw(*c.art,src,-i*w,-row*h);
        }
    }
}
void Project::tween(int layer,int clip,int dir) {
    int last=motions.at(clip).count-1;
    auto& t=layers.at(layer).clips.at(clip);
    require(last>=2,"Position tweening needs at least three frames.");
    for (int d=0;d<directions;d++) {
        if(dir>=0 && dir!=d) continue;
        const auto& start=t[d];
        const auto& end=t[last*directions+d];
        for(int f=1;f<last;f++) {
            auto& c=t[f*directions+d];
            double amount=double(f)/last;
            c.x=int(std::lround(std::lerp(double(start.x),double(end.x),amount)));
            c.y=int(std::lround(std::lerp(double(start.y),double(end.y),amount)));
        }
    }
}
Project blank(int w,int h,int frames) {
    require(w>=1 && w<=512 && h>=1 && h<=512,"Canvas sides must be 1 to 512 pixels.");
    Project p;
    p.title=L"Untitled"; p.w=w; p.h=h;
    p.addClip({L"Motion 1",frames,12});
    p.addLayer(L"Base");
    return p;
}
}
