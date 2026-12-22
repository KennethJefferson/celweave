#pragma once
#include "model.h"
#include "assist.h"
#include <future>
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <gdiplus.h>
#include <functional>
#include <deque>
#include <optional>

namespace cw {
struct Rect {
    int x=0,y=0,w=0,h=0;
    int cx() const { return x+w/2; }
    int cy() const { return y+h/2; }
    bool has(int px,int py) const { return px>=x && py>=y && px<x+w && py<y+h; }
};
enum Cmd {
    No, FileMenu, EditMenu, NewDoc, Open, Save, SaveAs, Sample, ExportMenu,
    ExportPose, ExportStrip, ExportAll, ExportPart, ExportAnimation, Import, Undo, Redo, Rename,
    Play, Prev, Next, Speed, NewFrame, DupFrame, DelFrame, Earlier, Later, FrameMenu,
    NewClip, CopyClip, DelClip, RenameClip, ClipMenu, NewLayer, CopyLayer, DelLayer, RenameLayer,
    Up, Down, LayerMenu, Clear, Copy, Paste, Reset, PickColor, Opacity, Center,
    ZoomIn, ZoomOut, Fit, Lines, Onion, Surface, Help, BrushSize, Mirror, Quit, Replace, Tween,
    SetFrame=100, SetLayer=200, Toggle=300, SetMotion=400, Direction=500, Mode=600, View=700,
    Tool=800, Swatch=900, Scope=1000, ChooseFPS=1100, Cell=2000
};
enum StudioCmd {
    Studio=3000, FX, Lock, Group, GroupEye, ClipBelow, Outline, Shadow, Glow, Brightness,
    ClearFX, Link, ResizeLibrary, ResizeInspector, ResizeTimeline, ResetLayout, Recover, AutoSave,
    Blend=3100, Closet=3200,Slot, Pin, ParentLayer, Depth, AutoDepth, SaveLook,
    Shuffle, Tint, RemoveTint, MakeVariant, Kit, LookList=3300, AttachList=3400,
    Rig=3500, Joint, AnimateKey, DeleteKey, Curve, Spring, IK, SwitchElbow, Bones, Wings, Mix, Graph, MeshEdit, MeshClear, DragTip, DragBox, SizeBox, DragHand, MeshPoint=3550, CurvePoint=3600,
    Game=3700,Playground,HitBox,Signal,Weapon,ShowBounds,StateMap,GameFiles,ExportPreset=3800,
    Assist=3900, CancelJob, FitAll, Port, Seed, Checkpoint, AiTask=4000,
    Workspace=4200, AssetBrowser, OpenWindow, AddAsset, SceneEdit, Parallax, PluginList, KeysEdit, SwapDocks, Audio, BrowserBack, BrowserNext,
    DockMotions, DockLayers,
    AssetOpen=4300, PluginRun=4400
};
Name prompt(HWND owner,Name title,Name label,Name value=L"");
Path home();
enum ToolKind { Move, Pen, Eraser, Bucket, Picker, Pan };
struct Hot { Rect box; int id; Name tip; };
struct Document {
    Project p;
    int motion=0,layer=0,frame=0,dir=1;
    uint64_t version=0;
    Motion& clip() { return p.motions[motion]; }
    Layer& track() { return p.layers[layer]; }
    Cel& current() { return cel(p,layer,motion,frame,dir); }
};
struct Editor {
    HWND hwnd=nullptr;
    Document doc;
    Path file;
    uint64_t serial=0, saved=0, lastTick=0, toastUntil=0,hoverSince=0;
    uint64_t subframe=0;
    int width=0,height=0, mx=-1,my=-1, hover=0, active=0, focus=0;
    float dpi=1;
    bool playing=true, lines=false,onion=false,keyboard=false;
    int view=0, scope=0, tool=Move, brush=1, layerScroll=0,clipScroll=0;
    double zoom=1;
    int panX=0,panY=0;
    Preview mode=Preview::Outfit;
    Pixel ink=0xffffbd59;
    Rect art,stage,opacity,items,clips;
    int dragX=0,dragY=0,lastX=0,lastY=0;
    std::optional<Cel> clipboard;
    int copyW=0,copyH=0;
    std::deque<Document> past,future;
    std::vector<Hot> hot;
    Name notice;
    std::vector<Image> cache;
    uint64_t cacheVer=~0ull;
    int cacheLayer=-1,cacheClip=-1;
    Preview cacheMode=Preview::Base;
    std::future<Project> job;
    std::vector<Path> assets,plugins;
    std::vector<Image> tiles;
    bool browsing=false,swapDocks=false,sound=false;
    int page=0; // library thumbnails
    std::array<int,26> shortcuts{};
    void libraryPage(int page);
    void workspace(int id);
    void loadKeys();
    void eventSound(const Name&);
    std::shared_ptr<Operation> progress;
    uint64_t jobVersion=0;
    Request request;
    void startJob(int);
    void finishJob();
    bool bounds=false,playtest=false;
    bool held[256]{};
    int walkX=0,walkY=0,travel=0,actionFrames=0;
    uint64_t lastMove=0;
    Name signal;
    void gameKey(int vk,bool down);
    void simulate(uint64_t now);
    bool showMesh=false;
    bool bones=false,elbowUp=false,mix=true,graph=false;
    int oldMotion=0,oldFrame=0;
    uint64_t blendUntil=0;
    Rect curveBox;
    int libraryW=0,inspectorW=0,timelineH=0;
    bool autoSave=true;
    Path recovery;
    uint64_t backedUp=0,due=0;
    void backup();
    void clearBackup();
    void studio(int);
    void buildMenu(HMENU,int);
    bool protectedEdit(int cmd);
    void redraw() { InvalidateRect(hwnd,nullptr,FALSE); }
    void message(Name s) { notice=std::move(s); toastUntil=GetTickCount64()+2100; redraw(); }
    void paint(HDC);
    const Image& preview(int f,int d);
    void execute(int cmd);
    void press(int x,int y,int button);
    void move(int x,int y);
    void release();
    void scroll(int n);
    void keys(int vk);
    void tick();
    void edit(const std::function<void()>& fn);
    void commit();
    void adjust(int x,int y);
    void mark(int x,int y);
    void menu(int kind);
    int hit(int x,int y) const;
    void newDoc(Project p,Path name={});
    void openFile(const Path& path);
    void importFile(const Path& path,bool replace=false);
    bool write(bool as);
    bool mayClose();
    void pause() { playing=false; }
    void resetView() { zoom=1; panX=panY=0; }
    void reveal();
    void step(int n);
    void syncTitle();
    void error(const std::exception&);
};
HWND createWindow(Editor&,int w,int h);
inline Name num(int i) { return std::to_wstring(i); }
inline Name dimensions(int w,int h) { return num(w)+L" × "+num(h); }
inline constexpr Pixel palette[] = {
    0xffffeed0,0xffffbc4c,0xfffb774a,0xffdf4555,0xffa03560,0xff573555,
    0xffb6f5de,0xff45d5b4,0xff138491,0xff687bf6,0xff8b5be0,0xff282338
};
}
