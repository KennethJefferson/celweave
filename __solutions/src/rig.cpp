#include "model.h"
#include <cmath>
#include <numbers>
namespace cw {
static constexpr double rad=std::numbers::pi/180;
double BonePose::endX(double length) const { return x+length*scale*cos(angle*rad); }
double BonePose::endY(double length) const { return y+length*scale*sin(angle*rad); }
Key Project::sample(int layer,int clip,int frame,int dir) const {
    const auto& t=layers.at(layer).clips.at(clip);
    auto key=[&](int f)->const Key&{return t.at(f*8+dir).key;};
    if(key(frame).on) return key(frame);
    int a=frame,b=frame,n=motions.at(clip).count;
    while(a>=0 && !key(a).on) --a;
    while(b<n && !key(b).on) ++b;
    if(a<0) return b==n?Key{}:key(b);
    if(b==n) return key(a);
    Key start=key(a),end=key(b);
    double u=double(frame-a)/(b-a);
    u+=start.curve*.01*u*(1-u);
    auto lerp=[&](int x,int y){return int(std::lround(x+u*(y-x)));};
    Key result{true,lerp(start.angle,end.angle),lerp(start.scale,end.scale),
        lerp(start.opacity,end.opacity),lerp(start.dx,end.dx),lerp(start.dy,end.dy),
        lerp(start.bend,end.bend),start.curve,{}};
    for(int j=0;j<18;j++)result.mesh.offset[j]=int16_t(lerp(start.mesh.offset[j],end.mesh.offset[j]));
    return result;
}
BonePose Project::pose(int index,int m,int f,int d,int level) const {
    require(level<int(layers.size()),"Circular attachment.");
    const Layer& l=layers.at(index);
    const auto& track=l.clips.at(m);
    const auto& c=track.at(f*8+d);
    auto k=sample(index,m,f,d);
    BonePose value;
    value.x=c.x+c.pinX+k.dx; value.y=c.y+c.pinY+k.dy; value.angle=k.angle;
    value.scale=k.scale/100.; value.opacity=k.opacity/100.; value.bend=k.bend;
    int parent=findId(l.parent);
    if(parent>=0) {
        auto anchor=pose(parent,m,f,d,level+1);
        auto length=layers[parent].length;
        double a=anchor.angle*rad,u=c.x+k.dx,v=c.y+k.dy;
        value.x=anchor.endX(length)+anchor.scale*(u*cos(a)-v*sin(a));
        value.y=anchor.endY(length)+anchor.scale*(v*cos(a)+u*sin(a));
        value.angle+=anchor.angle;
        value.scale=std::clamp(anchor.scale*value.scale,.01,32.);
    }
    if(level==0) {
        auto& motion=motions[m];
        double ratio=std::max(0,f)*l.parallax/(100.*std::max(motion.count-1,1));
        value.x-=std::round(motion.scene.panX*ratio);
        value.y-=std::round(motion.scene.panY*ratio);
    }
    if(l.spring) {
        // Warm up the damped joint for three loops for repeatable scrubbing.
        int n=motions[m].count;
        double theta=0,omega=0,dt=1./motions[m].fps;
        int sub=int(ceil(dt*100)); dt/=sub;
        for(int i=-3*n;i<=f;i++) {
            int j=(i+3*n)%n;
            double target=l.spring*sin(2*std::numbers::pi*j/n);
            for(int z=0;z<sub;z++) {
                omega+=(165*(target-theta)-12*omega)*dt;
                theta+=omega*dt;
            }
        }
        value.angle+=theta;
    }
    return value;
}
void Project::ik(int index,int m,int f,int d,int x,int y,bool flip) {
    int a=findId(layers.at(index).parent);
    require(a>=0 && layers[a].length && layers[index].length,"Select a child bone with a parent bone.");
    auto base=pose(a,m,f,d), tip=pose(index,m,f,d);
    auto& aKey=cel(*this,a,m,f,d).key;
    auto& bKey=cel(*this,index,m,f,d).key;
    auto ka=sample(a,m,f,d), kb=sample(index,m,f,d);
    double len1=base.scale*layers[a].length,len2=tip.scale*layers[index].length;
    double u=x-base.x,v=y-base.y;
    double bend=acos(std::clamp((u*u+v*v-len1*len1-len2*len2)/(2*len1*len2),-1.,1.))*(flip?-1.:1.);
    double aim=atan2(v,u)-atan2(len2*sin(bend),len1+len2*cos(bend));
    require(!layers[a].locked && !layers[index].locked,"Unlock both bones first.");
    ka.on=kb.on=true;
    ka.angle=int(std::round(std::remainder(aim/rad-base.angle+ka.angle,360.)));
    kb.angle=int(std::round(std::remainder(bend/rad-tip.angle+base.angle+kb.angle,360.)));
    kb.dx=-cel(*this,index,m,f,d).x; kb.dy=-cel(*this,index,m,f,d).y;
    aKey=ka;bKey=kb;
}
void Project::render(Image& out,int index,int m,int f,int d) const {
    const auto& l=layers[index]; const auto& c=l.clips[m][f*8+d];
    auto b=pose(index,m,f,d);
    int alpha=int(std::round(b.opacity*l.alpha));
    if(!alpha) return;
    const auto mesh=sample(index,m,f,d).mesh;
    const bool warp=mesh.active();
    if(!warp && !b.angle && b.scale==1 && !b.bend) {
        composite(out,*c.art,int(b.x)-c.pinX,int(b.y)-c.pinY,l,alpha); return;
    }
    // Inverse-map a row mesh with one horizontal displacement per row.
    Image transformed(w,h);
    double co=cos(b.angle*rad)/b.scale,si=sin(b.angle*rad)/b.scale;
    for(int j=0;j<h;j++) for(int i=0;i<w;i++) {
        double v=(j-b.y)*co-(i-b.x)*si;
        double u=(i-b.x)*co+(j-b.y)*si-b.bend*std::abs(v)*v/(h*double(h)*.25);
        if(std::abs(u)<16000 && std::abs(v)<16000)
            transformed.px[j*w+i]=c.art->get(int(round(u))+c.pinX,int(round(v))+c.pinY);
    }
    if(warp) transformed=mesh.warp(transformed);
    composite(out,transformed,0,0,l,alpha);
}
Image dissolve(const Image& a,const Image& b,int amount) {
    require(a.w==b.w && a.h==b.h,"Frame size mismatch.");
    Image im(a.w,a.h);
    for(size_t i=0;i<a.px.size();i++) {
        auto x=a.px[i],y=b.px[i];
        unsigned u=(x>>24)*(255-amount),v=(y>>24)*amount;
        if(u+v==0) continue;
        Pixel color=((u+v+127)/255)<<24;
        for(int bit:{0,8,16}) color|=((((x>>bit)&255)*u+((y>>bit)&255)*v)/(u+v))<<bit;
        im.px[i]=color;
    }
    return im;
}
void Project::rigSample() {
    require(layers.size()+2<=maxLayers && w>=48 && h>=48,"The sample rig needs two free layers and a 48 px canvas.");
    int pivot=w/2,cy=h/2;
    for(int i=0;i<2;i++) {
        addLayer(i?L"Wing tip":L"Wing root");
        auto& l=layers.back(); l.length=std::min(20,w/6);l.group=L"Brass wing";
        l.parent=i?layers[layers.size()-2].uid:layers[0].uid;
        auto im=std::make_shared<Image>(w,h);
        for(int j=0;j<l.length;j+=4) stroke(*im,pivot+j,cy,pivot+j+3,cy-j/2-4,0xff68cec8,3);
        stroke(*im,pivot,cy,pivot+l.length,cy,0xff532849,5);
        stroke(*im,pivot,cy-1,pivot+l.length,cy-1,0xffffad42,2);
        stroke(*im,pivot,cy,pivot,cy,0xffffecac,4);
        for(int m=0;m<int(motions.size());m++) for(int d=0;d<8;d++) {
            int count=motions[m].count;
            for(int f=0;f<count;f++) {
                auto& c=cel(*this,int(layers.size())-1,m,f,d);
                c.pinX=pivot;c.pinY=cy;c.art=im;
                if(!i){c.x=-7;c.y=17;}
                if(!f||f==count/2||f==count-1) {
                    c.key.on=true; c.key.angle=i?(f==count/2?45:-30):(f==count/2?146:210);
                    c.key.curve=(f==0?70:-70);
                }
            }
        }
    }
}
}
