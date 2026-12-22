#include "model.h"
#include <fstream>
#include <iostream>

using namespace cw;
#define CHECK(test) require((test),#test)
int main() try {
    Imaging imaging;
    CHECK(over(0x80FF0000,0xff0000ff)==0xff80007f);
    CHECK(over(0x44ffee33,0)==0x44ffee33);
    CHECK(over(0,0x81223344)==0x81223344);
    auto p=blank(8,8,3);
    Image strip(24,8);
    strip.put(8,0,0x88ff0088);
    p.importLayer(strip,L"Sheet",0,1);
    CHECK(p.compose(0,1,1).get(0,0)==0x88ff0088);
    CHECK(!p.compose(0,1,0).get(0,0));
    p.changeFrame(0,1,1,true);
    auto& c=cel(p,1,0,2,1);
    c.x=-1;
    stroke(c.edit(8,8),1,0,4,4,0xffabcdef);
    CHECK(p.compose(0,2,1).get(0,0)==0xffabcdef);
    CHECK(p.compose(0,1,1).get(0,0)==0x88ff0088);
    p.swapFrame(0,1,2);
    CHECK(p.compose(0,1,1).get(0,0)==0xffabcdef);
    p.changeFrame(0,1,-1);
    CHECK(p.compose(0,1,1).get(0,0)==0x88ff0088);
    fill(cel(p,0,0,0,0).edit(8,8),1,1,0x80aa33ff);
    p.addClip({L"Test Ω",3,10},0);
    save(p,L"sample.celw");
    auto q=load(L"sample.celw");
    CHECK(q.motions[1].name==L"Test Ω");
    auto pixels=p.sheet(1);
    CHECK(q.sheet(1).px==pixels.px);
    CHECK(q.sheet(0,1).px==strip.px);
    png(pixels,L"pixels.png");
    CHECK(readImage(L"pixels.png").px==pixels.px);
    auto invalid=[](auto action) {
        try { action(); } catch(const std::runtime_error&) { return true; }
        return false;
    };
    CHECK(invalid([&]{ p.importLayer(Image(12,8),L"Bad",0,0); }));
    CHECK(invalid([&]{ p.changeFrame(0,-1,-1); }));
    CHECK(invalid([&]{ load(L"pixels.png"); }));
    std::filesystem::resize_file(L"sample.celw",60);
    CHECK(invalid([&]{ load(L"sample.celw"); }));
    CHECK(invalid([&]{ blank(0,1); }));
    Project tween=blank(12,16,5);
    Image full(60,128);
    full.put(12,32,0xff333344);
    tween.replaceArt(full,0,0,0,0);
    Image updated(60,16);
    updated.put(12,1,0xffabcabc);
    tween.replaceArt(updated,0,0,1,0);
    CHECK(tween.compose(0,1,1).get(0,1)==0xffabcabc);
    CHECK(tween.compose(0,1,2).get(0,0)==0xff333344);
    Image single(12,16);
    single.put(3,4,0xff121212);
    tween.replaceArt(single,0,0,2,2);
    CHECK(tween.compose(0,2,2).get(3,4)==0xff121212);
    CHECK(tween.compose(0,1,2).get(0,0)==0xff333344);
    cel(tween,0,0,4,2).x=8;
    cel(tween,0,0,4,2).y=-6;
    tween.tween(0,0,2);
    CHECK(tween.compose(0,2,2).get(7,1)==0xff121212);
    CHECK(cel(tween,0,0,3,2).x==6 && cel(tween,0,0,3,3).x==0);
    auto sample=example();
    auto sheet=sample.sheet(0);
    png(sheet,L"run.png");
    animation(sample,0,1,L"run.apng");
    CHECK(readImage(L"run.apng").px==sample.compose(0,0,1).px);
    for (int layer=1;layer<=4;layer++) {
        sample.layers[layer].visible=false;
        auto changed=sample.sheet(0);
        for (int y=0;y<8;y++) for(int x=0;x<8;x++) {
            bool diff=false;
            for(int i=0;i<128 && !diff;i++) for(int j=0;j<128;j++)
                if(changed.get(x*128+i,y*128+j)!=sheet.get(x*128+i,y*128+j)) { diff=true; break; }
            CHECK(diff);
        }
        sample.layers[layer].visible=true;
    }
    CHECK(sample.sheet(0).px==sheet.px);
    save(sample,L"Kite.celw");
    CHECK(load(L"Kite.celw").sheet(0).px==sheet.px);
    std::cout<<"PASS composition, cel independence, frame edits, imports, I/O and rejection tests\n";
    return 0;
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
