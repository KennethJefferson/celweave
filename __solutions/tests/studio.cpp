#include "model.h"
#include <iostream>
using namespace cw;
#define CHECK(expr) require((expr),#expr)
int main() try {
    Imaging imaging;
    auto p=blank(12,12,4);
    cel(p,0,0,0,0).edit(12,12).put(4,4,0xff808080);
    p.addLayer(L"Top");
    auto& l=p.layers[1];
    auto& art=cel(p,1,0,0,0).edit(12,12);
    art.put(4,4,0xff808080); art.put(5,4,0xff123456);
    l.fx.clip=true; l.fx.blend=1;
    CHECK(p.compose(0,0,0).get(4,4)==0xff404040);
    CHECK(p.compose(0,0,0).get(5,4)==0);
    l.fx.blend=2; CHECK(p.compose(0,0,0).get(4,4)==0xffc0c0c0);
    l.fx.blend=4; CHECK(p.compose(0,0,0).get(4,4)==0xffffffff);
    l.fx={}; l.fx.outline=1; l.group=L"Gear"; l.locked=true;
    CHECK(p.compose(0,0,0).get(3,4)==0xff151123);
    p.linkFrames(1,0,0,0);
    auto snapshot=p;
    cel(p,1,0,2,0).edit(12,12).put(0,0,0xff445566);
    p.propagate(1,0,2,0);
    CHECK(cel(p,1,0,1,0).art->get(0,0)==0xff445566 && !cel(snapshot,1,0,0,0).art->get(0,0));
    save(p,L"studio.celw");
    auto q=load(L"studio.celw");
    CHECK(q.layers[1].locked && q.layers[1].group==L"Gear" && q.sheet(0).px==p.sheet(0).px);
    if(std::filesystem::exists(L"../dist/Examples/Kite.celw")) CHECK(load(L"../dist/Examples/Kite.celw").motions.size()==4);
    std::cout<<"PASS production workflows\n";
} catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n'; return 1; }
