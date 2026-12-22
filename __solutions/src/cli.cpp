#include "model.h"
#include <windows.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Data.Json.h>
#include <fstream>
#include <iostream>
#include <sstream>

namespace cw {
using namespace winrt::Windows::Data::Json;
static std::string summary(const Project& p) {
    std::ostringstream s;
    s<<"{\"name\":"<<quotedJson(p.title)<<",\"width\":"<<p.w<<",\"height\":"<<p.h<<",\"motions\":[";
    int i=0;
    for(auto& m:p.motions) s<<(i++?",":"")<<"{\"name\":"<<quotedJson(m.name)<<",\"frames\":"<<m.count<<",\"fps\":"<<m.fps<<"}";
    s<<"],\"layers\":[";i=0;
    for(auto& l:p.layers) s<<(i++?",":"")<<"{\"name\":"<<quotedJson(l.name)<<",\"slot\":"<<quotedJson(l.slot)
        <<",\"visible\":"<<(l.visible?"true":"false")<<"}";
    s<<"],\"outfits\":[";i=0;
    for(auto& l:p.looks) s<<(i++?",":"")<<quotedJson(l.name);
    return s.str()+"]}";
}
static Path safePath(const Name& source,bool output) {
    require(!source.empty() && source.size()<2048 && !source.starts_with(L"\\\\") && !source.starts_with(L"//"),
        "Choose a local path.");
    Path path=std::filesystem::absolute(source);
    require(path.relative_path().wstring().find(L':')==Name::npos,"Invalid path.");
    if(output) require(!std::filesystem::exists(path),"Choose a new output path.");
    else require(path.extension()==L".celw" && std::filesystem::is_regular_file(path),"Expected a .celw file.");
    return path;
}
static std::string command(Name op,Name input,Name output,Name format,int m,int d,int f,const std::string& steps={}) {
    Project p;
    if(op==L"example") p=example();
    else if(op==L"new") p=blank(m,d,f);
    else p=load(safePath(input,false));
    if(op==L"inspect")return summary(p);
    auto path=safePath(output,true);
    if(op==L"export") {
        require(m>=0 && m<int(p.motions.size()) && d>=0 && d<8 && f>=0 && f<p.motions[m].count,"Invalid motion, direction or frame index.");
        if(format==L"sheet"||format==L"strip"||format==L"frame"){
            require(path.extension()==L".png","Use .png for a frame or sheet.");
            png(format==L"frame"?p.compose(m,f,d):p.sheet(m,format==L"sheet"?-1:d),path);
        } else if(format==L"animation") {
            require(path.extension()==L".apng","Use .apng for animation.");animation(p,m,d,path);
        } else {
            const Name names[]={L"atlas",L"unity",L"godot",L"gamemaker",L"rpg",L"batch"};
            auto it=std::find(std::begin(names),std::end(names),format);
            require(it!=std::end(names),"Unknown export format.");
            gameExport(p,m,path,Preset(it-std::begin(names)));
        }
    } else {
        require(path.extension()==L".celw","Use a .celw output file.");
        if(op==L"apply")applyRecipe(p,steps);
        else require(op==L"example"||op==L"new","Unknown command.");
        save(p,path);
    }
    return "{\"output\":"+quotedJson(path.wstring())+"}";
}
static constexpr auto tools=R"JSON({"tools":[
{"name":"celweave_inspect","description":"Read a local CelWeave project. All indices are zero based.","inputSchema":{"type":"object","properties":{"input":{"type":"string"}},"required":["input"]}},
{"name":"celweave_example","description":"Create an editable Kite sample at a new .celw path.","inputSchema":{"type":"object","properties":{"output":{"type":"string"}},"required":["output"]}},
{"name":"celweave_apply","description":"Transform a project to a new path. Steps use op with fps, scene, preset, outfit, layer, motion, pixel, move, key, kit, wing, lock, event, effects, random or visible. Layer 0 is the base.","inputSchema":{"type":"object","properties":{"input":{"type":"string"},"output":{"type":"string"},"steps":{"type":"array","items":{"type":"object"}}},"required":["input","output","steps"]}},
{"name":"celweave_export","description":"Render a project to a new file or directory. Directions begin at south, then southeast.","inputSchema":{"type":"object","properties":{"input":{"type":"string"},"output":{"type":"string"},"format":{"type":"string","enum":["sheet","strip","frame","animation","atlas","unity","godot","gamemaker","rpg","batch"]},"motion":{"type":"integer"},"direction":{"type":"integer"},"frame":{"type":"integer"}},"required":["input","output","format"]}}
]})JSON";
static void rpc() {
    std::string line;
    while(std::getline(std::cin,line)) {
        std::string id="null";
        bool parsed=false;
        auto send=[&](std::string key,std::string value){
            std::string payload="{\"jsonrpc\":\"2.0\",\"id\":"+id+",\""+key+"\":"+value+"}";
            std::erase(payload,'\n');
            std::cout<<payload<<std::endl;
        };
        try {
            require(line.size()<1048576,"Request too large.");
            auto request=JsonObject::Parse(wide(line));
            parsed=true;
            if(request.GetNamedString(L"jsonrpc",L"")!=L"2.0") {
                send("error",R"({"code":-32600,"message":"Invalid JSON-RPC request"})");continue;
            }
            if(!request.HasKey(L"id"))continue;
            id=utf8(request.GetNamedValue(L"id").Stringify().c_str());
            Name method=request.GetNamedString(L"method").c_str();
            if(method==L"initialize")send("result",R"({"protocolVersion":"2025-06-18","capabilities":{"tools":{}},"serverInfo":{"name":"celweave","version":"2.0.0"}})");
            else if(method==L"ping")send("result","{}");
            else if(method==L"tools/list")send("result",tools);
            else if(method==L"tools/call") {
                auto params=request.GetNamedObject(L"params");
                Name key=params.GetNamedString(L"name").c_str();
                require(key==L"celweave_inspect"||key==L"celweave_export"||key==L"celweave_apply"||key==L"celweave_example","Unknown tool.");
                auto a=params.GetNamedObject(L"arguments");
                auto get=[&](const wchar_t* k){return Name(a.GetNamedString(k,L"").c_str());};
                auto index=[&](const wchar_t* k) {
                    double n=a.GetNamedNumber(k,0);require(n>=0 && n<=512 && n==int(n),"Invalid index.");return int(n);
                };
                auto result=command(key.substr(9),get(L"input"),get(L"output"),get(L"format"),index(L"motion"),index(L"direction"),index(L"frame"),utf8(a.Stringify().c_str()));
                send("result","{\"content\":[{\"type\":\"text\",\"text\":"+quotedJson(wide(result))+"}]}");
            } else send("error",R"({"code":-32601,"message":"Method not found"})");
        } catch(const winrt::hresult_error&) {
            send("error",parsed?R"({"code":-32600,"message":"Invalid JSON-RPC request"})":R"({"code":-32700,"message":"Parse error"})");
        }
        catch(const std::exception& e) {
            send("result","{\"isError\":true,\"content\":[{\"type\":\"text\",\"text\":"+quotedJson(wide(e.what()))+"}]}");
        }
    }
}
}
int wmain(int argc,wchar_t** argv) try {
    using namespace cw;
    winrt::init_apartment();
    Imaging imaging;
    Name op=argc>=2?argv[1]:L"--help";
    if(op==L"mcp"){rpc();return 0;}
    if(op==L"--help") {
        std::cout<<"CelWeaveCmd example OUT.celw | new OUT.celw WIDTH HEIGHT FRAMES | inspect FILE.celw | apply IN.celw OUT.celw RECIPE | export IN.celw OUT FORMAT [MOTION DIRECTION FRAME] | mcp\n";
        return 0;
    }
    bool create=op==L"new"||op==L"example";
    require(argc>=(op==L"new"?6:op==L"apply"||op==L"export"?5:3),"See --help for usage.");
    std::string recipe;
    if(op==L"apply") {
        Path path=argv[4];
        require(std::filesystem::file_size(path)<=1048576,"Extension too large.");
        std::ifstream in(path,std::ios::binary);recipe.assign(std::istreambuf_iterator<char>(in),{});
    }
    int start=op==L"new"?3:5;
    auto get=[&](int i){
        if(argc<=start+i)return 0;
        size_t n=0;int number=std::stoi(argv[start+i],&n);
        require(n==wcslen(argv[start+i]),"Invalid integer argument.");
        return number;
    };
    std::cout<<command(op,argv[2],create?argv[2]:argc>3?argv[3]:L"",argc>4?argv[4]:L"",get(0),get(1),get(2),recipe)<<'\n';
    return 0;
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
  catch(...) {std::cerr<<"CelWeaveCmd failed.\n";return 1;}
