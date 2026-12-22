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
    std::cout<<"PASS composition, cel independence, frame edits, imports, I/O and rejection tests\n";
    return 0;
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
