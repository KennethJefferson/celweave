#include "model.h"
#include <cmath>

namespace cw {
namespace {
using Point=std::pair<double,double>;
struct Triangle {
    Point a,b,c,sa,sb,sc;
    double area;
    static double determinant(Point origin,Point u,Point v) {
        return (u.first-origin.first)*(v.second-origin.second)-(v.first-origin.first)*(u.second-origin.second);
    }
    bool sample(Point location,Point& source) const {
        if(std::abs(area)<1.e-9) return false;
        double u=determinant(a,location,c)/area,v=determinant(a,b,location)/area,t=1-u-v;
        if(u< -1.e-9 || v< -1.e-9 || t< -1.e-9)return false;
        source={sa.first*t+sb.first*u+sc.first*v,sa.second*t+sb.second*u+sc.second*v};
        return true;
    }
};
std::array<Triangle,8> triangles(const Mesh& mesh,int w,int h) {
    std::array<Triangle,8> result{};
    Mesh identity;
    int n=0;
    auto add=[&](int i,int j,int k) {
        auto& r=result[n++];
        r.a=mesh.vertex(i,w,h);r.b=mesh.vertex(j,w,h);r.c=mesh.vertex(k,w,h);
        r.sa=identity.vertex(i,w,h);r.sb=identity.vertex(j,w,h);r.sc=identity.vertex(k,w,h);
        r.area=Triangle::determinant(r.a,r.b,r.c);
    };
    // Alternate the diagonal so every triangle touches the center handle.
    for(int i:{0,1,3,4}) {
        if(i==0||i==4){add(i,i+1,i+4);add(i,i+4,i+3);}
        else {add(i,i+1,i+3);add(i+1,i+4,i+3);}
    }
    return result;
}
}
Point Mesh::vertex(int n,int w,int h) const {
    return {n%3*w*.5+offset[n*2],n/3*h*.5+offset[n*2+1]};
}
Point Mesh::inverse(double x,double y,int w,int h) const {
    auto slices=triangles(*this,w,h);
    Point source{};
    for(auto it=slices.rbegin();it!=slices.rend();++it)if(it->sample({x,y},source))return source;
    return {-8192.,-8192.};
}
Image Mesh::warp(const Image& input) const {
    int w=input.w,h=input.h;
    Image output(w,h);
    for(auto& tri:triangles(*this,w,h)) {
        int left=std::max(0,int(std::floor(std::min({tri.a.first,tri.b.first,tri.c.first}))));
        int top=std::max(0,int(std::floor(std::min({tri.a.second,tri.b.second,tri.c.second}))));
        int right=std::min(w,int(std::ceil(std::max({tri.a.first,tri.b.first,tri.c.first}))));
        int bottom=std::min(h,int(std::ceil(std::max({tri.a.second,tri.b.second,tri.c.second}))));
        for(int y=top;y<bottom;y++) for(int x=left;x<right;x++) {
            Point src{};
            if(tri.sample({x+.5,y+.5},src))output.put(x,y,input.get(int(src.first),int(src.second)));
        }
    }
    return output;
}
}
