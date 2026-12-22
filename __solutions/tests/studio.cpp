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
    auto kite=example(); auto original=kite.sheet(0).px;
    kite.kit(); CHECK(kite.layers.size()==9 && kite.layers[5].visible && !kite.layers[6].visible);
    auto royal=kite.sheet(0).px; CHECK(royal!=original);
    kite.wear(0); CHECK(kite.sheet(0).px==original);
    kite.wear(3); CHECK(kite.sheet(0).px==royal);
    kite.variant(5,0xff993366); CHECK(kite.layers[9].visible&&!kite.layers[5].visible);
    auto off=kite.offset(9,0,0,1);
    cel(kite,0,0,0,1).x+=4;
    CHECK(kite.offset(9,0,0,1).first==off.first+4);
    kite.randomize(123); save(kite,L"royal.celw");
    CHECK(load(L"royal.celw").sheet(0).px==kite.sheet(0).px);
    auto arm=blank(64,64,5); arm.addLayer(L"Child");
    arm.layers[0].length=20;arm.layers[1].length=20;arm.layers[1].parent=arm.layers[0].uid;
    arm.ik(1,0,0,0,20,20,false);
    auto pose=arm.pose(1,0,0,0);
    CHECK(abs(pose.endX(20)-20)<.001 && abs(pose.endY(20)-20)<.001);
    auto& key=cel(arm,0,0,4,0).key; key.on=true;key.angle=80;
    CHECK(arm.sample(0,0,2,0).angle==40);
    cel(arm,0,0,0,0).key.curve=100;CHECK(arm.sample(0,0,2,0).angle==60);
    kite=example(); kite.rigSample(); kite.layers.back().spring=20;
    CHECK(kite.sheet(0).px!=original);
    save(kite,L"wing.celw");CHECK(load(L"wing.celw").sheet(0).px==kite.sheet(0).px);
    CHECK(dissolve(p.sheet(0),p.sheet(0),128).px==p.sheet(0).px);
    std::cout<<"PASS production workflows\n";
} catch(const std::exception& ex) { std::cerr<<ex.what()<<'\n'; return 1; }
