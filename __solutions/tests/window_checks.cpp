#include "editor.h"
#include <iostream>
#include <chrono>
using namespace cw;
#define CHECK(test) require((test),#test)
static void capture(Editor& e,int w,int h,const wchar_t* path) {
    RECT r{0,0,w,h};
    AdjustWindowRectExForDpi(&r,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForWindow(e.hwnd));
    SetWindowPos(e.hwnd,nullptr,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    GetClientRect(e.hwnd,&r); w=r.right;h=r.bottom;
    HDC dc=CreateCompatibleDC(nullptr);
    BITMAPINFO info{};
    info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth=w; info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
    void* bits=nullptr;
    auto bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
    auto old=SelectObject(dc,bitmap);
    auto start=std::chrono::steady_clock::now();
    SendMessageW(e.hwnd,WM_PRINTCLIENT,WPARAM(dc),0);
    GdiFlush();
    std::cout<<"Paint "<<w<<" x "<<h<<" in "<<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
    Image screen(w,h);
    std::memcpy(screen.px.data(),bits,w*h*4);
    for(auto& pixel:screen.px) pixel|=0xff000000;
    png(screen,path);
    SelectObject(dc,old); DeleteObject(bitmap); DeleteDC(dc);
}
int main() try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Imaging imaging;
    Editor e;
    HWND hwnd=createWindow(e,1400,930);
    CHECK(GetClassLongPtrW(hwnd,GCLP_HICON)!=0);
    e.newDoc(example());
    int dpi=int(GetDpiForWindow(hwnd));
    auto px=[&](int i){return MulDiv(i,dpi,96);};
    auto locate=[&](int id) {
        for(const auto& a:e.hot) if(a.id==id) return a.box;
        throw std::runtime_error("Missing control");
    };
    auto click=[&](int id){
        auto b=locate(id);
        LPARAM xy=MAKELPARAM(px(b.cx()),px(b.cy()));
        CHECK(e.hit(b.cx(),b.cy())==id);
        SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,xy);
        SendMessageW(hwnd,WM_LBUTTONUP,0,xy);
    };
    capture(e,px(1380),px(880),L"studio.png");
    LPARAM center=MAKELPARAM(px(e.art.cx()),px(e.art.cy()));
    SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,center);
    SendMessageW(hwnd,WM_LBUTTONUP,0,center);
    CHECK(e.saved==e.doc.version && !e.playing && e.past.empty());
    click(Play);
    auto before=e.preview(0,1).px;
    click(Toggle+4);
    CHECK(e.playing && !e.doc.track().visible && before!=e.preview(0,1).px);
    e.lastTick=GetTickCount64()-85; SendMessageW(hwnd,WM_TIMER,1,0);
    CHECK(e.doc.frame==1);
    click(Toggle+4); CHECK(before==e.preview(0,1).px && e.doc.frame==1);
    click(SetFrame+3); CHECK(!e.playing && e.doc.frame==3);
    click(Direction+2); CHECK(e.doc.dir==2);
    click(SetLayer+3); click(Scope+1);
    CHECK(e.scope==1 && e.doc.layer==3);
    // Keep physical modifiers pressed in other apps out of the test thread's input queue.
    BYTE state[256]{};
    SetKeyboardState(state);
    SendMessageW(hwnd,WM_KEYDOWN,VK_RIGHT,0);
    CHECK(cel(e.doc.p,3,0,0,2).x==1 && cel(e.doc.p,3,0,7,2).x==1 && cel(e.doc.p,3,0,3,0).x==0);
    e.execute(Undo); CHECK(e.doc.current().x==0);
    e.execute(Redo); CHECK(e.doc.current().x==1);
    click(Reset); CHECK(e.doc.current().x==0);
    click(SetMotion+1); CHECK(e.doc.clip().name==L"Walk");
    click(DupFrame); CHECK(e.doc.clip().count==9);
    e.execute(DelFrame); CHECK(e.doc.clip().count==8);
    click(View+1); capture(e,px(1150),px(730),L"grid.png");
    click(Cell+e.doc.frame*8+3); CHECK(e.view==0 && e.doc.dir==3);
    click(View+2); capture(e,px(1100),px(694),L"sheet.png");
    click(Cell+2*8+1); CHECK(e.doc.frame==2 && e.doc.dir==1);
    click(Swatch+2);
    capture(e,px(970),px(650),L"compact.png");
    auto x=e.art.x+e.art.w/2+1, y=e.art.y+e.art.h/2+1;
    auto xy=MAKELPARAM(px(x),px(y));
    SendMessageW(hwnd,WM_LBUTTONDOWN,MK_LBUTTON,xy);
    SendMessageW(hwnd,WM_LBUTTONUP,0,xy);
    CHECK(e.doc.current().art->get(64,64)==e.ink);
    e.file=L"edited.celw"; CHECK(e.write(false));
    auto after=e.doc.p.sheet(1).px;
    e.newDoc(blank(16,16)); e.openFile(L"edited.celw");
    CHECK(e.doc.p.sheet(1).px==after && e.saved==e.doc.version);
    png(e.doc.p.sheet(0),L"import.png");
    e.importFile(L"import.png");
    CHECK(e.doc.p.layers.size()==6 && e.doc.p.sheet(0,-1,5).px==e.doc.p.sheet(0).px);
    e.execute(Undo);
    CHECK(e.doc.p.layers.size()==5 && e.saved==e.doc.version);
    e.newDoc(blank(128,128));
    e.importFile(L"import.png",true);
    CHECK(e.doc.p.layers.size()==1 && e.doc.p.sheet(0).px==readImage(L"import.png").px);
    e.execute(Undo);
    CHECK(!e.doc.current().art);
    e.pause();
    capture(e,px(1000),px(680),L"blank.png");
    click(Play);
    e.execute(Lock); auto version=e.doc.version;
    e.execute(Clear); CHECK(e.doc.version==version);
    e.execute(Lock); e.execute(Shadow); e.execute(Blend+2);
    CHECK(e.doc.track().fx.shadow && e.doc.track().fx.blend==2);
    e.backup(); auto recovered=e.recovery;
    CHECK(load(recovered).layers[0].fx.blend==2); e.clearBackup();
    CHECK(!std::filesystem::exists(recovered));
    e.newDoc(example());
    capture(e,px(1260),px(792),L"studio11.png");
    auto prev=e.doc.p.compose(0,0,1).px;
    auto from=locate(SetFrame),to=locate(SetFrame+2);
    e.press(from.cx(),from.cy(),1); e.move(to.cx(),to.cy()); e.release();
    CHECK(e.doc.frame==2 && e.doc.p.compose(0,2,1).px==prev);
    DestroyWindow(hwnd);
    std::cout<<"PASS live layering, navigation, movement, drawing, undo, save, reopen and import\n";
} catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n'; return 1; }
