#include "assist.h"
#include <iostream>
using namespace cw;
int main(int argc,char** argv)try{
    if(argc<2)return 1;
    Imaging imaging;Operation work;
    auto p=blank(16,16,3);
    for(int i=0;i<3;i++) cel(p,0,0,i,0).edit(16,16).put(i+5,6,0xff0088ee);
    p.addLayer(L"Top"); cel(p,1,0,0,0).edit(16,16).put(5,4,0xffffeecc);
    fitOutfit(p,1,0,0,0);
    require(cel(p,1,0,2,0).art->get(7,4)==0xffffeecc,"Clothing did not follow bounds");
    Request r;r.port=std::stoi(argv[1]);r.prompt=L"blue courier"; r.layer=1;
    for(auto kind:{Task::Text,Task::Ref,Task::Directions,Task::Fit,Task::Inpaint,Task::Inbetween,Task::Pixels,Task::Video,Task::Motion}) {
        if(argc<3 && (kind==Task::Video || kind==Task::Motion))continue;
        r.source=kind==Task::Pixels?L"protocol.png":std::filesystem::absolute(L"study.mp4");
        r.kind=kind;
        if(kind==Task::Pixels) png(*cel(p,0,0,0,0).art,r.source);
        auto result=runAssist(p,r,work);
        if(kind==Task::Inbetween)require(result.motions[0].count==4,"No inserted frame");
        else if(kind==Task::Inpaint)require(cel(result,1,0,0,0).art->get(5,4)==0xffffeecc,"Preserved area changed");
        else require(result.layers.size()==3,"Missing generated layer");
        require(work.done==work.total,"Incomplete operation");
    }
    r.kind=Task::Text;r.checkpoint=L"missing";bool rejected=false;
    try {runAssist(p,r,work);}catch(const std::runtime_error&){rejected=true;}
    require(rejected,"Missing checkpoint must be rejected");
    std::cout<<"PASS local image, fit and protocol tests\n";
} catch(const std::exception& e) {std::cerr<<e.what()<<'\n';return 1;}
