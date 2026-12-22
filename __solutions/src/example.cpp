#include "model.h"
#include <cmath>
#include <array>

namespace cw {
namespace {
struct Point { int x,y; };
Point operator+(Point a,Point b) { return {a.x+b.x,a.y+b.y}; }
int ir(double x) { return int(std::round(x)); }
constexpr Pixel ink=0x201831,skin=0xffc394, light=0xffdfad, shade=0xd97768, rose=0xe89075,
    navy=0x34304e,indigo=0x545278,blue=0x797da2, cream=0xffefc4, gold=0xffbf49,
    orange=0xf76a2c,amber=0xca4127,red=0xa13047, ruby=0xe34743, coral=0xff7360,
    leather=0x673344,brown=0xa64c3d,tan=0xeb8752,
    deep=0x18334b,sea=0x106275,jade=0x159998,mint=0x39dac2,ice=0xa7fae0;
enum Part { body,boots,coat,scarf,hair };
struct Brush {
    Image* layers[5];
    Point headPin{};
    int layer=0;
    Point o={0,0};
    // Punch silhouettes through more distant clothing as the limbs cross.
    void dot(int x,int y,Pixel c) {
        x+=o.x; y+=o.y;
        if (!layers[0]->inside(x,y)) return;
        for(int i=layer+1;i<5;++i) layers[i]->put(x,y,0);
        layers[layer]->put(x,y,0xff000000|c);
    }
    void box(int x,int y,int w,int h,Pixel c) {
        for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) dot(i,j,c);
    }
    void oval(int x,int y,int w,int h,Pixel c) {
        for(int j=-h;j<=h;j++) for(int i=-w;i<=w;i++)
            if (i*i*h*h+j*j*w*w<=w*w*h*h+w*h*std::min(w,h)/2) dot(x+i,y+j,c);
    }
    void line(Point a,Point b,Pixel c,int r=0) {
        int n=std::max({1,abs(b.x-a.x),abs(b.y-a.y)});
        for(int i=0;i<=n;i++) {
            int x=a.x+ir((b.x-a.x)*double(i)/n),y=a.y+ir((b.y-a.y)*double(i)/n);
            if (!r) dot(x,y,c); else oval(x,y,r,r,c);
        }
    }
    void poly(Pixel c,std::initializer_list<Point> points) {
        int lo=128,hi=-128;
        for (auto p:points) { lo=std::min(lo,p.y); hi=std::max(hi,p.y); }
        for(int y=lo;y<=hi;y++) {
            int xs[48],n=0;
            Point a=*(points.end()-1);
            for(Point b:points) {
                if ((a.y>y)!=(b.y>y)) xs[n++]=a.x+ir((b.x-a.x)*double(y-a.y)/(b.y-a.y));
                a=b;
            }
            std::sort(xs,xs+n);
            for(int i=1;i<n;i+=2) box(xs[i-1],y,xs[i]-xs[i-1]+1,1,c);
        }
        Point a=*(points.end()-1);
        for(auto b:points) { line(a,b,c); a=b; }
    }
    void tube(Point a,Point b,int r,Pixel low,Pixel mid,Pixel high) {
        line(a,b,ink,r+1); line(a,b,low,r);
        line(a+Point{1,-1},b+Point{1,-1},mid,r-1);
        line(a+Point{1,-r+1},b+Point{1,-r+1},high);
    }
    void head(int view,int flutter,bool blink) {
        bool back=view>=3;
        int side=view==1?5:view==2?10:0;
        layer=body;
        oval(0,-1,16,16,ink); oval(0,-1,15,15,shade);
        oval(1,-2,14,14,skin);
        if (!back) {
            oval(side/2,2,14-side/4,11,ink);
            oval(side/2,2,13-side/4,10,light);
            oval(-10+side/2,4,4,4,ink); oval(-10+side/2,4,3,3,rose);
            box(-11+side/2,3,3,2,shade);
            for(int k:{-1,1}) {
                if (view==2 && k==1) continue;
                int x=(view==2?9:side+k*(view?6:7));
                line({x-2,-2},{x+2,-3},leather);
                if (!blink) {
                    box(x-2,1,5,6,0xfff8df); box(x-1,1,4,6,ink);
                    box(x,4,2,2,0x137580); box(x,6,2,1,mint);
                    box(x-2,0,5,2,ink); dot(x-3,0,ink); box(x,1,2,2,0xffffff);
                } else line({x-2,4},{x+2,4},ink,1);
                box(x-2,8,4,1,rose);
            }
            box(1+side,9,2,1,leather);
        }
        layer=hair;
        // Rounded crown, side locks, swept fringe and a brass star clasp.
        oval(-1,-5,18,15,ink);
        oval(-1,-5,17,14,sea);
        oval(-1,-7,16,11,jade);
        oval(0,-10,14,7,mint);
        poly(ink,{{-15,-12},{-19,-17},{-12,-16},{-13,-20},{-7,-17},{-1,-23},{0,-18},{6,-19},{9,-15}});
        poly(jade,{{-14,-13},{-17,-16},{-11,-15},{-11,-18},{-7,-15},{-2,-21},{-2,-17},{5,-18},{8,-14}});
        line({-9,-14},{2,-15},mint,1);
        if(!back) {
            // Clip the hair away from the face, leaving the forehead and ears visible.
            for(int y=-7;y<=13;y++) for(int x=-18;x<=18;x++) {
                int minX=-12+side/2+std::max(0,3-y)/4;
                if (x>=minX && x<=13+side/2 && y>=-7+abs(x-side)/4)
                    layers[hair]->put(o.x+x,o.y+y,0);
            }
            int f=side/2;
            poly(ink,{{-14,-8},{-6+f,-12},{14,-12},{18,-5},{19,2},{14,-1},{11+f,-5},{9+f,-1},
                      {6+f,-6},{-3+f,1},{-2+f,-5},{-9+f,1},{-10+f,9},{-16,14},{-15,4},{-20,7}});
            poly(sea,{{-14,-9},{-7+f,-12},{13,-12},{17,-6},{18,0},{14,-3},{11+f,-7},{9+f,-3},
                      {6+f,-8},{-2+f,-1},{-1+f,-7},{-10+f,0},{-11+f,8},{-15,12},{-14,2},{-18,5}});
            poly(jade,{{-14,-10},{-8,-14},{9,-15},{15,-10},{17,-3},{13,-7},{10,-10},{8,-7},{6,-10},
                       {f,-4},{1+f,-10},{-12+f,-1},{-13,5},{-13,-2},{-17,1}});
            poly(mint,{{-15,-8},{-10,-14},{3,-16},{10,-15},{14,-11},{5,-12},{-2,-8},{-1,-12},{-8,-7}});
            line({-9,-11},{-5,-12},ice,1); box(-3,-12,3,1,ice); box(6,-13,4,1,ice);
            line({-15,-5},{-14,-1},mint); line({3+f,-8},{f,-5},mint);
            box(-10+f,7,2,4,gold); box(-10+f,8,1,2,cream);
        } else {
            poly(ink,{{-17,-3},{16,-3},{18,11},{13,8},{11,16},{5,11},{1,17},{-4,13},{-12,17},{-12,11},{-19,13}});
            poly(sea,{{-16,-4},{15,-6},{17,9},{12,5},{11,14},{6,9},{1,15},{-4,11},{-11,15},{-11,9},{-17,11}});
            poly(jade,{{-16,-7},{13,-10},{16,-3},{14,5},{11,1},{9,9},{6,6},{2,11},{1,6},{-7,12},{-6,5},{-14,8}});
            line({-10,-10},{6,-12},ice,1);
            line({-9,-7},{-12,1},mint,1); line({4,-8},{2,3},mint);
        }
        int pin=view==4?0:-13;
        oval(pin,-5,5,5,ink); oval(pin,-5,4,4,leather); oval(pin,-5,3,3,amber);
        line({pin-4,-5},{pin+4,-5},gold); line({pin,-9},{pin,-1},gold);
        oval(pin,-5,2,2,gold); box(pin-1,-6,2,2,cream);
        line({pin-2,0},{pin-3-flutter/2,3},gold);
    }
};

void pose(Brush& b,int motion,int frame,int dir) {
    int view=std::min(dir,8-dir);
    double angle=view*3.14159265/4, sx=sin(angle),sy=cos(angle);
    double phase=frame*3.14159265/4;
    bool idle=motion==2,jump=motion==3;
    double stride=motion==0?1.0:motion==1?0.58:0.0;
    double a=cos(phase), wave=sin(phase), lift=jump?std::max(0.,sin(frame*3.14159265/7)):0;
    int bob=idle?ir(wave):jump?ir(4-lift*23):ir(2.5*stride*cos(2*phase));
    int x=62-ir(3*sx),y=78-bob;
    int lean=ir(sx*stride*5), flutter=ir(2*wave);
    Point chest={x+lean,y-17};
    Point head=chest+Point{ir(2*sx),-15};
    b.o=head;
    b.layer=hair;
    // A separate trailing lock behind the body.
    int sw=ir(12*sx)+flutter;
    b.poly(ink,{{-6,-9},{-18,-8},{-22,2},{-21,12},{-24-sw,19+flutter},{-18-sw,19},
                {-22-sw,24},{-10-sw,21},{-6,12},{-3,1}});
    b.poly(sea,{{-7,-8},{-17,-7},{-21,2},{-20,12},{-22-sw,18+flutter},{-16-sw,17},
                {-20-sw,23},{-11-sw,20},{-7,12},{-4,1}});
    b.poly(jade,{{-9,-7},{-18,-4},{-19,1},{-18,11},{-20-sw,17+flutter},{-12-sw,15},{-7,6}});
    b.line({-17,1},{-16,7},mint,1);
    b.layer=scarf;
    b.o=chest;
    int end=-23-ir(sx*16),v=2+flutter+(idle?9:0);
    b.poly(ink,{{-3,-4},{-16,-5},{end,v-5},{end+4,v},{end-2,v+5},{-16,6},{-3,4}});
    b.poly(orange,{{-4,-3},{-16,-4},{end+2,v-4},{end+5,v},{end+1,v+4},{-16,5},{-4,3}});
    b.line({end+4,v-3},{-16,-3},gold,1);
    b.line({-16,3},{-5,1},amber,1);
    b.o={0,0};
    auto leg=[&](int side) {
        double k=a*side, up=std::max(0.,wave*side);
        Point hip={x+ir(side*5*sy),y};
        Point ankle={hip.x+ir((stride*(22*k-7*up)-lift*side*12)*sx+side*3*sy),
            y+26-ir(stride*(6+up*13+abs(k)*3))+ir(sy*(stride*9*k)+side*sx*2-lift*(side==1?15:8))};
        Point knee={(ankle.x+hip.x)/2+ir((3+stride*(5+5*up)+lift*8)*sx),
            (hip.y+ankle.y)/2-ir(stride*5*k)+ir(2*sy)};
        b.layer=body;
        b.tube(hip,knee,5,ink,navy,indigo);
        b.tube(knee,ankle,3,navy,indigo,blue);
        Point toe=ankle+Point{ir(6*sx)+side,ir(2+2*sy)};
        b.tube(ankle,toe,3,ink,navy,indigo);
        b.layer=boots;
        Point top={(knee.x*2+ankle.x)/3,(knee.y*2+ankle.y)/3};
        b.tube(top,ankle,4,leather,side==1?brown:leather,tan);
        b.tube(ankle,toe,4,leather,brown,tan);
        b.line(ankle+Point{-2,4},toe+Point{2,4},ink,1);
        b.line(top+Point{-4,-1},top+Point{4,-1},ink,2);
        b.line(top+Point{-4,-1},top+Point{4,-1},tan,1);
        b.box(top.x+1,top.y-2,3,3,gold); b.dot(top.x+2,top.y-1,cream);
        b.box(toe.x,toe.y-3,3,1,cream);
    };
    auto arm=[&](int side) {
        Point sh=chest+Point{ir(side*10*sy),5+ir(side*sx*3)};
        double swing=-a*side;
        Point elbow=sh+Point{ir((stride*(12*swing-5)-8*lift)*sx+sy*side*(4+5*lift)),
                              ir(12-stride*(4+2*swing*swing)-lift*8+stride*3*sy*swing)};
        Point hand=elbow+Point{ir((stride*9+lift*6)*sx+sy*side*(2-6*stride)),
                    ir(9-stride*(10+swing*8)-lift*13+stride*5*sy*swing)};
        b.layer=body;
        b.tube(sh,elbow,4,navy,indigo,blue);
        b.tube(elbow,hand,3,shade,skin,light);
        b.oval(hand.x,hand.y,4,4,ink); b.oval(hand.x,hand.y,3,3,rose);
        b.oval(hand.x+1,hand.y-1,2,2,light);
        b.layer=coat;
        b.tube(sh,elbow,4,red,ruby,coral);
        b.oval(sh.x,sh.y,5,5,red); b.oval(sh.x+1,sh.y-1,4,4,ruby);
        b.line(sh+Point{-2,-3},sh+Point{2,-4},coral,1);
        b.line(elbow+Point{-3,0},elbow+Point{3,0},leather,2);
        b.line(elbow+Point{-3,0},elbow+Point{3,0},cream,1);
    };
    leg(-1); leg(1); arm(-1);
    b.layer=body;
    b.tube({x,y-2},{chest.x,chest.y+5},8,navy,indigo,blue);
    b.oval(x,y-1,10,6,ink); b.oval(x,y-2,9,5,navy);
    b.layer=coat;
    b.o=chest;
    b.poly(ink,{{-10,0},{9,0},{11-lean,15},{14-lean,23},{2-lean,20},{-12-lean,23},{-9-lean,12}});
    b.poly(red,{{-9,1},{8,1},{10-lean,15},{12-lean,21},{2-lean,19},{-11-lean,21},{-8-lean,12}});
    b.poly(ruby,{{-6,2},{8,2},{9-lean,14},{10-lean,19},{1-lean,16},{-9-lean,20},{-6-lean,14}});
    int seam=ir(6*sx);
    if (view<3) {
        b.poly(leather,{{seam-6,1},{seam+4,2},{seam-lean,16}});
        b.poly(cream,{{seam-4,2},{seam+3,2},{seam-lean,12}});
        b.line({seam-lean,15},{seam-lean,19},gold);
    } else b.line({-6,3},{6,7},leather,1);
    b.box(-10-lean,13,21,4,ink); b.box(-9-lean,14,19,2,leather);
    b.box(seam-lean-2,13,5,4,gold); b.box(seam-lean,14,2,2,brown);
    b.layer=scarf;
    b.oval(0,0,12,5,ink); b.oval(0,0,11,4,amber);
    b.oval(1,-1,10,3,orange); b.line({-7,0},{5,2},gold,1);
    b.box(6,0,3,3,cream);
    b.o={0,0};
    arm(1);
    b.headPin=head;
    b.o=head;
    b.head(view,flutter,idle && frame==5);
    if(dir>4) for(auto im:b.layers) for(int row=0;row<im->h;row++)
        std::reverse(im->px.begin()+row*im->w,im->px.begin()+(row+1)*im->w);
}
}
Project example() {
    Project p;
    p.title=L"Kite";
    p.addClip({L"Run",8,14}); p.addClip({L"Walk",8,9});
    p.addClip({L"Idle",8,5}); p.addClip({L"Jump",8,10});
    for(auto text:{L"Character",L"Trail boots",L"Courier jacket",L"Amber scarf",L"Tidal hair"}) p.addLayer(text);
    for(int m=0;m<4;m++) for(int f=0;f<8;f++) for(int d=0;d<8;d++) {
        Brush b;
        for(int l=0;l<5;l++) b.layers[l]=&cel(p,l,m,f,d).edit(p.w,p.h);
        pose(b,m,f,d);
        auto& base=cel(p,0,m,f,d);
        base.pinX=d>4?127-b.headPin.x:b.headPin.x;
        base.pinY=b.headPin.y;
    }
    p.layers[1].slot=L"Boots"; p.layers[2].slot=L"Jacket";
    p.layers[3].slot=L"Scarf"; p.layers[4].slot=L"Hair";
    p.states={2,1,0,3};
    for(int m=0;m<4;m++) for(int f=0;f<8;f++) for(int d=0;d<8;d++) {
        auto& mark=p.motions[m].markers[f*8+d];
        mark.x=46;mark.y=38;mark.w=36;mark.h=63;
        mark.handX=d<=4?77:50;mark.handY=64;
        if(m<2 && f%4==0) mark.event=L"Footstep";
        if(m==3 && f==7) mark.event=L"Land";
    }
    p.remember(L"Courier");
    return p;
}
}
