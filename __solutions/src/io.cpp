#include "model.h"
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <fstream>
#include <unordered_map>
#include <functional>

namespace cw {
Imaging::Imaging() {
    Gdiplus::GdiplusStartupInput input;
    require(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok,"Cannot start Windows imaging.");
}
Imaging::~Imaging() { if (token) Gdiplus::GdiplusShutdown(token); }

static void replaceFile(const Path& path,const std::function<void(const Path&)>& writer) {
    // Reserve a new file beside its destination. A failed write leaves the original intact.
    Path tmp=path;
    tmp+=L"."+std::to_wstring(GetCurrentProcessId())+L"."+std::to_wstring(GetTickCount64())+L".cwtmp";
    HANDLE h=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    require(h!=INVALID_HANDLE_VALUE,"Cannot create a file here. Check the folder and permissions.");
    CloseHandle(h);
    try {
        writer(tmp);
        require(MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0,
                "Cannot replace destination. Check for a read-only or locked file.");
    } catch (...) { DeleteFileW(tmp.c_str()); throw; }
}
void png(const Image& im,const Path& path) {
    replaceFile(path,[&](const Path& tmp) {
        const CLSID pngId={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        Gdiplus::Bitmap src(im.w,im.h,im.w*4,PixelFormat32bppARGB,
                            reinterpret_cast<BYTE*>(const_cast<Pixel*>(im.px.data())));
        require(src.Save(tmp.c_str(),&pngId)==Gdiplus::Ok,"Cannot encode the PNG.");
    });
}
Image readImage(const Path& path) {
    Gdiplus::Bitmap bitmap(path.c_str());
    require(bitmap.GetLastStatus()==Gdiplus::Ok,"Can't decode this image. Choose a valid PNG file.");
    Image out(int(bitmap.GetWidth()),int(bitmap.GetHeight()));
    Gdiplus::BitmapData data{};
    Gdiplus::Rect area(0,0,out.w,out.h);
    require(bitmap.LockBits(&area,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&data)==Gdiplus::Ok,
            "Cannot read the image pixels.");
    for(int y=0;y<out.h;++y)
        memcpy(out.px.data()+y*out.w,static_cast<BYTE*>(data.Scan0)+ptrdiff_t(y)*data.Stride,out.w*4);
    bitmap.UnlockBits(&data);
    return out;
}

static constexpr uint32_t signature=0x31574c43; // CLW1
static constexpr size_t artBudget=128u*1024*1024; // pixels
void save(const Project& p,const Path& path) {
    replaceFile(path,[&](const Path& tmp) {
        std::ofstream out(tmp,std::ios::binary);
        auto word=[&](uint32_t v) { out.write(reinterpret_cast<const char*>(&v),4); };
        auto name=[&](const Name& text) {
            require(text.size()<=256,"Names must be 256 characters or shorter.");
            word(uint32_t(text.size())); out.write(reinterpret_cast<const char*>(text.data()),text.size()*2);
        };
        word(signature); word(p.w); word(p.h); name(p.title);
        word(uint32_t(p.motions.size())); word(uint32_t(p.layers.size()));
        for(auto& m:p.motions) { name(m.name); word(m.count); word(m.fps); }
        std::unordered_map<const Image*,uint32_t> ids;
        for (auto& l:p.layers) {
            name(l.name); word(l.visible); word(l.alpha);
            for(auto& t:l.clips) for(auto& c:t) {
                word(c.x); word(c.y);
                if (!c.art) { word(0); continue; }
                auto [it,first]=ids.emplace(c.art.get(),uint32_t(ids.size()+1));
                word(it->second);
                if (!first) continue;
                auto& pixels=c.art->px;
                require(ids.size()*pixels.size()<=artBudget,"Project exceeds 512 MiB of distinct cel artwork.");
                for (size_t a=0,b;a<pixels.size();a=b) {
                    for (b=a+1;b<pixels.size() && pixels[b]==pixels[a];++b) {}
                    word(uint32_t(b-a)); word(pixels[a]);
                }
            }
        }
        word(~signature);
        out.close(); require(out.good(),"Project write failed. Check free space.");
    });
}
Project load(const Path& path) {
    std::ifstream in(path,std::ios::binary);
    require(in.good(),"Cannot open the project.");
    auto word=[&]() {
        uint32_t n=0; in.read(reinterpret_cast<char*>(&n),4);
        require(in.good(),"Incomplete project file."); return n;
    };
    auto bounded=[&](int lo,int hi) {
        int n=int(word()); require(lo<=n && n<=hi,"Invalid project data."); return n;
    };
    auto name=[&]() {
        Name text(bounded(0,256),L' ');
        in.read(reinterpret_cast<char*>(text.data()),text.size()*2);
        require(in.good() && text.find(L'\0')==Name::npos,"Invalid name.");
        return text;
    };
    require(word()==signature,"Choose a CelWeave v1 project.");
    Project p;
    p.w=bounded(1,512); p.h=bounded(1,512); p.title=name();
    int motions=bounded(1,maxMotions),layers=bounded(1,maxLayers);
    for(int i=0;i<motions;i++) p.addClip({name(),bounded(1,maxFrames),bounded(1,60)});
    std::vector<std::shared_ptr<Image>> images(1);
    for (int i=0;i<layers;i++) {
        p.addLayer(name());
        auto& l=p.layers.back();
        l.visible=bounded(0,1)!=0; l.alpha=bounded(0,255);
        for(auto& t:l.clips) for(auto& c:t) {
            c.x=bounded(-32768,32768); c.y=bounded(-32768,32768);
            size_t id=bounded(0,int(images.size()));
            if (id==images.size()) {
                require(id*p.w*p.h<=artBudget,"Project is too large.");
                auto art=std::make_shared<Image>(p.w,p.h);
                int count=p.w*p.h;
                for(int a=0;a<count;) {
                    int n=bounded(1,count-a);
                    Pixel color=word();
                    std::fill_n(art->px.begin()+a,n,color);
                    a+=n;
                }
                images.push_back(std::move(art));
            }
            c.art=images[id];
        }
    }
    require(word()==~signature && in.peek()==EOF,"Damaged project footer.");
    return p;
}
}
