#include "editor.h"
#include <commdlg.h>

namespace cw {
void Editor::startJob(int task) {
    if(job.valid()){message(L"Wait for the current job");return;}
    pause();
    auto kind=Task(task);
    if((kind==Task::Inpaint || kind==Task::Inbetween) && protectedEdit(Surface)) return;
    request.kind=kind;
    request.clip=doc.motion; request.dir=doc.dir; request.frame=doc.frame; request.layer=doc.layer;
    if(kind==Task::Video||kind==Task::Motion||kind==Task::Pixels) {
        wchar_t path[4096]{};
        OPENFILENAMEW of{};
        of.lStructSize=sizeof(of);of.hwndOwner=hwnd;of.lpstrFile=path;of.nMaxFile=4096;
        of.lpstrFilter=kind==Task::Pixels?L"Image\0*.png;*.jpg;*.bmp;*.jpeg\0":L"Video\0*.mp4;*.webm;*.mov;*.avi;*.mkv\0";
        of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&of)) return;
        request.source=path;
    }
    if(kind!=Task::Video && kind!=Task::Pixels) {
        auto s=prompt(hwnd,L"ComfyUI · local generation",L"Describe the character, outfit or repair",request.prompt);
        if(s.empty())return;
        request.prompt=s;
    }
    progress=std::make_shared<Operation>(); jobVersion=doc.version;
    job=std::async(std::launch::async,[p=doc.p,r=request,op=progress]() mutable {
        return runAssist(std::move(p),r,*op);
    });
}
void Editor::finishJob() {
    if(job.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
    try {
        auto result=job.get();
        if(progress->stop){message(L"Cancelled");return;}
        if(doc.version!=jobVersion) {
            auto name=home()/(L"Result-"+std::to_wstring(GetTickCount64())+L".celw");
            save(result,name);
            MessageBoxW(hwnd,name.c_str(),L"Project changed · saved result separately",MB_OK);
            return;
        }
        int n=progress->done;
        edit([&]{
            doc.p=std::move(result);
            doc.motion=request.clip;doc.dir=request.dir;doc.frame=request.frame;
            doc.layer=int(doc.p.layers.size())-1;
            if(request.kind==Task::Inpaint || request.kind==Task::Inbetween)doc.layer=request.layer;
            if(request.kind==Task::Inbetween)doc.frame++;
            if(request.kind==Task::Motion || request.kind==Task::Video)doc.frame=0;
        });
        mode=Preview::Outfit;view=0;reveal();
        message(L"Finished   ·   "+num(n)+L" frames");
    } catch(const std::exception& ex) {
        if(progress->stop) message(L"Cancelled");
        else error(ex);
    }
    redraw();
}
}
