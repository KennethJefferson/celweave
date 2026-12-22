#include "assist.h"
#include <windows.h>
#include <winhttp.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <fstream>
#include <sstream>
#include <cmath>

namespace cw {
using namespace winrt::Windows::Data::Json;
namespace {
struct Region { int x,y,w,h; };
Region visible(const Image& im) {
    int x=im.w,y=im.h,right=-1,bottom=-1;
    for(int j=0;j<im.h;j++)for(int i=0;i<im.w;i++)if(im.px[j*im.w+i]>>24){
        x=std::min(x,i);y=std::min(y,j);
        right=std::max(i,right);bottom=std::max(j,bottom);
    }
    return {x,y,right-x+1,bottom-y+1};
}
struct Internet {
    HINTERNET handle;
    ~Internet(){if(handle)WinHttpCloseHandle(handle);}
};
std::string http(int port,const Name& url,const std::string& body={},Name content=L"application/json") {
    Internet session{WinHttpOpen(L"CelWeave",WINHTTP_ACCESS_TYPE_NO_PROXY,nullptr,nullptr,0)};
    require(session.handle!=nullptr,"Could not initialize local HTTP.");
    WinHttpSetTimeouts(session.handle,2500,3000,12000,30000);
    Internet connection{WinHttpConnect(session.handle,L"127.0.0.1",INTERNET_PORT(port),0)};
    Internet req{WinHttpOpenRequest(connection.handle,body.empty()?L"GET":L"POST",url.c_str(),nullptr,
        WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,0)};
    DWORD redirects=WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    require(req.handle && WinHttpSetOption(req.handle,WINHTTP_OPTION_REDIRECT_POLICY,&redirects,sizeof(redirects)),
        "Cannot open local request.");
    Name headers=L"Content-Type: "+content;
    require(WinHttpSendRequest(req.handle,headers.c_str(),DWORD(headers.size()),body.empty()?nullptr:const_cast<char*>(body.data()),
          DWORD(body.size()),DWORD(body.size()),0)&&WinHttpReceiveResponse(req.handle,nullptr),
          "No reply from local ComfyUI. Check the port in Studio and start a local server with a compatible checkpoint.");
    DWORD code=0,size=sizeof(code);
    require(WinHttpQueryHeaders(req.handle,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,nullptr,&code,&size,nullptr)
            && code==200,"ComfyUI rejected the request. Check the checkpoint, queue and node errors on the local server.");
    std::string response;
    char buf[16384];
    while(true) {
        DWORD got=0;
        require(WinHttpReadData(req.handle,buf,sizeof(buf),&got),"Response interrupted.");
        if(!got)break;
        require(response.size()+got<32*1024*1024,"Response exceeds 32 MiB.");
        response.append(buf,got);
    }
    return response;
}
std::string upload(const Image& im,int port,const Path& dir) {
    auto path=dir/L"reference.png";
    png(im,path);
    std::ifstream file(path,std::ios::binary);
    std::ostringstream s;
    s<<"--CelWeaveForm\r\nContent-Disposition: form-data; name=\"image\"; filename=\"celweave-"
        <<GetCurrentProcessId()<<"-"<<GetTickCount64()<<".png\"\r\nContent-Type: image/png\r\n\r\n"
        <<file.rdbuf()<<"\r\n--CelWeaveForm--\r\n";
    auto info=JsonObject::Parse(wide(http(port,L"/upload/image",s.str(),L"multipart/form-data; boundary=CelWeaveForm")));
    return quotedJson(info.GetNamedString(L"name").c_str());
}
Name encode(Name s) {
    Name result;
    for(unsigned char c:utf8(s)) {
        if(isalnum(c)||c=='_'||c=='.'||c=='-') result+=wchar_t(c);
        else {wchar_t hex[6];swprintf_s(hex,L"%%%02X",unsigned(c));result+=hex;}
    }
    return result;
}
Image generate(const Request& r,Name text,const std::string& checkpoint,const Image* input,const Path& dir,Operation& work) {
    bool mask=r.kind==Task::Inpaint;
    std::ostringstream q;
    q<<R"({"prompt":{"1":{"class_type":"CheckpointLoaderSimple","inputs":{"ckpt_name":)"<<checkpoint<<"}},"
     <<R"("2":{"class_type":"CLIPTextEncode","inputs":{"clip":["1",1],"text":)"<<quotedJson(text)<<"}},"
     <<R"("3":{"class_type":"CLIPTextEncode","inputs":{"clip":["1",1],"text":"blurry, multiple subjects, letters, watermark, photo"}},"4":)";
    if(input) {
        q<<R"({"class_type":"LoadImage","inputs":{"image":)"<<upload(*input,r.port,dir)<<"}},"
         <<R"("5":{"class_type":"ImageScale","inputs":{"image":["4",0],"width":512,"height":512,"crop":"disabled","upscale_method":"nearest-exact"}},"6":)";
        if(mask) q<<R"({"class_type":"VAEEncodeForInpaint","inputs":{"pixels":["5",0],"vae":["1",2],"mask":["4",1],"grow_mask_by":4}},)";
        else q<<R"({"class_type":"VAEEncode","inputs":{"pixels":["5",0],"vae":["1",2]}},)";
    } else q<<R"({"class_type":"EmptyLatentImage","inputs":{"width":512,"height":512,"batch_size":1}},)";
    q<<R"("7":{"class_type":"KSampler","inputs":{"seed":)"<<r.seed<<R"(,"steps":20,"cfg":6.5,"sampler_name":"euler","scheduler":"normal","denoise":)"
     <<(!input||mask?"1.0":r.kind==Task::Directions?"0.60":"0.39")
     <<R"(,"model":["1",0],"positive":["2",0],"negative":["3",0],"latent_image":[")"<<(input?6:4)
     <<R"(",0]}},"8":{"class_type":"VAEDecode","inputs":{"samples":["7",0],"vae":["1",2]}},"9":{"class_type":"PreviewImage","inputs":{"images":["8",0]}}}})";
    auto reply=JsonObject::Parse(wide(http(r.port,L"/prompt",q.str())));
    Name id=reply.GetNamedString(L"prompt_id").c_str();
    auto deadline=GetTickCount64()+600000;
    while(GetTickCount64()<deadline) {
        require(!work.stop,"Generation cancelled. A queued server job may still finish.");
        auto history=JsonObject::Parse(wide(http(r.port,L"/history/"+encode(id))));
        if(!history.HasKey(id)){Sleep(350);continue;}
        auto job=history.GetNamedObject(id);
        require(job.HasKey(L"outputs") && job.GetNamedObject(L"outputs").HasKey(L"9"),"No image returned. Check the local ComfyUI queue.");
        auto img=job.GetNamedObject(L"outputs").GetNamedObject(L"9").GetNamedArray(L"images").GetObjectAt(0);
        auto url=L"/view?filename="+encode(img.GetNamedString(L"filename").c_str())+
           L"&type="+encode(img.GetNamedString(L"type").c_str())+L"&subfolder="+encode(img.GetNamedString(L"subfolder",L"").c_str());
        auto bytes=http(r.port,url);
        auto path=dir/L"result.png";
        std::ofstream out(path,std::ios::binary);
        out.write(bytes.data(),bytes.size());out.close();require(out.good(),"Cannot save generated image.");
        return readImage(path);
    }
    throw std::runtime_error("Local image job timed out.");
}
struct WorkFolder {
    Path path;
    ~WorkFolder() {
        std::error_code ec;
        for(auto name:{L"reference.png",L"result.png"})std::filesystem::remove(path/name,ec);
        for(int i=1;i<=64;i++) std::filesystem::remove(path/(std::to_wstring(i)+L".png"),ec);
        std::filesystem::remove(path,ec);
    }
};
void video(const Path& source,const Path& dir,int count,int fps) {
    require(std::filesystem::is_regular_file(source) && source.wstring().find(L'"')==Name::npos,"Choose a local video file.");
    wchar_t ff[4096]{};
    DWORD n=SearchPathW(nullptr,L"ffmpeg.exe",nullptr,4096,ff,nullptr);
    require(n>0 && n<4096,"Video import needs FFmpeg on PATH.");
    Name command=L"\""+Name(ff)+L"\" -nostdin -loglevel error -protocol_whitelist file -i \""+source.wstring()+
        L"\" -vf fps="+std::to_wstring(fps)+L",scale=512:512:flags=neighbor -frames:v "+std::to_wstring(count)+L" \"%d.png\"";
    PROCESS_INFORMATION pi{};STARTUPINFOW si{};si.cb=sizeof(si);
    require(CreateProcessW(ff,command.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,dir.c_str(),&si,&pi)!=0,"Cannot start FFmpeg.");
    CloseHandle(pi.hThread);
    auto wait=WaitForSingleObject(pi.hProcess,90000);
    if(wait==WAIT_TIMEOUT) TerminateProcess(pi.hProcess,1);
    DWORD code=1;GetExitCodeProcess(pi.hProcess,&code); CloseHandle(pi.hProcess);
    require(code==0 && std::filesystem::exists(dir/L"1.png"),"Video decoding failed or the clip is too short.");
}
}
Image pixelize(const Image& im,int w,int h,bool quantize) {
    Image out(w,h);
    for(int y=0;y<h;y++) for(int x=0;x<w;x++) {
        auto c=im.get((2*x+1)*im.w/(2*w),(2*y+1)*im.h/(2*h));
        if(quantize) c=(c>>24)<128?0:0xff000000|(c&0x00f8f8f8); // Snap to five bits per channel.
        out.put(x,y,c);
    }
    return out;
}
void fitOutfit(Project& p,int l,int m,int f,int d) {
    require(l>0,"Select clothing above the base.");
    auto body=p.compose(m,f,d,Preview::Base);auto source=p.compose(m,f,d,Preview::Solo,l);
    auto ref=visible(body);
    require(ref.w>0 && visible(source).w>0,"This frame needs a body and a visible garment.");
    for(int dir=0;dir<8;dir++)for(int frame=0;frame<p.motions[m].count;frame++) {
        auto base=p.compose(m,frame,dir,Preview::Base);
        auto zone=visible(base);
        if(zone.w<=0 || (frame==f && dir==d)) continue;
        auto fit=std::make_shared<Image>(p.w,p.h);
        for(int y=0;y<p.h;y++) for(int x=0;x<p.w;x++) {
            int sx=ref.x+int(round(double(x-zone.x)*ref.w/zone.w));
            int sy=ref.y+int(round(double(y-zone.y)*ref.h/zone.h));
            fit->put(x,y,source.get(sx,sy));
        }
        cel(p,l,m,frame,dir)=Cel{fit};
    }
}
Project runAssist(Project p,const Request& r,Operation& work) try {
    struct Runtime {
        Runtime(){winrt::init_apartment();}
        ~Runtime(){winrt::clear_factory_cache();winrt::uninit_apartment();}
    } runtime;
    auto kind=r.kind;
    auto w=p.w,h=p.h;
    int frames=p.motions.at(r.clip).count;
    bool movie=kind==Task::Motion || kind==Task::Video;
    bool ai=kind!=Task::Video && kind!=Task::Pixels;
    wchar_t exe[4096]{};GetModuleFileNameW(nullptr,exe,4096);
    auto dir=Path(exe).parent_path()/(L"Task-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64()));
    require(std::filesystem::create_directory(dir),"Cannot create a temporary render folder.");
    WorkFolder scratch{dir};
    std::string model;
    if(ai) {
        auto info=JsonObject::Parse(wide(http(r.port,L"/object_info/CheckpointLoaderSimple")));
        auto choices=info.GetNamedObject(L"CheckpointLoaderSimple").GetNamedObject(L"input")
            .GetNamedObject(L"required").GetNamedArray(L"ckpt_name").GetArrayAt(0);
        require(choices.Size()>0,"Install a local checkpoint in ComfyUI before generating.");
        Name selected=choices.GetStringAt(0).c_str();
        if(!r.checkpoint.empty()) {
            bool found=false;
            for(unsigned i=0;i<choices.Size();++i) if(Name(choices.GetStringAt(i).c_str())==r.checkpoint) found=true;
            require(found,"The selected checkpoint is not installed on the local server.");
            selected=r.checkpoint;
        }
        model=quotedJson(selected);
    }
    if(movie) video(r.source,dir,frames,p.motions[r.clip].fps);
    int total=kind==Task::Directions?8:movie?frames:1;
    work.total=total;
    if(kind==Task::Inbetween) require(r.frame+1<frames && frames<maxFrames,"Select a frame before the last with room to insert.");
    auto ref=p.compose(r.clip,r.frame,r.dir);
    if(kind==Task::Inbetween) ref=p.compose(r.clip,r.frame,r.dir,Preview::Solo,r.layer);
    if(kind==Task::Inbetween) ref=dissolve(ref,p.compose(r.clip,r.frame+1,r.dir,Preview::Solo,r.layer),128);
    if(kind==Task::Inpaint) {
        auto& selected=cel(p,r.layer,r.clip,r.frame,r.dir);
        require(bool(selected.art),"Select artwork with a transparent area to fill.");
        ref=*selected.art;
    }
    if(kind==Task::Pixels)ref=readImage(r.source);
    bool replace=kind==Task::Inpaint || kind==Task::Inbetween;
    if(!replace) p.addLayer(movie?L"Motion study":kind==Task::Pixels?L"Pixel reference":L"Generated");
    int target=replace?r.layer:int(p.layers.size())-1;
    if(kind==Task::Inbetween) p.changeFrame(r.clip,r.frame,1,true);
    for(int i=0;i<total;i++) {
        require(!work.stop,"Cancelled.");
        int d=kind==Task::Directions?i:r.dir,f=movie?i:r.frame;
        if(movie) {
            auto file=dir/(std::to_wstring(i+1)+L".png");
            if(!std::filesystem::exists(file)) break;
            ref=readImage(file);
        }
        Name prompt=r.prompt+L", facing "+compass[d]+L", centered pixel art game sprite, single full body, solid white background";
        if(kind==Task::Fit) prompt+=L", wearing the requested clothing, preserve pose and proportions";
        auto result=pixelize(ai?generate(r,prompt,model,kind==Task::Text?nullptr:&ref,dir,work):ref,w,h);
        if(ai && kind!=Task::Inpaint) {
            for(auto& c:result.px) if((c&0x00ffffff)==0xf8f8f8)c=0;
        }
        if(kind==Task::Inpaint) for(size_t j=0;j<ref.px.size();j++) if(ref.px[j]>>24) result.px[j]=ref.px[j];
        if(kind==Task::Inbetween) ++f;
        auto& c=cel(p,target,r.clip,f,d);
        c.art=std::make_shared<Image>(std::move(result));c.link=0;
        work.done=i+1;
    }
    return p;
} catch(const winrt::hresult_error&) { throw std::runtime_error("Unexpected local server response. Check ComfyUI nodes and checkpoints."); }
}
