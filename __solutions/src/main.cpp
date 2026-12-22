#include "editor.h"
#include <shellapi.h>
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int show) try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    cw::Imaging imaging;
    cw::Editor editor;
    auto window=cw::createWindow(editor,1416,940);
    int count=0;
    auto args=CommandLineToArgvW(GetCommandLineW(),&count);
    cw::Path path;
    if(args && count>=2) path=args[1];
    LocalFree(args);
    if(!path.empty()) {
        try { editor.newDoc(cw::load(path),path); }
        catch(const std::exception& error) { editor.error(error); editor.newDoc(cw::example()); }
    } else editor.newDoc(cw::example());
    ShowWindow(window,show);
    UpdateWindow(window);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
} catch(const std::exception& ex) { MessageBoxA(nullptr,ex.what(),"CelWeave",MB_ICONERROR); return 1; }
