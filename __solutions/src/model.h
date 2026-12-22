#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace cw {
using Pixel = uint32_t;  // unassociated ARGB, sRGB
using Path = std::filesystem::path;
using Name = std::wstring;
constexpr int directions = 8, maxLayers = 32, maxFrames = 64, maxMotions = 16;
constexpr size_t maxPixels = 64u * 1024 * 1024;
inline constexpr const wchar_t* facing[] = {L"S", L"SE", L"E", L"NE", L"N", L"NW", L"W", L"SW"};
inline constexpr const wchar_t* compass[] = {L"South",L"South east",L"East",L"North east",L"North",L"North west",L"West",L"South west"};
inline void require(bool valid, const char* msg) {
    if (!valid) throw std::runtime_error(msg);
}
struct Image {
    int w, h;
    std::vector<Pixel> px;
    explicit Image(int width, int height);
    bool inside(int x, int y) const { return unsigned(x)<unsigned(w) && unsigned(y)<unsigned(h); }
    Pixel get(int x, int y) const { return inside(x,y) ? px[y*w+x] : 0; }
    void put(int x, int y, Pixel p) { if (inside(x,y)) px[y*w+x]=p; }
};
Pixel over(Pixel front, Pixel back, int opacity=255);
void draw(Image& dest, const Image& source, int x, int y, int opacity=255);
void stroke(Image&, int x, int y, int x2, int y2, Pixel, int size=1);
void fill(Image&, int x, int y, Pixel);
struct Mesh {
    std::array<int16_t,18> offset{};
    bool active() const { return std::any_of(offset.begin(),offset.end(),[](int v){return v!=0;}); }
    std::pair<double,double> vertex(int point,int w,int h) const;
    std::pair<double,double> inverse(double x,double y,int w,int h) const;
    Image warp(const Image&) const;
};
struct Key {
    bool on=false;
    int angle=0, scale=100, opacity=100, dx=0, dy=0, bend=0, curve=0;
    Mesh mesh;
};
struct BonePose {
    double x=0,y=0,angle=0,scale=1,opacity=1,bend=0;
    double endX(double length) const;
    double endY(double length) const;
};
struct Cel {
    std::shared_ptr<Image> art;
    int x=0, y=0;
    int link=0,pinX=0,pinY=0,depth=0;
    Key key{};
    Image& edit(int w,int h);
};
using Track = std::vector<Cel>; // frame-major, then facing
struct Effects {
    int blend=0, outline=0, shadow=0, glow=0, brightness=0;
    bool clip=false;
};
struct Layer {
    Name name;
    int alpha=255;
    bool visible=true;
    std::vector<Track> clips;
    Effects fx;
    bool locked=false;
    Name group;
    Name slot;
    int uid=0,parent=0;
    Pixel tint=0;
    bool turnBehind=false;
    int length=0,spring=0,parallax=100;
};
struct Marker {
    Name event;
    int x=0,y=0,w=0,h=0,handX=0,handY=0;
};
struct Scene {
    int panX=0,panY=0,light=0,particles=0,bloom=0;
};
struct Motion {
    Scene scene;
    Name name;
    int count=8, fps=14;
    std::vector<Marker> markers;
    Motion(Name n,int frames=8,int rate=14):name(std::move(n)),count(frames),fps(rate) {}
};
enum class Preview { Outfit, Base, Pair, Solo };
struct Choice { int uid; Pixel tint; bool visible; };
struct Look { Name name; std::vector<Choice> parts; };
struct Project {
    int nextId=1;
    std::array<int,4> states{0,0,0,0};
    std::vector<Look> looks;
    void equip(int layer,bool visible=true);
    void remember(Name);
    void wear(int index);
    void randomize(uint32_t seed);
    void variant(int index,Pixel color);
    void kit();
    void rigSample();
    Key sample(int layer,int clip,int frame,int dir) const;
    BonePose pose(int layer,int clip,int frame,int dir,int level=0) const;
    void ik(int layer,int m,int f,int d,int x,int y,bool elbowUp);
    void render(Image& out,int layer,int m,int f,int d) const;
    std::pair<int,int> offset(int layer,int m,int f,int dir) const;
    int findId(int uid) const;
    Name title;
    int w=128, h=128;
    std::vector<Motion> motions;
    std::vector<Layer> layers; // base at index 0
    void linkFrames(int layer,int clip,int frame,int dir);
    void propagate(int layer,int clip,int frame,int dir);
    void addLayer(Name);
    void addClip(Motion, int copy=-1);
    void changeFrame(int clip,int frame,int delta,bool duplicate=false);
    void swapFrame(int clip,int a,int b);
    Image compose(int clip, int frame, int dir, Preview mode=Preview::Outfit, int selected=0) const;
    Image sheet(int clip, int dir=-1, int solo=-1) const;
    void importLayer(const Image& src, Name name, int clip, int dir);
    void replaceArt(const Image& src, int layer, int clip, int dir, int frame);
    void tween(int layer, int clip, int dir);
};
inline Cel& cel(Project& p,int l,int m,int f,int d) { return p.layers[l].clips[m][f*directions+d]; }
enum class Preset { Atlas, Unity, Godot, GameMaker, RPG, Batch };
std::string utf8(const Name&);
Name wide(const std::string&);
std::string quotedJson(const Name&);
void finishScene(Image&,const Motion&,int frame);
void applyRecipe(Project&,const std::string&);
void gameExport(const Project&,int clip,const Path& dir,Preset);
Image dissolve(const Image&,const Image&,int amount);
void composite(Image&, const Image&, int, int, const Layer&,int opacity=-1);
Project blank(int w, int h, int frames=8);
Project example();
void save(const Project&, const Path&);
Project load(const Path&);
void png(const Image&, const Path&);
void animation(const Project&,int clip,int direction,const Path&);
Image readImage(const Path&);
struct Imaging {
    uintptr_t token=0;
    Imaging();
    ~Imaging();
    Imaging(const Imaging&)=delete;
};
}
