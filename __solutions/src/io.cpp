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
static const CLSID pngId={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
void png(const Image& im,const Path& path) {
    replaceFile(path,[&](const Path& tmp) {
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

static constexpr uint32_t legacy=0x31574c43, signature=0x32574c43;
static constexpr int format=20;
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
        word(format);
        for(auto& l:p.layers) {
            name(l.group); word(l.locked); word(l.fx.blend); word(l.fx.clip);
            word(l.fx.outline); word(l.fx.shadow); word(l.fx.glow); word(l.fx.brightness);
            for(auto& t:l.clips) for(auto& c:t) word(c.link);
        }
        word(p.nextId);
        for(auto& l:p.layers) {
            name(l.slot); word(l.uid); word(l.parent); word(l.tint); word(l.turnBehind);
            for(auto& t:l.clips) for(auto& c:t) {word(c.pinX);word(c.pinY);word(c.depth);}
        }
        word(uint32_t(p.looks.size()));
        for(auto& look:p.looks) {
            name(look.name); word(uint32_t(look.parts.size()));
            for(auto& part:look.parts) {word(part.uid);word(part.tint);word(part.visible);}
        }
        for(auto& l:p.layers) {
            word(l.length); word(l.spring);
            for(auto& t:l.clips) for(auto& c:t) {
                auto& k=c.key; word(k.on);
                if(k.on) {
                    word(k.angle);word(k.scale);word(k.opacity);word(k.dx);word(k.dy);word(k.bend);word(k.curve);
                    for(auto coord:k.mesh.offset) word(coord);
                }
            }
        }
        for(int state:p.states) word(state);
        for(auto& m:p.motions) for(auto& a:m.markers) {
            name(a.event);word(a.x);word(a.y);word(a.w);word(a.h);word(a.handX);word(a.handY);
        }
        for(auto& m:p.motions) {
            auto& s=m.scene;
            word(s.panX);word(s.panY);word(s.light);word(s.particles);word(s.bloom);
        }
        for(auto& layer:p.layers) word(layer.parallax);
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
        int n=int(word());
        if(n<lo || n>hi) throw std::runtime_error("Invalid project data near byte "+std::to_string(std::streamoff(in.tellg())-4)+".");
        return n;
    };
    auto name=[&]() {
        Name text(bounded(0,256),L' ');
        in.read(reinterpret_cast<char*>(text.data()),text.size()*2);
        require(in.good() && text.find(L'\0')==Name::npos,"Invalid name.");
        return text;
    };
    auto magic=word();
    require(magic==legacy || magic==signature,"Choose a CelWeave project.");
    Project p;
    p.w=bounded(1,512); p.h=bounded(1,512); p.title=name();
    int motions=bounded(1,maxMotions),layers=bounded(1,maxLayers);
    for(int i=0;i<motions;i++) {
        Name title=name();
        int count=bounded(1,maxFrames);
        int fps=bounded(1,60);
        p.addClip(Motion(std::move(title),count,fps));
    }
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
    if(magic==signature) {
        int version=bounded(11,format);
        require(version<=14 || version==20,"Unsupported project version.");
        for(auto& l:p.layers) {
            l.group=name(); l.locked=bounded(0,1)!=0;
            l.fx.blend=bounded(0,4); l.fx.clip=bounded(0,1)!=0;
            l.fx.outline=bounded(0,2); l.fx.shadow=bounded(0,8);
            l.fx.glow=bounded(0,6); l.fx.brightness=bounded(-100,100);
            for(auto& t:l.clips) for(auto& c:t) c.link=bounded(0,1024);
        }
        if(version>=12) {
            p.nextId=bounded(2,10000000);
            for(auto& l:p.layers) {
                l.slot=name(); l.uid=bounded(1,p.nextId-1); l.parent=bounded(0,p.nextId-1);
                l.tint=word(); l.turnBehind=bounded(0,1)!=0;
                for(auto& t:l.clips) for(auto& c:t) {
                    c.pinX=bounded(-8192,8192); c.pinY=bounded(-8192,8192); c.depth=bounded(-99,99);
                }
            }
            for(int i=0;i<layers;i++) require(p.findId(p.layers[i].uid)==i,"Duplicate layer ID.");
            p.looks.resize(bounded(0,64));
            for(auto& look:p.looks) {
                look.name=name(); look.parts.resize(bounded(0,maxLayers));
                for(auto& part:look.parts) {
                    part.uid=bounded(1,p.nextId-1);part.tint=word();part.visible=bounded(0,1)!=0;
                }
            }
        }
        if(version>=13) for(auto& l:p.layers) {
            l.length=bounded(0,1024); l.spring=bounded(0,90);
            for(auto& t:l.clips) for(auto& c:t) {
                auto& k=c.key;
                k.on=bounded(0,1)!=0;
                if(k.on) {
                    k.angle=bounded(-3600,3600); k.scale=bounded(1,800); k.opacity=bounded(0,100);
                    k.dx=bounded(-4096,4096); k.dy=bounded(-4096,4096); k.bend=bounded(-512,512); k.curve=bounded(-100,100);
                    if(version>=20) for(auto& coord:k.mesh.offset) coord=int16_t(bounded(-512,512));
                }
            }
        }
        if(version>=14) {
            for(auto& state:p.states) state=bounded(0,motions-1);
            for(auto& m:p.motions) for(auto& a:m.markers) {
                a.event=name(); a.x=bounded(-4096,4096);a.y=bounded(-4096,4096);
                a.w=bounded(0,4096);a.h=bounded(0,4096);
                a.handX=bounded(-4096,4096);a.handY=bounded(-4096,4096);
            }
        }
        if(version>=20) {
            for(auto& m:p.motions) {
                auto& s=m.scene;
                s.panX=bounded(-2048,2048);s.panY=bounded(-2048,2048);
                s.light=bounded(0,100);s.particles=bounded(0,200);s.bloom=bounded(0,100);
            }
            for(auto& layer:p.layers) layer.parallax=bounded(0,300);
        }
        for(int i=0;i<int(p.layers.size());i++) {
            int parent=i;
            for(int depth=0;parent>=0;depth++) {
                require(depth<int(p.layers.size()),"Circular layer hierarchy.");
                parent=p.findId(p.layers[parent].parent);
            }
        }
    }
    require(word()==~magic && in.peek()==EOF,"Damaged project footer.");
    return p;
}
}

namespace cw {
namespace {
using Bytes=std::vector<unsigned char>;
void big(Bytes& bytes,uint32_t v) {
    for(int shift:{24,16,8,0}) bytes.push_back(uint8_t(v>>shift));
}
void chunk(std::ostream& stream,const char* tag,const Bytes& data) {
    Bytes bytes;
    big(bytes,uint32_t(data.size()));
    bytes.insert(bytes.end(),tag,tag+4);
    bytes.insert(bytes.end(),data.begin(),data.end());
    uint32_t crc=0xffffffff;
    for(size_t i=4;i<bytes.size();++i) {
        crc^=bytes[i];
        for(int j=0;j<8;j++) crc=(crc>>1)^((crc&1)?0xedb88320u:0u);
    }
    big(bytes,~crc);
    stream.write(reinterpret_cast<const char*>(bytes.data()),bytes.size());
}
// Reuse the system PNG encoder for each full RGBA frame. Exclude metadata
// chunks so only the first frame supplies the image header for the animation.
Bytes compressed(Image& image,Bytes& header) {
    IStream* temp=nullptr;
    require(SUCCEEDED(CreateStreamOnHGlobal(nullptr,TRUE,&temp)),"Can't allocate the PNG stream.");
    std::shared_ptr<IStream> mem(temp,[](IStream* s){s->Release();});
    Gdiplus::Bitmap bmp(image.w,image.h,image.w*4,PixelFormat32bppARGB,reinterpret_cast<BYTE*>(image.px.data()));
    require(bmp.Save(temp,&pngId)==Gdiplus::Ok,"Could not encode this frame.");
    STATSTG size{};
    require(SUCCEEDED(temp->Stat(&size,STATFLAG_NONAME)) && size.cbSize.QuadPart<16000000,"Invalid PNG stream.");
    Bytes bytes(size.cbSize.LowPart);
    ULONG read=0;
    require(SUCCEEDED(temp->Seek({},STREAM_SEEK_SET,nullptr)) &&
            SUCCEEDED(temp->Read(bytes.data(),ULONG(bytes.size()),&read)) && read==bytes.size(),"Incomplete PNG.");
    Bytes pixels;
    for(size_t i=8;i+12<=bytes.size();) {
        size_t len=0;
        for(int k=0;k<4;k++) len=len*256+bytes[i+k];
        require(len<=bytes.size()-i-12,"Incomplete PNG chunk.");
        auto first=bytes.begin()+i+8;
        if(!memcmp(bytes.data()+i+4,"IHDR",4)) header.assign(first,first+len);
        if(!memcmp(bytes.data()+i+4,"IDAT",4)) pixels.insert(pixels.end(),first,first+len);
        i+=len+12;
    }
    require(header.size()==13 && header[8]==8 && header[9]==6 && !pixels.empty(),"Expected RGBA PNG data.");
    return pixels;
}
}
void animation(const Project& p,int clip,int direction,const Path& dest) {
    auto& m=p.motions.at(clip);
    replaceFile(dest,[&](const Path& tmp) {
        std::ofstream out(tmp,std::ios::binary);
        out.write("\211PNG\r\n\032\n",8);
        uint32_t seq=0;
        for(int i=0;i<m.count;i++) {
            Image im=p.compose(clip,i,direction);
            Bytes header;
            auto data=compressed(im,header);
            if(i==0) {
                chunk(out,"IHDR",header);
                Bytes animationInfo;
                big(animationInfo,m.count); big(animationInfo,0);
                chunk(out,"acTL",animationInfo);
            }
            Bytes frame;
            big(frame,seq++); big(frame,p.w); big(frame,p.h); big(frame,0); big(frame,0);
            frame.insert(frame.end(),{0,1,0,uint8_t(m.fps),0,0}); // delay 1/fps, replace full frame
            chunk(out,"fcTL",frame);
            if(!i) chunk(out,"IDAT",data);
            else {
                Bytes tagged;
                big(tagged,seq++); tagged.insert(tagged.end(),data.begin(),data.end());
                chunk(out,"fdAT",tagged);
            }
        }
        chunk(out,"IEND",{});
        out.close();
        require(out.good(),"Cannot save animation. Check free disk space.");
    });
}
}
