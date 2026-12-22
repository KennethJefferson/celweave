#include "editor.h"
#include <shellapi.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <sstream>
#include <fstream>

namespace cw {
namespace {
void newWindow(HWND owner,const Path& project) {
    auto program=home()/L"CelWeave.exe";
    Name args=L"\""+project.wstring()+L"\"";
    require(INT_PTR(ShellExecuteW(owner,L"open",program.c_str(),args.c_str(),home().c_str(),SW_SHOWNORMAL))>32,
            "Could not start a new editor.");
}
constexpr int keyMap[]={Play,Prev,Next,Lines,Onion,Fit,Undo,Redo,AssetBrowser,Playground,AnimateKey,Lock};
}
void Editor::eventSound(const Name& evt) {
    if(!sound || evt.empty() || evt.find_first_not_of(L"0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_- ")!=Name::npos) return;
    auto path=home()/L"Sounds"/(evt+L".wav");
    if(std::filesystem::exists(path)) PlaySoundW(path.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NODEFAULT);
}
void Editor::loadKeys() {
    auto settings=home()/L"Shortcuts.ini";
    for(int i=0;i<26;i++) {
        int v=GetPrivateProfileIntW(L"Keys",Name(1,wchar_t('A'+i)).c_str(),0,settings.c_str());
        shortcuts[i]=(v>0 && v<=int(std::size(keyMap)))?keyMap[v-1]:0;
    }
}
void Editor::libraryPage(int target) {
    page=std::clamp(target,0,std::max(0,(int(assets.size())-1)/9));
    tiles.clear();
    for(int i=page*9;i<std::min(int(assets.size()),page*9+9);i++) {
        auto& path=assets[i];
        try {
            auto im=path.extension()==L".celw"?load(path).compose(0,0,1):readImage(path);
            double scale=128./std::max(im.w,im.h);
            tiles.push_back(pixelize(im,std::max(1,int(im.w*scale)),std::max(1,int(im.h*scale)),false));
        }catch(...) {tiles.emplace_back(1,1);}
    }
    redraw();
}
void Editor::workspace(int id) {
    if(id>=PluginRun && id<PluginRun+int(plugins.size())) {
        auto path=plugins[id-PluginRun];
        require(std::filesystem::file_size(path)<1024*1024,"The extension exceeds 1 MiB.");
        std::ifstream f(path,std::ios::binary);
        std::string json{std::istreambuf_iterator<char>(f),{}};
        edit([&]{ applyRecipe(doc.p,json); });
        message(L"Extension applied");return;
    }
    if(id>=AssetOpen && id<AssetOpen+int(tiles.size())) {
        auto path=assets.at(page*9+id-AssetOpen);
        if(path.extension()==L".celw") newWindow(hwnd,path); else importFile(path);
        browsing=false;tiles.clear();return;
    }
    switch(id) {
    case Workspace:case PluginList:menu(id);break;
    case SwapDocks:swapDocks=!swapDocks;break;
    case Audio:sound=!sound;break;
    case KeysEdit:{
        auto s=prompt(hwnd,L"Letter and action number · 0 resets",L"A–Z + number (see guide). E.g. X 11",L"X 11");
        if(s.empty())break;
        std::wistringstream in(s);wchar_t key;int i;
        require((in>>key>>i)&&i>=0&&i<=int(std::size(keyMap)),"Use one letter and an action from 0 to 12.");
        key=wchar_t(towupper(key));require(key>='A' && key<='Z',"Choose a letter A–Z.");
        require(WritePrivateProfileStringW(L"Keys",Name(1,key).c_str(),num(i).c_str(),(home()/L"Shortcuts.ini").c_str())!=0,"Cannot save shortcut.");
        loadKeys();break;
    }
    case SceneEdit:{
        auto a=doc.clip().scene;
        auto s=prompt(hwnd,L"Motion scene",L"Pan X  Y   Light%   Sparks   Bloom%",
            num(a.panX)+L" "+num(a.panY)+L" "+num(a.light)+L" "+num(a.particles)+L" "+num(a.bloom));
        if(s.empty())break;
        std::wistringstream in(s);
        require((in>>a.panX>>a.panY>>a.light>>a.particles>>a.bloom)
            && abs(double(a.panX))<=2048 && abs(double(a.panY))<=2048 && a.light>=0&&a.light<=100&&
            a.particles>=0&&a.particles<=200 && a.bloom>=0&&a.bloom<=100,"Use pan up to 2048, up to 200 sparks and percentages from 0 to 100.");
        edit([&]{doc.clip().scene=a;});break;
    }
    case Parallax:{
        auto s=prompt(hwnd,L"Parallax",L"Layer camera movement (0–300%)",num(doc.track().parallax));
        if(s.empty())break;
        int v;std::wistringstream in(s);require((in>>v)&&v>=0&&v<=300,"Use 0 to 300 percent.");
        edit([&]{doc.track().parallax=v;});break;
    }
    case AssetBrowser:{
        if(browsing){browsing=false;tiles.clear();break;}
        pause();assets.clear();
        std::vector<Path> dirs{home()/L"Library",home()/L"Examples"};
        if(!file.empty())dirs.push_back(file.parent_path());
        for(auto& dir:dirs) if(std::filesystem::is_directory(dir))
            for(auto& item:std::filesystem::directory_iterator(dir)) {
                if(!item.is_regular_file())continue;
                auto ext=item.path().extension();
                if(ext==L".celw" || ext==L".png") assets.push_back(item.path());
            }
        std::sort(assets.begin(),assets.end());
        assets.erase(std::unique(assets.begin(),assets.end()),assets.end());
        libraryPage(0);browsing=true;break;
    }
    case BrowserBack:case BrowserNext:libraryPage(page+(id==BrowserNext?1:-1));break;
    case OpenWindow:case AddAsset:{
        wchar_t path[4096]{};
        OPENFILENAMEW of{};
        of.lStructSize=sizeof(of);of.hwndOwner=hwnd;of.lpstrFile=path;of.nMaxFile=4096;
        of.lpstrFilter=id==OpenWindow?L"Project\0*.celw\0":L"Projects and art\0*.celw;*.png\0";
        of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
        if(!GetOpenFileNameW(&of))return;
        if(!_wcsicmp(Path(path).extension().c_str(),L".celw"))newWindow(hwnd,path);
        else importFile(path);
        browsing=false;tiles.clear();break;
    }
    }
}
}
