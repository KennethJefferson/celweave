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
    case Joint:case Spring:case MeshClear:case AnimateKey:case DeleteKey:case IK:case DelLayer:case Reset:case Tween:case Link:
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
    if(kind==Studio) {
        ui.add(Workspace,L"Workspace and extensions…");
        ui.add(SceneEdit,L"Camera, lighting and particles…");
        ui.add(Parallax,L"Layer parallax…");
    }
    if(kind==Game) ui.add(Audio,L"Play event WAV files",sound);
    if(kind==Workspace) {
        ui.add(AssetBrowser,L"Project and asset browser…");ui.add(OpenWindow,L"Open in new window…");
        ui.add(SwapDocks,L"Swap dock sides",swapDocks);ui.add(ResetLayout,L"Reset layout");
        ui.add(KeysEdit,L"Custom shortcuts…");ui.add(PluginList,L"Run extension…");
    }
    if(kind==PluginList) {
        plugins.clear();
        auto dir=home()/L"Extensions";
        if(std::filesystem::exists(dir)) for(auto& entry:std::filesystem::directory_iterator(dir)) {
            if(entry.path().extension()!=L".cwplugin" || plugins.size()>=100) continue;
            ui.add(PluginRun+int(plugins.size()),entry.path().stem().wstring());
            plugins.push_back(entry.path());
        }
        if(plugins.empty()) ui.add(PluginList,L"No .cwplugin files in Extensions",false,false);
    }
    if(kind==Studio) ui.gap();
    if(kind==Assist) {
        ui.add(FitAll,L"Fit clothing by body bounds…");
        ui.add(AiTask+int(Task::Pixels),L"Pixelize image…");
        ui.add(AiTask+int(Task::Video),L"Import video frames…");
        ui.gap();ui.add(Port,L"ComfyUI port   "+num(request.port));
        ui.add(Checkpoint,L"Checkpoint   "+(request.checkpoint.empty()?L"First available":request.checkpoint));
        ui.add(Seed,L"Shared seed   "+num(request.seed));
        int i=0;
        for(auto title:{L"Generate character…",L"Restyle current frame…",L"Generate eight directions…",
            L"Inpaint transparent area…",L"Animate from video…",L"Redraw outfit…",L"Generate in-between…"})
            ui.add(AiTask+i++,title,false,!job.valid());
        ui.add(CancelJob,L"Cancel import or generation",false,job.valid());
    }
    if(kind==Game) {
        ui.add(Playground,L"Playground   ·   WASD, Shift, Space, Esc",playtest);
        ui.add(StateMap,L"Motion states…");ui.add(ShowBounds,L"Show hitbox and weapon point",bounds);
        ui.add(HitBox,L"Edit hitbox…");ui.add(Weapon,L"Weapon point…");ui.add(Signal,L"Frame event…");
        ui.add(GameFiles,L"Game export…");ui.gap();
    }
    if(kind==ExportMenu) {ui.gap();ui.add(GameFiles,L"Game engines and batch…");}
    if(kind==GameFiles) {
        int index=0;
        for(auto label:{L"Packed atlas + JSON",L"Unity · individual sprites",L"Godot · SpriteFrames script",
                        L"GameMaker · strips",L"RPG Maker · single character",L"Batch · all outfits and motions"})
            ui.add(ExportPreset+index++,label);
    }
    if(kind==Studio || kind==FrameMenu) ui.add(Rig,L"Rig and animation…");
    if(kind==Rig) {
        ui.add(AnimateKey,L"Set transform key…");ui.add(DeleteKey,L"Remove key",false,doc.current().key.on);
        ui.add(MeshEdit,L"Edit mesh on canvas",showMesh);ui.add(MeshClear,L"Reset mesh at frame");
        ui.add(Graph,L"Curve editor",graph);ui.add(Mix,L"Crossfade on motion switch",mix);
        ui.gap();ui.add(Bones,L"Show bones and pivots",bones);
        ui.add(Joint,L"Bone length…");ui.add(Pin,L"Edit pivot…");ui.add(ParentLayer,L"Parent bone…");
        ui.add(IK,L"Reach target with two bones…");ui.add(SwitchElbow,L"Reverse elbow",elbowUp);
        ui.add(Spring,L"Damped secondary motion…");ui.gap();ui.add(Wings,L"Add example wing rig");
    }
    if(kind==Closet || kind==ParentLayer) {
        auto& project=doc.p;
        if(kind==ParentLayer) {
            ui.add(AttachList,L"Detached",!l.parent);
            for(int i=0;i<int(project.layers.size());i++) if(i!=doc.layer)
                ui.add(AttachList+1+i,project.layers[i].name,l.parent==project.layers[i].uid);
            return;
        }
        ui.add(Slot,L"Equipment slot…"); ui.add(ParentLayer,L"Attach to…");
        ui.add(Pin,L"Attachment point…");ui.add(Depth,L"Frame draw order…");
        ui.add(AutoDepth,L"Behind when facing away",l.turnBehind);ui.gap();
        ui.add(Tint,L"Tint with ink");ui.add(RemoveTint,L"Original colors");
        ui.add(MakeVariant,L"Create variant in ink color");ui.add(Kit,L"Add mix-and-match kit");
        ui.gap();ui.add(SaveLook,L"Save current outfit…");ui.add(Shuffle,L"Randomize equipment");
        for(int i=0;i<int(project.looks.size());i++) ui.add(LookList+i,project.looks[i].name);
    }
    if(kind==Studio || kind==LayerMenu) {
        ui.add(Closet,L"Wardrobe and presets…");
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
    if(cmd>=Workspace) { workspace(cmd);return; }
    if(cmd>=AiTask && cmd<=AiTask+int(Task::Pixels)) { startJob(cmd-AiTask); return; }
    if(cmd>=ExportPreset && cmd<ExportPreset+6) {
        auto folder=home()/L"Exports"/(L"Export-"+std::to_wstring(GetTickCount64()));
        gameExport(p,doc.motion,folder,Preset(cmd-ExportPreset));
        MessageBoxW(hwnd,folder.c_str(),L"Saved game assets",MB_OK);
        return;
    }
    if(cmd>=LookList && cmd<LookList+64) {
        edit([&]{p.wear(cmd-LookList);});mode=Preview::Outfit; return;
    }
    if(cmd>=AttachList && cmd<AttachList+33) {
        int dest=cmd-AttachList-1;
        for(int i=dest,n=0;i>=0;i=p.findId(p.layers[i].parent)) {
            require(i!=doc.layer && n++<maxLayers,"A layer cannot attach to itself.");
        }
        edit([&]{l.parent=dest<0?0:p.layers.at(dest).uid;}); return;
    }
    switch(cmd) {
    case CancelJob: if(progress) progress->stop=true;break;
    case Checkpoint:{
        auto s=prompt(hwnd,L"Local model",L"Exact checkpoint name or - for first",request.checkpoint);
        if(!s.empty()) request.checkpoint=s==L"-"?L"":s;
        break;
    }
    case Port:case Seed:{
        int& value=cmd==Port?request.port:request.seed;
        auto s=prompt(hwnd,L"Local generation",cmd==Port?L"Port on 127.0.0.1":L"Repeatable noise seed",num(value));
        if(s.empty())break;
        std::wistringstream in(s);int v;require((in>>v)&&v>0&&(cmd!=Port||v<=65535),"Invalid value.");
        value=v;break;
    }
    case FitAll:
        pause();
        if(!protectedEdit(Surface) && MessageBoxW(hwnd,L"Map this garment onto all body poses in the current motion? This replaces existing garment cels. Use a flat layer without a parent.",L"Fit clothing",MB_OKCANCEL)==IDOK)
            edit([&]{fitOutfit(p,doc.layer,doc.motion,doc.frame,doc.dir);});
        break;
    case Assist:case Game:case GameFiles:case Rig:menu(cmd);break;
    case Playground:
        playtest=!playtest;walkX=walkY=travel=actionFrames=0;lastMove=GetTickCount64();playing=true;
        std::fill_n(held,256,false);view=0;break;
    case StateMap:{
        auto& a=p.states;
        auto s=prompt(hwnd,L"Motion numbers in list order",L"Idle   Walk   Run   Jump",
            num(a[0]+1)+L" "+num(a[1]+1)+L" "+num(a[2]+1)+L" "+num(a[3]+1));
        if(s.empty())break;
        auto states=a;std::wistringstream in(s);
        for(int& i:states) {require((in>>i)&&i>=1&&i<=int(p.motions.size()),"Enter four valid motion numbers.");--i;}
        edit([&]{p.states=states;});break;
    }
    case ShowBounds:bounds=!bounds;view=0;break;
    case HitBox:case Weapon:case Signal:{
        pause();auto a=doc.clip().markers[doc.frame*8+doc.dir];
        auto s=prompt(hwnd,cmd==HitBox?L"Hitbox":cmd==Weapon?L"Weapon anchor":L"Event",
            cmd==HitBox?L"X  Y  Width  Height (Move scope)":cmd==Weapon?L"X  Y (Move scope)":L"Event name or - to clear (Move scope)",
            cmd==HitBox?num(a.x)+L" "+num(a.y)+L" "+num(a.w)+L" "+num(a.h):
            cmd==Weapon?num(a.handX)+L" "+num(a.handY):a.event);
        if(s.empty())break;
        std::wistringstream in(s);
        if(cmd==HitBox) require((in>>a.x>>a.y>>a.w>>a.h)&&a.w>=0&&a.h>=0&&a.w<=4096&&a.h<=4096&&
            abs(double(a.x))<=4096&&abs(double(a.y))<=4096,"Invalid box.");
        if(cmd==Weapon) require((in>>a.handX>>a.handY)&&abs(double(a.handX))<=4096&&abs(double(a.handY))<=4096,"Invalid point.");
        edit([&]{
            for(int i=0;i<doc.clip().count*8;i++) {
                if((scope<2 && i%8!=doc.dir)||(scope==0 && i/8!=doc.frame)) continue;
                auto& item=doc.clip().markers[i];
                if(cmd==Signal)item.event=s==L"-"?Name{}:s;
                if(cmd==HitBox){item.x=a.x;item.y=a.y;item.w=a.w;item.h=a.h;}
                if(cmd==Weapon){item.handX=a.handX;item.handY=a.handY;}
            }
        });
        bounds=true;view=0;break;
    }
    case MeshEdit:showMesh=!showMesh;view=0;pause();break;
    case MeshClear:edit([&]{
        auto k=p.sample(doc.layer,doc.motion,doc.frame,doc.dir);
        k.mesh={};k.on=true;doc.current().key=k;
    });break;
    case Bones:bones=!bones;view=0;break;
    case Mix:mix=!mix;blendUntil=0;break;
    case Graph:graph=!graph;view=0;pause();break;
    case SwitchElbow:elbowUp=!elbowUp;break;
    case Wings:edit([&]{p.rigSample();doc.layer=int(p.layers.size())-1;});bones=true;reveal();break;
    case Joint:case Spring:{
        int& target=cmd==Joint?l.length:l.spring;
        Name s=prompt(hwnd,cmd==Joint?L"Bone length":L"Secondary motion",cmd==Joint?L"Pixels from pivot to tip (0–1024)":L"Spring amplitude (0–90 degrees)",num(target));
        if(s.empty()) break;
        int v=0;std::wistringstream in(s);require((in>>v)&&v>=0&&v<=(cmd==Joint?1024:90),"Value out of range.");
        edit([&]{target=v;});bones=true;break;
    }
    case IK: {
        pause();
        auto s=prompt(hwnd,L"Two-bone IK",L"Target X   Y, in canvas pixels",num(p.w/2)+L" "+num(p.h/2));
        if(s.empty()) break;
        std::wistringstream in(s); int x=0,y=0; require(bool(in>>x>>y),"Enter X and Y.");
        edit([&]{p.ik(doc.layer,doc.motion,doc.frame,doc.dir,x,y,elbowUp);});bones=true;break;
    }
    case DeleteKey:edit([&]{doc.current().key={};});break;
    case AnimateKey:{
        pause();
        auto k=p.sample(doc.layer,doc.motion,doc.frame,doc.dir);
        auto s=prompt(hwnd,L"Transform key",L"Degrees  Scale%  Alpha%  X  Y  Bend  Ease",
            num(k.angle)+L" "+num(k.scale)+L" "+num(k.opacity)+L" "+num(k.dx)+L" "+num(k.dy)+L" "+num(k.bend)+L" "+num(k.curve));
        if(s.empty())break;
        std::wistringstream in(s);
        require((in>>k.angle>>k.scale>>k.opacity>>k.dx>>k.dy>>k.bend>>k.curve) &&
            abs(double(k.angle))<=3600 && k.scale>0 && k.scale<=800 && k.opacity>=0 && k.opacity<=100 &&
            abs(double(k.dx))<=4096 && abs(double(k.dy))<=4096 && abs(double(k.bend))<=512 && abs(double(k.curve))<=100,
            "Check key ranges. Scale 1–800, alpha 0–100, bend +/-512 and ease +/-100.");
        k.on=true;edit([&]{doc.current().key=k;});break;
    }
    case Closet:case ParentLayer:menu(cmd);break;
    case Slot:case SaveLook:{
        auto s=prompt(hwnd,cmd==Slot?L"Equipment slot":L"Save outfit",
                      cmd==Slot?L"Same name swaps items. Use - to detach.":L"Name (reuses an existing name)",
                      cmd==Slot?l.slot:L"Look "+num(int(p.looks.size()+1)));
        if(!s.empty()) edit([&]{
            if(cmd==Slot){l.slot=s==L"-"?Name{}:s;p.equip(doc.layer);}
            else p.remember(s);
        });
        break;
    }
    case Pin:case Depth: {
        pause(); auto& c=doc.current();
        Name s=prompt(hwnd,cmd==Pin?L"Pivot in layer pixels":L"Draw order",
            cmd==Pin?L"X   Y   (uses current Move scope)":L"Depth from -99 to 99 (uses Move scope)",
            cmd==Pin?num(c.pinX)+L" "+num(c.pinY):num(c.depth));
        if(s.empty()) return;
        int x=0,y=0; std::wistringstream in(s);
        require((in>>x) && (cmd==Pin?bool(in>>y) && abs(double(x))<=8192 && abs(double(y))<=8192:abs(double(x))<=99),"Invalid coordinates or depth.");
        edit([&]{
            for(int i=0;i<doc.clip().count*8;i++) {
                if((scope<2 && i%8!=doc.dir)||(scope==0 && i/8!=doc.frame)) continue;
                auto& item=l.clips[doc.motion][i];
                if(cmd==Pin){item.pinX=x;item.pinY=y;}else item.depth=x;
            }
        });break;
    }
    case AutoDepth:edit([&]{l.turnBehind=!l.turnBehind;});break;
    case Tint:case RemoveTint:edit([&]{l.tint=cmd==Tint?ink:0;});break;
    case Shuffle:edit([&]{p.randomize(GetTickCount());});mode=Preview::Outfit;break;
    case Kit:case MakeVariant:
        edit([&]{if(cmd==Kit)p.kit();else p.variant(doc.layer,ink);doc.layer=int(p.layers.size())-(cmd==Kit?4:1);});
        mode=Preview::Outfit;reveal();break;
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
            for(int i=0;i<int(p.layers.size());++i) if(p.layers[i].group==l.group)
                p.equip(i,show);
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
    case ResetLayout:swapDocks=false;libraryW=inspectorW=timelineH=0;resetView();break;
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
