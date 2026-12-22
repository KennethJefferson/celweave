#include "editor.h"
#include <shellapi.h>
#include <dwmapi.h>
#include <cmath>

namespace cw {
LRESULT CALLBACK procedure(HWND window,UINT msg,WPARAM wp,LPARAM lp) {
    auto* e=reinterpret_cast<Editor*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(msg==WM_NCCREATE) {
        e=static_cast<Editor*>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams);
        e->hwnd=window;
        SetWindowLongPtrW(window,GWLP_USERDATA,LONG_PTR(e));
    }
    if(!e) return DefWindowProcW(window,msg,wp,lp);
    auto x=[&]{return int(GET_X_LPARAM(lp)/e->dpi);};
    auto y=[&]{return int(GET_Y_LPARAM(lp)/e->dpi);};
    try {
        switch(msg) {
        case WM_CREATE: {
            BOOL dark=TRUE;
            DwmSetWindowAttribute(window,20,&dark,sizeof(dark));
            e->loadKeys(); DragAcceptFiles(window,TRUE); SetTimer(window,1,15,nullptr);
            return 0;
        }
        case WM_ERASEBKGND:return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC dc=BeginPaint(window,&ps);
            try { e->paint(dc); } catch(...) { EndPaint(window,&ps); throw; }
            EndPaint(window,&ps); return 0;
        }
        case WM_PRINTCLIENT: e->paint(HDC(wp)); return 0;
        case WM_GETMINMAXINFO: {
            auto* limits=reinterpret_cast<MINMAXINFO*>(lp);
            int dpi=GetDpiForWindow(window);
            MONITORINFO info{};
            info.cbSize=sizeof(info);
            GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&info);
            limits->ptMinTrackSize={std::min<LONG>(MulDiv(980,dpi,96),info.rcWork.right-info.rcWork.left),
                std::min<LONG>(MulDiv(700,dpi,96),info.rcWork.bottom-info.rcWork.top)};
            return 0;
        }
        case WM_DPICHANGED: {
            auto r=*reinterpret_cast<RECT*>(lp);
            SetWindowPos(window,nullptr,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_NOZORDER|SWP_NOACTIVATE);
            return 0;
        }
        case WM_SIZE:e->redraw();return 0;
        case WM_TIMER: if(!e->doc.p.layers.empty() && IsWindowEnabled(window)) e->tick();return 0;
        case WM_SETCURSOR:
            if(LOWORD(lp)==HTCLIENT) {
                auto cursor=IDC_ARROW;
                if(e->active==DockLayers||e->active==DockMotions) cursor=IDC_SIZEALL;
                else if(e->hover==ResizeLibrary || e->hover==ResizeInspector) cursor=IDC_SIZEWE;
                else if(e->hover==ResizeTimeline) cursor=IDC_SIZENS;
                else if(e->active==Center) cursor=IDC_SIZEALL;
                else if(e->hover==Surface) cursor=e->tool==Move||e->tool==Pan?IDC_SIZEALL:IDC_CROSS;
                else if(e->hover) cursor=IDC_HAND;
                SetCursor(LoadCursorW(nullptr,cursor)); return TRUE;
            }
            break;
        case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:
            e->press(x(),y(),msg==WM_LBUTTONDOWN?1:msg==WM_RBUTTONDOWN?2:3); return 0;
        case WM_LBUTTONUP:case WM_MBUTTONUP:case WM_CAPTURECHANGED:e->release();return 0;
        case WM_MOUSEMOVE: {
            TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,window,0};
            TrackMouseEvent(&track); e->move(x(),y());return 0;
        }
        case WM_MOUSELEAVE:e->hover=0;e->redraw();return 0;
        case WM_MOUSEWHEEL:e->scroll(GET_WHEEL_DELTA_WPARAM(wp)>0?1:-1);return 0;
        case WM_KILLFOCUS: std::fill_n(e->held,256,false);break;
        case WM_KEYUP: if(e->playtest) e->gameKey(int(wp),false); return 0;
        case WM_KEYDOWN:
            if(e->playtest) e->gameKey(int(wp),true);
            else e->keys(int(wp));
            return 0;
        case WM_DROPFILES: {
            if(e->playtest||e->active) { DragFinish(HDROP(wp));return 0; }
            auto drop=HDROP(wp);
            wchar_t filename[4096]{};
            DragQueryFileW(drop,0,filename,4096);
            auto n=DragQueryFileW(drop,0xffffffff,nullptr,0);
            DragFinish(drop);
            require(n==1,"Drop one project or layer at a time.");
            Path file(filename);
            if(!_wcsicmp(file.extension().c_str(),L".celw")) e->openFile(file);
            else e->importFile(file);
            return 0;
        }
        case WM_CLOSE:if(e->mayClose()) { if(e->progress)e->progress->stop=true; e->clearBackup(); DestroyWindow(window); }return 0;
        case WM_DESTROY:KillTimer(window,1); PostQuitMessage(0);return 0;
        }
    } catch(const std::exception& err) {
        e->release(); e->error(err); return 0;
    }
    return DefWindowProcW(window,msg,wp,lp);
}
HWND createWindow(Editor& e,int w,int h) {
    WNDCLASSW wc{};
    wc.style=CS_HREDRAW|CS_VREDRAW;
    wc.lpfnWndProc=procedure; wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName=L"CelWeaveEditor";
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
    wc.hIcon=LoadIconW(wc.hInstance,MAKEINTRESOURCEW(2));
    RegisterClassW(&wc);
    RECT bounds{};
    SystemParametersInfoW(SPI_GETWORKAREA,0,&bounds,0);
    int dpi=GetDpiForSystem();
    int width=std::min(MulDiv(w,dpi,96),int(bounds.right-bounds.left));
    int height=std::min(MulDiv(h,dpi,96),int(bounds.bottom-bounds.top));
    auto window=CreateWindowExW(0,wc.lpszClassName,L"CelWeave",WS_OVERLAPPEDWINDOW,
        bounds.left+(bounds.right-bounds.left-width)/2,bounds.top+(bounds.bottom-bounds.top-height)/2,
        width,height,nullptr,nullptr,wc.hInstance,&e);
    require(window!=nullptr,"Cannot create editor window.");
    return window;
}
}
