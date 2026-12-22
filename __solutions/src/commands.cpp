#include "editor.h"
#include <commdlg.h>
#include <sstream>

namespace cw {
namespace {
struct Input { Name title,label,value; };
INT_PTR CALLBACK promptProc(HWND window,UINT msg,WPARAM w,LPARAM l) {
    auto* data=reinterpret_cast<Input*>(GetWindowLongPtrW(window,DWLP_USER));
    if(msg==WM_INITDIALOG) {
        data=reinterpret_cast<Input*>(l);
        SetWindowLongPtrW(window,DWLP_USER,l);
        SetWindowTextW(window,data->title.c_str());
        SetDlgItemTextW(window,102,data->label.c_str());
        SendDlgItemMessageW(window,101,EM_SETLIMITTEXT,96,0);
        SetDlgItemTextW(window,101,data->value.c_str());
        return TRUE;
    }
    if(msg!=WM_COMMAND) return FALSE;
    if(LOWORD(w)==IDCANCEL) { EndDialog(window,0); return TRUE; }
    if(LOWORD(w)!=IDOK) return FALSE;
    wchar_t buffer[100]{};
    GetDlgItemTextW(window,101,buffer,100);
    Name s(buffer);
    if(s.find_first_not_of(L" \t")==Name::npos) { MessageBeep(MB_ICONWARNING); return TRUE; }
    data->value=s; EndDialog(window,1); return TRUE;
}
Name ask(HWND owner,Name title,Name label,Name value) {
    Input in{std::move(title),std::move(label),std::move(value)};
    auto ok=DialogBoxParamW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),owner,promptProc,reinterpret_cast<LPARAM>(&in));
    require(ok>=0,"The input window could not open.");
    return ok?in.value:Name{};
}
Path browse(HWND owner,bool output,bool image,Name initial=L"",bool animated=false) {
    wchar_t buf[4096]{};
    for(auto& c:initial) if(wcschr(L"\\/:*?\"<>|",c)) c=L'_';
    wcsncpy_s(buf,initial.c_str(),_TRUNCATE);
    OPENFILENAMEW of{};
    of.lStructSize=sizeof(of); of.hwndOwner=owner;
    of.lpstrFilter=image?L"PNG image (*.png)\0*.png\0":L"CelWeave project (*.celw)\0*.celw\0";
    of.lpstrFile=buf; of.nMaxFile=4096; of.lpstrDefExt=image?L"png":L"celw";
    if(animated) {
        of.lpstrFilter=L"Animated PNG (*.apng)\0*.apng\0";
        of.lpstrDefExt=L"apng";
    }
    of.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_EXPLORER|(output?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(output?GetSaveFileNameW(&of):GetOpenFileNameW(&of))) return {};
    Path path(buf);
    if(output) require(!_wcsicmp(path.extension().c_str(),animated?L".apng":image?L".png":L".celw"),
                       "Use the file extension shown in the dialog.");
    return path;
}
}
Name prompt(HWND owner,Name title,Name label,Name value) { return ask(owner,title,label,value); }
void Editor::syncTitle() {
    Name title=(saved==doc.version?L"":L"* ")+(file.empty()?doc.p.title:file.filename().wstring())+L"  —  CelWeave";
    SetWindowTextW(hwnd,title.c_str());
}
void Editor::error(const std::exception& ex) {
    MessageBoxA(hwnd,ex.what(),"CelWeave",MB_ICONWARNING);
}
void Editor::commit() {
    if(past.size()>=48) past.pop_front();
    past.push_back(doc);
    future.clear(); doc.version=++serial;
    syncTitle();
}
void Editor::edit(const std::function<void()>& fn) {
    Document old=doc;
    try { fn(); }
    catch(...) { doc=std::move(old); throw; }
    if(past.size()>=48) past.pop_front();
    past.push_back(std::move(old));
    future.clear(); doc.version=++serial;
    syncTitle(); redraw();
}
void Editor::reveal() {
    layerScroll=std::max(0,int(doc.p.layers.size())-1-doc.layer);
    clipScroll=doc.motion;
}
void Editor::newDoc(Project p,Path path) {
    clearBackup(); blendUntil=0; playtest=false; browsing=false;tiles.clear(); graph=false; bones=false; showMesh=false; bounds=false;
    doc={std::move(p)};
    doc.layer=int(doc.p.layers.size())-1;
    doc.version=saved=++serial;
    file=std::move(path);
    past.clear(); future.clear();
    resetView(); view=0; scope=0; tool=Move; mode=Preview::Outfit;
    playing=true; lastTick=GetTickCount64(); subframe=0;
    notice.clear(); layerScroll=clipScroll=0; focus=0; hover=0;
    syncTitle(); redraw();
}
bool Editor::write(bool as) {
    Path dest=as||file.empty()?browse(hwnd,true,false,doc.p.title+L".celw"):file;
    if(dest.empty()) return false;
    save(doc.p,dest); clearBackup(); file=dest; saved=doc.version;
    syncTitle(); message(L"Project saved"); return true;
}
bool Editor::mayClose() {
    if(saved==doc.version) return true;
    int result=MessageBoxW(hwnd,L"Save changes to this project?",L"CelWeave",MB_YESNOCANCEL|MB_ICONQUESTION);
    return result==IDNO || (result==IDYES && write(false));
}
void Editor::openFile(const Path& path) {
    auto p=load(path);
    if(mayClose()) newDoc(std::move(p),path);
}
void Editor::importFile(const Path& path,bool replace) {
    if(replace && protectedEdit(Replace)) return;
    auto im=readImage(path);
    edit([&]{
        if(replace) {
            doc.p.replaceArt(im,doc.layer,doc.motion,doc.dir,doc.frame);
            doc.p.equip(doc.layer);
        } else {
            doc.p.importLayer(im,path.stem().wstring().substr(0,96),doc.motion,doc.dir);
            doc.layer=int(doc.p.layers.size())-1;
        }
    });
    mode=Preview::Outfit; reveal(); message(replace?L"Artwork replaced":L"Layer imported");
}
void Editor::menu(int kind) {
    HMENU m=CreatePopupMenu();
    auto add=[&](int id,Name name,bool enabled=true) {
        AppendMenuW(m,id?MF_STRING|(enabled?0:MF_GRAYED):MF_SEPARATOR,id,name.c_str());
    };
    auto split=[&]{add(0,L"");};
    auto& p=doc.p;
    switch(kind) {
    case FileMenu:
        add(AssetBrowser,L"Project and asset browser…"); add(OpenWindow,L"Open in new window…");split();
        add(NewDoc,L"New project…\tCtrl+N"); add(Open,L"Open project…\tCtrl+O");
        add(Sample,L"Load Kite example"); split(); add(Save,L"Save\tCtrl+S");
        add(SaveAs,L"Save as…\tCtrl+Shift+S"); split(); add(Import,L"Import new layer…\tCtrl+I");
        add(Replace,L"Import into selected layer…\tCtrl+Shift+I");
        add(ExportMenu,L"Export PNG…\tCtrl+E"); split(); add(Quit,L"Exit"); break;
    case EditMenu:
        add(Undo,L"Undo\tCtrl+Z",!past.empty()); add(Redo,L"Redo\tCtrl+Y",!future.empty()); split();
        add(Copy,L"Copy cel\tCtrl+C"); add(Paste,L"Paste cel\tCtrl+V",clipboard.has_value());
        add(Mirror,L"Flip cel horizontally\tM"); add(Clear,L"Clear cel\tDelete"); split();
        add(FrameMenu,L"Frame actions…"); add(LayerMenu,L"Layer actions…"); add(ClipMenu,L"Motion actions…"); break;
    case ExportMenu: {
        auto one=dimensions(p.w,p.h),strip=dimensions(p.w*doc.clip().count,p.h);
        auto all=dimensions(p.w*doc.clip().count,p.h*8);
        add(ExportAnimation,L"Animated PNG · "+Name(facing[doc.dir])+L"\t"+num(doc.clip().fps)+L" fps"); split();
        add(ExportPose,L"Current frame\t"+one); add(ExportStrip,L"Current direction\t"+strip);
        add(ExportAll,L"Full motion sheet\t"+all); split();
        add(ExportPart,L"Selected layer sheet\t"+all); break;
    }
    case ClipMenu:
        add(NewClip,L"New motion…"); add(CopyClip,L"Duplicate motion"); add(RenameClip,L"Rename motion…");
        add(DelClip,L"Delete motion",p.motions.size()>1); break;
    case LayerMenu:
        add(Import,L"Import new layer…\tCtrl+I"); add(Replace,L"Replace artwork…\tCtrl+Shift+I");
        add(NewLayer,L"Blank layer…");
        add(CopyLayer,L"Duplicate layer"); add(RenameLayer,L"Rename layer…"); split();
        add(Toggle+doc.layer,doc.track().visible?L"Hide layer":L"Show layer");
        add(Up,L"Move up",doc.layer>0&&doc.layer+1<int(p.layers.size()));
        add(Down,L"Move down",doc.layer>1); add(DelLayer,L"Delete layer",doc.layer>0); break;
    case FrameMenu:
        add(NewFrame,L"Insert blank frame"); add(DupFrame,L"Duplicate frame\tCtrl+D");
        add(Tween,scope==2?L"Tween first to last · all directions":L"Tween first to last · this direction",doc.clip().count>2);
        add(Earlier,L"Move earlier",doc.frame>0); add(Later,L"Move later",doc.frame+1<doc.clip().count);
        add(DelFrame,L"Delete frame",doc.clip().count>1); break;
    case Speed:
        for(int i:{1,4,6,8,10,12,14,16,20,24,30,48,60}) add(ChooseFPS+i,num(i)+L" fps");
        add(ChooseFPS,L"Custom…"); break;
    case BrushSize:
        for(int i:{1,2,3,4,6,8,12,16}) add(1200+i,num(i)+L" px"); break;
    }
    buildMenu(m,kind);
    POINT pt; GetCursorPos(&pt);
    if(keyboard) for(auto& a:hot) if(a.id==focus) {
        pt={LONG(a.box.x*dpi),LONG((a.box.y+a.box.h)*dpi)}; ClientToScreen(hwnd,&pt);
    }
    int choice=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,hwnd,nullptr);
    DestroyMenu(m);
    if(choice) execute(choice);
}
void Editor::execute(int id) {
    if(protectedEdit(id)) return;
    if(id>=Studio) { studio(id); redraw(); return; }
    auto& p=doc.p;
    auto& m=doc.clip();
    int l=doc.layer;
    auto rename=[&](Name& name,Name title) {
        auto s=ask(hwnd,title,L"Name",name);
        if(!s.empty() && s!=name) edit([&]{name=s;});
    };
    if(id>=Cell) {
        int f=(id-Cell)/8;
        if(f<m.count) { doc.dir=(id-Cell)%8; doc.frame=f; view=0; pause(); }
    } else if(id>=1200) brush=id-1200;
    else if(id>=ChooseFPS) {
        int rate=id-ChooseFPS;
        if(!rate) {
            Name s=ask(hwnd,L"Playback speed",L"Frames per second (1–60)",num(m.fps));
            if(s.empty()) return;
            require(s.size()<=2 && s.find_first_not_of(L"0123456789")==Name::npos,"Enter an integer from 1 to 60.");
            rate=std::stoi(s);
        }
        require(rate>0 && rate<=60,"Enter an integer from 1 to 60.");
        edit([&]{m.fps=rate;}); lastTick=GetTickCount64(); subframe=0;
    } else if(id>=Scope) scope=id-Scope;
    else if(id>=Swatch) { ink=palette[id-Swatch]; if(tool!=Bucket) tool=Pen; pause(); view=0; }
    else if(id>=Tool) { tool=id-Tool; if(tool!=Move && tool!=Pan) pause(); view=0; }
    else if(id>=View) view=id-View;
    else if(id>=Mode) mode=id==Mode?Preview::Base:id==Mode+1?Preview::Pair:Preview::Outfit;
    else if(id>=Direction) doc.dir=id-Direction;
    else if(id>=SetMotion) {
        if(playing && mix && id-SetMotion!=doc.motion) {
            oldMotion=doc.motion;oldFrame=doc.frame;blendUntil=GetTickCount64()+220;
        }
        doc.motion=id-SetMotion; doc.frame=0; lastTick=GetTickCount64(); subframe=0; }
    else if(id>=Toggle) {
        auto& track=p.layers.at(id-Toggle); edit([&]{p.equip(id-Toggle,!track.visible);});
        mode=Preview::Outfit;
    } else if(id>=SetLayer) doc.layer=id-SetLayer;
    else if(id>=SetFrame) { doc.frame=id-SetFrame; pause(); }
    else switch(id) {
    case FileMenu: case EditMenu: case ExportMenu: case Speed: case ClipMenu:
    case FrameMenu: case LayerMenu: case BrushSize: menu(id); break;
    case NewDoc: {
        auto s=ask(hwnd,L"New project",L"Width   Height   Frames   (e.g. 128 128 8)",L"128 128 8");
        if(s.empty()) return;
        int w=0,h=0,n=0; wchar_t extra;
        std::wistringstream input(s);
        require((input>>w>>h>>n) && !(input>>extra),"Enter width, height and frames separated by spaces.");
        auto project=blank(w,h,n);
        if(mayClose()) { newDoc(std::move(project)); pause(); tool=Pen; doc.dir=0; }
        break;
    }
    case Open: { auto path=browse(hwnd,false,false); if(!path.empty()) openFile(path); break; }
    case Sample: if(mayClose()) newDoc(example()); break;
    case Save: case SaveAs: write(id==SaveAs); break;
    case Quit: PostMessageW(hwnd,WM_CLOSE,0,0); break;
    case Replace: case Import: {
        if(id==Replace) pause();
        auto path=browse(hwnd,false,true);
        if(!path.empty()) importFile(path,id==Replace);
        break;
    }
    case ExportAnimation: {
        auto path=browse(hwnd,true,true,p.title+L"-"+m.name+L"-"+facing[doc.dir]+L".apng",true);
        if(!path.empty()) {
            animation(p,doc.motion,doc.dir,path);
            message(L"Animation exported");
        }
        break;
    }
    case ExportPose: case ExportStrip: case ExportAll: case ExportPart: {
        int frame=doc.frame;
        Name suffix=id==ExportPose?Name(facing[doc.dir])+L"-"+num(frame+1):
            id==ExportStrip?Name(facing[doc.dir]):id==ExportAll?L"sheet":doc.track().name;
        auto path=browse(hwnd,true,true,p.title+L"-"+m.name+L"-"+suffix+L".png");
        if(!path.empty()) {
            auto image=id==ExportPose?p.compose(doc.motion,frame,doc.dir):
                p.sheet(doc.motion,id==ExportStrip?doc.dir:-1,id==ExportPart?l:-1);
            png(image,path); message(L"PNG saved   ·   "+dimensions(image.w,image.h));
        }
        break;
    }
    case Undo: case Redo: {
        auto& from=id==Undo?past:future; auto& to=id==Undo?future:past;
        if(from.empty()) return;
        to.push_back(std::move(doc)); doc=std::move(from.back()); from.pop_back();
        pause(); reveal(); syncTitle(); notice.clear(); break;
    }
    case Rename: rename(p.title,L"Rename character"); break;
    case RenameLayer: rename(doc.track().name,L"Rename layer"); break;
    case RenameClip: rename(m.name,L"Rename motion"); break;
    case NewClip: case CopyClip: {
        Name s=id==CopyClip?m.name+L" copy":ask(hwnd,L"New motion",L"Motion name",L"Motion "+num(int(p.motions.size())+1));
        if(s.empty()) break;
        edit([&]{
            p.addClip({s,m.count,m.fps},id==CopyClip?doc.motion:-1);
            doc.motion=int(p.motions.size())-1; doc.frame=0;
        });
        if(id==NewClip) pause();
        reveal(); break;
    }
    case DelClip:
        if(p.motions.size()>1) edit([&]{
            for(auto& layer:p.layers) layer.clips.erase(layer.clips.begin()+doc.motion);
            p.motions.erase(p.motions.begin()+doc.motion);
            for(auto& i:p.states) if(i==doc.motion)i=0;else if(i>doc.motion)--i;
            doc.motion=std::max(0,doc.motion-1); doc.frame=0;
        });
        reveal(); break;
    case NewLayer: case CopyLayer: {
        Name s=id==CopyLayer?doc.track().name+L" copy":ask(hwnd,L"New layer",L"Layer name",L"Layer "+num(int(p.layers.size())+1));
        if(s.empty()) break;
        edit([&]{
            p.addLayer(s); doc.layer=int(p.layers.size())-1;
            if(id==CopyLayer) { int uid=doc.track().uid; doc.track()=p.layers[l]; doc.track().uid=uid; doc.track().name=s; p.equip(doc.layer); }
        });
        mode=Preview::Outfit; reveal(); break;
    }
    case DelLayer:
        if(l>0) edit([&]{
            int uid=p.layers[l].uid;
            for(auto& layer:p.layers) if(layer.parent==uid) layer.parent=0;
            p.layers.erase(p.layers.begin()+l); --doc.layer;
        });
        reveal(); break;
    case Up: case Down: {
        int other=l+(id==Up?1:-1);
        if(l>0 && other>0 && other<int(p.layers.size()))
            edit([&]{std::swap(p.layers[l],p.layers[other]); doc.layer=other;});
        reveal(); break;
    }
    case Play: playing=!playing; lastTick=GetTickCount64(); subframe=0; break;
    case Prev: case Next: pause(); step(id==Prev?-1:1); break;
    case NewFrame: case DupFrame: case DelFrame:
        pause();
        edit([&]{
            p.changeFrame(doc.motion,doc.frame,id==DelFrame?-1:1,id==DupFrame);
            doc.frame=id==DelFrame?std::min(doc.frame,m.count-1):doc.frame+1;
        }); break;
    case Earlier: case Later: {
        int other=doc.frame+(id==Earlier?-1:1);
        if(other>=0 && other<m.count) {
            pause(); edit([&]{p.swapFrame(doc.motion,doc.frame,other); doc.frame=other;});
        }
        break;
    }
    case PickColor: {
        static COLORREF custom[16]{};
        CHOOSECOLORW picker{}; picker.lStructSize=sizeof(picker); picker.hwndOwner=hwnd;
        picker.rgbResult=RGB(ink>>16,ink>>8,ink); picker.lpCustColors=custom;
        picker.Flags=CC_FULLOPEN|CC_RGBINIT;
        if(ChooseColorW(&picker)) {
            auto c=picker.rgbResult; ink=0xff000000|RGB(GetBValue(c),GetGValue(c),GetRValue(c));
            if(tool!=Bucket) tool=Pen;
            view=0; pause();
        }
        break;
    }
    case Copy: clipboard=doc.current(); copyW=p.w; copyH=p.h; message(L"Cel copied"); break;
    case Paste:
        if(clipboard) {
            require(copyW==p.w&&copyH==p.h,"Copied cel has a different canvas size.");
            pause(); edit([&]{doc.current()=*clipboard; doc.current().link=0;});
        }
        break;
    case Clear: pause(); edit([&]{doc.current()={};}); break;
    case Mirror:
        pause(); edit([&]{
            auto& c=doc.current();
            auto& img=c.edit(p.w,p.h); c.x=-c.x;
            for(int y=0;y<p.h;y++) std::reverse(img.px.begin()+y*p.w,img.px.begin()+(y+1)*p.w);
            p.propagate(l,doc.motion,doc.frame,doc.dir);
        }); break;
    case Reset: edit([&]{adjust(0,0);}); break;
    case Tween:
        edit([&]{p.tween(l,doc.motion,scope==2?-1:doc.dir);});
        message(L"Positions interpolated"); break;
    case Fit: resetView(); break;
    case Center: panX=panY=0; break;
    case ZoomOut: case ZoomIn: zoom=std::clamp(zoom*(id==ZoomOut?.8:1.25),.25,12.); break;
    case Lines: lines=!lines; break;
    case Onion: onion=!onion; break;
    case Help:
        MessageBoxW(hwnd,L"Space    Play or pause\n,  /  .    Previous or next frame\n1–8    Direction from south through southwest\n"
         L"V    Move      B    Pencil      E    Eraser      F    Fill\nI    Pick color      H    Pan      M    Flip cel\n"
         L"Arrows    Nudge layer      Shift    5 pixels\nWheel    Zoom      Middle drag    Pan      0    Fit\n"
         L"O    Onion skin      G    Grid\nCtrl+C / V    Copy or paste a cel\nCtrl+D    Duplicate frame across directions\n"
         L"Delete    Clear cel      Ctrl+Z / Y    Undo or redo\nCtrl+I    Import PNG      Ctrl+E    Export\n"
         L"Ctrl+N / O / S    New, open or save\nTab / Enter    Focus or activate controls\n\n"
         L"Export uses visible layers. Sheet rows follow S, SE, E, NE, N, NW, W, SW.",
         L"CelWeave  •  Shortcuts",MB_OK); break;
    }
    redraw();
}
}
