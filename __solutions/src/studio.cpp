#include "editor.h"
#include <sstream>

namespace cw {
Path home() {
    wchar_t exe[4096]{};
    GetModuleFileNameW(nullptr,exe,4096);
    return Path(exe).parent_path();
}
void Editor::clearBackup() {
    std::error_code ec;
    if(!recovery.empty()) std::filesystem::remove(recovery,ec);
    recovery.clear(); backedUp=0; due=GetTickCount64()+30000;
}
void Editor::backup() {
    if(recovery.empty()) {
        std::filesystem::create_directories(home()/L"Recovery");
        recovery=home()/L"Recovery"/(L"Session-"+num(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64())+L".celw");
    }
    save(doc.p,recovery); backedUp=doc.version;
}
bool Editor::protectedEdit(int cmd) {
    if(!doc.track().locked) return false;
    switch(cmd) {
    case Opacity:case Surface:case Clear:case Mirror:case Paste:case Replace:
    case DelLayer:case Reset:case Tween:case Link:
        message(L"Unlock the layer to edit"); return true;
    }
    return false;
}
struct Menu {
    HMENU m;
    void add(int id,Name title,bool checked=false,bool enabled=true) {
        AppendMenuW(m,MF_STRING|(enabled?0:MF_GRAYED)|(checked?MF_CHECKED:0),id,title.c_str());
    }
    void gap() { AppendMenuW(m,MF_SEPARATOR,0,nullptr); }
};
void Editor::buildMenu(HMENU m,int kind) {
    Menu ui{m};
    auto& l=doc.track();
    if(kind==Studio || kind==LayerMenu) {
        if(kind==LayerMenu) ui.gap();
        ui.add(FX,L"Layer effects…"); ui.add(Lock,L"Lock artwork",l.locked);
        ui.add(Group,L"Assign layer group…"); ui.add(GroupEye,L"Toggle whole group",false,!l.group.empty());
        ui.add(Link,doc.current().link?L"Unlink this cel":L"Link this art across direction…");
    }
    if(kind==FrameMenu) ui.add(Link,doc.current().link?L"Unlink this cel":L"Link art across direction…");
    if(kind==FX) {
        int i=0;
        for(auto label:{L"Normal",L"Multiply",L"Screen",L"Overlay",L"Add"}) {
            ui.add(Blend+i,label,l.fx.blend==i); ++i;
        }
        ui.gap(); ui.add(ClipBelow,L"Clip to layers below",l.fx.clip);
        ui.add(Outline,L"Outline",l.fx.outline>0); ui.add(Shadow,L"Drop shadow",l.fx.shadow>0);
        ui.add(Glow,L"Glow",l.fx.glow>0); ui.add(Brightness,L"Brightness…",l.fx.brightness!=0);
        ui.gap(); ui.add(ClearFX,L"Reset effects");
    }
    if(kind==Studio || kind==FileMenu) {
        ui.gap(); ui.add(AutoSave,L"Recovery every 30 seconds",autoSave);
        ui.add(Recover,L"Restore recovery copy…"); ui.add(ResetLayout,L"Reset workspace");
    }
}
void Editor::studio(int cmd) {
    auto& p=doc.p;
    auto& l=doc.track();
    auto& fx=l.fx;
    if(cmd>=Blend && cmd<Blend+5) { edit([&]{fx.blend=cmd-Blend;}); return; }
    switch(cmd) {
    case Studio: case FX:menu(cmd);break;
    case Lock:edit([&]{l.locked=!l.locked;});break;
    case Group:{
        auto s=prompt(hwnd,L"Layer group",L"Group name or - to remove",l.group.empty()?L"Outfit":l.group);
        if(!s.empty()) edit([&]{l.group=s==L"-"?Name{}:s;});
        break;
    }
    case GroupEye:
        if(!l.group.empty()) edit([&]{
            bool show=!l.visible;
            for(auto& item:p.layers) if(item.group==l.group) item.visible=show;
        });
        break;
    case ClipBelow: edit([&]{fx.clip=!fx.clip;});break;
    case Glow: edit([&]{fx.glow=fx.glow?0:3;});break;
    case Shadow: edit([&]{fx.shadow=fx.shadow?0:3;});break;
    case Outline: edit([&]{fx.outline=fx.outline?0:1;});break;
    case Brightness: {
        auto s=prompt(hwnd,L"Brightness",L"Adjustment from -100 to 100",num(fx.brightness));
        if(s.empty()) return;
        int b; std::wistringstream in(s);
        require((in>>b) && abs(double(b))<=100,"Enter a number from -100 to 100.");
        edit([&]{fx.brightness=b;});break;
    }
    case ClearFX:edit([&]{fx={};});break;
    case Link:
        if(doc.current().link || MessageBoxW(hwnd,L"Replace this direction's artwork with the current cel? Linked frames keep individual offsets.",L"Link artwork",MB_OKCANCEL)==IDOK)
            edit([&]{p.linkFrames(doc.layer,doc.motion,doc.frame,doc.dir);});
        break;
    case ResetLayout:libraryW=inspectorW=timelineH=0;resetView();break;
    case AutoSave:autoSave=!autoSave;break;
    case Recover:{
        auto dir=home()/L"Recovery";
        if(!std::filesystem::exists(dir)) {message(L"No recovery copies");break;}
        std::vector<Path> files;
        HMENU choices=CreatePopupMenu();
        for(auto& fileInfo:std::filesystem::directory_iterator(dir)) if(fileInfo.path().extension()==L".celw") {
            files.push_back(fileInfo.path());
            Menu{choices}.add(int(files.size()),fileInfo.path().filename().wstring());
        }
        if(files.empty()) {DestroyMenu(choices);message(L"No recovery copies");break;}
        POINT pt; GetCursorPos(&pt);
        int answer=TrackPopupMenu(choices,TPM_RETURNCMD,pt.x,pt.y,0,hwnd,nullptr);
        DestroyMenu(choices);
        if(answer) {
            auto recovered=load(files.at(answer-1));
            if(mayClose()) { newDoc(std::move(recovered)); saved=0; syncTitle(); }
        }
        break;
    }
    }
}
}
