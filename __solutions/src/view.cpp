#include "style.h"
#include <cmath>
namespace cw {
const Image& Editor::preview(int f,int d) {
    if (cacheVer!=doc.version || cacheLayer!=doc.layer || cacheClip!=doc.motion || cacheMode!=mode) {
        cache.clear(); cache.resize(doc.clip().count*8,Image(1,1));
        cacheVer=doc.version; cacheClip=doc.motion; cacheLayer=doc.layer; cacheMode=mode;
    }
    auto& img=cache[f*8+d];
    if (img.w==1 && img.h==1) img=doc.p.compose(doc.motion,f,d,mode,doc.layer);
    return img;
}
namespace {
struct Viewport:Canvas {
    using Canvas::Canvas;
    Document& d=e.doc;
    Project& p=d.p;
    int w=e.width,h=e.height;
    int L=std::min(w-734,e.libraryW?e.libraryW:(w<1150?190:224));
    int R=w-std::min(w-L-486,e.inspectorW?e.inspectorW:(w<1150?252:290));
    int C=(L+R)/2;
    int time=h-std::min(h-478,e.timelineH?e.timelineH:std::clamp(h/5,136,177));
    void header() {
        rect({0,0,w,55},panel);
        rect({0,54,w,1},border);
        for(int i=2;i>=0;--i) {
            int y=18+i*7;
            gd::Point pts[]={{17,y},{31,y-7},{45,y},{31,y+7}};
            gd::SolidBrush br(i==0?teal:i==1?0xff35ab9a:0xff1b7068);
            g.FillPolygon(&br,pts,4);
        }
        label({56,0,112,54},L"CelWeave",text,20,1);
        button({L+9,11,52,32},FileMenu,L"File");
        button({L+61,11,52,32},EditMenu,L"Edit");
        action({L+118,11,34,32},Undo,undo,L"Undo  ·  Ctrl Z",false,!e.past.empty());
        action({L+154,11,34,32},Redo,redo,L"Redo  ·  Ctrl Y",false,!e.future.empty());
        button({L+198,11,75,32},Studio,L"Studio",false,L"Compositing and workspace tools");
        button({L+275,11,49,32},Rig,L"Rig",e.bones,L"Keys, curves and bones");
        button({L+326,11,64,32},Game,L"Game",e.playtest,L"Preview, hitboxes and game exports");
        button({L+392,11,62,32},Assist,e.job.valid()?L"Busy":L"Assist",e.job.valid(),L"Local generation and video");
        int start=L+460;
        if(w-290-start>=64) label({start,0,w-290-start,54},p.title+(e.saved!=d.version?L"   •":L""),text,14,1,1);
        action({w-285,11,32,32},Help,0xe897,L"Keyboard shortcuts  ·  F1");
        rect({w-240,10,92,34},surface,7,border);
        button({w-240,10,92,34},Save,L"Save",false,L"Save project  ·  Ctrl S",saveGlyph);
        button({w-136,10,119,34},ExportMenu,L"Export",false,L"PNG options  ·  Ctrl E",exportGlyph,true);
    }
    void library() {
        rect({0,55,L,h-55},panel);
        rect({L-1,55,1,h-55},border);
        button({12,64,118,31},AssetBrowser,L"Library",e.browsing,L"Browse projects and PNG assets",folder);
        action({L-45,65,30,30},Rename,pencil,L"Rename character",false,true,13);
        rect({13,101,L-27,68},surface,8,border);
        rect({21,109,52,52},field,6);
        sprite(p.compose(d.motion,0,d.dir),{25,113,44,44},true);
        label({85,111,L-110,24},p.title,text,16,1);
        label({85,136,L-90,18},dimensions(p.w,p.h)+L" px",muted,12);
        add({13,101,L-27,68},Rename,L"Rename character");
        label({18,180,L-70,36},L"Motions",text,15,1);
        label({L-84,180,40,36},L"⠿",e.hover==DockMotions?teal:soft,16,1,1);
        add({13,180,L-62,36},DockMotions,L"Drag to dock motions on either side");
        action({L-47,183,32,30},ClipMenu,more,L"Motion options");
        int paletteY=h-192;
        int total=int(p.motions.size());
        int room=std::max(1,(paletteY-268)/46);
        e.clipScroll=std::clamp(e.clipScroll,0,std::max(0,total-room));
        e.clips={0,216,L,46*room};
        for(int i=e.clipScroll;i<std::min(total,e.clipScroll+room);++i) {
            int y=219+(i-e.clipScroll)*46;
            bool on=d.motion==i;
            Rect b{12,y,L-25,42};
            if(on || e.hover==SetMotion+i) rect(b,on?selected:surface,7);
            auto& m=p.motions[i];
            sprite(p.compose(i,0,d.dir),{21,y+5,32,32},true);
            label({64,y,L-111,42},m.name,on?teal:text,14,1);
            label({L-50,y,25,42},num(m.count),on?teal:muted,12,0,2);
            add(b,SetMotion+i,m.name+L"  ·  "+num(m.count)+L" frames");
        }
        int ny=222+std::min(total,room)*46;
        button({13,ny,L-27,34},NewClip,L"New motion",false,L"Create a blank clip",plus);
        if(total>room) {
            rect({L-6,218+room*46*e.clipScroll/total,3,room*46*room/total},soft,1);
        }
        rect({0,paletteY-10,L,1},border);
        label({18,paletteY,L-56,36},L"Palette",text,15,1);
        action({L-47,paletteY+2,32,32},PickColor,colorGlyph,L"Choose a custom color");
        int gap=(L-32)/6;
        for(int i=0;i<12;i++) {
            Rect b{18+(i%6)*gap,paletteY+45+(i/6)*gap,gap-5,gap-5};
            if(e.ink==palette[i] || e.hover==Swatch+i) rect({b.x-2,b.y-2,b.w+4,b.h+4},field,6,text);
            rect(b,palette[i],5);
            add(b,Swatch+i,L"Choose ink");
        }
        int y=h-69;
        rect({15,y,L-31,38},field,6,border);
        rect({23,y+8,22,22},e.ink,4);
        wchar_t buf[12]; swprintf_s(buf,L"#%06X",unsigned(e.ink&0xffffff));
        label({53,y,L-109,38},buf,text,13,1);
        add({15,y,L-86,38},PickColor,L"Choose ink");
        button({L-70,y+3,50,32},BrushSize,num(e.brush)+L" px",false,L"Brush size");
    }
    void inspector() {
        int x=R+16,r=w-R-32;
        rect({R,55,w-R,h-55},panel);
        rect({R,55,1,h-55},border);
        button({x-5,65,105,34},Closet,L"Wardrobe ▾",true,L"Outfits and equipment");
        button({w-137,66,48,32},FX,L"FX",false,L"Layer effects");
        action({w-84,66,32,32},Import,importGlyph,L"Import PNG layer  ·  Ctrl I");
        action({w-48,66,32,32},NewLayer,plus,L"Add a blank layer");
        segments({x,109,r,35},Mode,{L"Base",L"+ Item",L"Outfit"},e.mode==Preview::Base?0:e.mode==Preview::Pair?1:2);
        int n=int(p.layers.size()),slot=h<735?43:51;
        int room=std::max(2,(h-426)/slot);
        int top=165;
        label({x,148,r,20},L"Layers   "+num(n),muted,12,1);
        label({w-49,148,29,20},L"⠿",e.hover==DockLayers?teal:soft,15,1,1);
        add({x,148,r,20},DockLayers,L"Drag to dock layers on either side");
        e.layerScroll=std::clamp(e.layerScroll,0,std::max(0,n-room));
        e.items={R,top,w-R,slot*room};
        for(int i=0;i<std::min(n,room);i++) {
            int l=n-1-i-e.layerScroll;
            int y=top+6+i*slot;
            auto& item=p.layers[l];
            bool on=l==d.layer;
            Rect b{x-4,y,r+8,slot-4};
            if(on || e.hover==SetLayer+l) rect(b,on?selected:surface,7);
            int size=slot-14;
            rect({x+2,y+5,size,size},field,5);
            const auto& cel=item.clips[d.motion][d.frame*8+d.dir];
            if(cel.art) sprite(*cel.art,{x+5,y+8,size-6,size-6},true);
            bool info=!item.slot.empty()||item.locked||!item.group.empty()||item.fx.blend||item.fx.clip;
            label({x+size+13,y,r-size-50,b.h-(info?13:0)},item.name,!item.visible?soft:on?teal:text,13,1);
            if(info) label({x+size+13,y+b.h-20,r-size-50,16},
                (item.locked?Name(L"Locked   "):L"")+(item.fx.blend?L"FX   ":L"")+(item.fx.clip?L"Clip   ":L"")+(item.group.empty()?item.slot:item.group),muted,11);
            add(b,SetLayer+l,item.name);
            action({w-47,b.cy()-15,30,30},Toggle+l,item.visible?eye:hidden,
                   (item.visible?L"Hide ":L"Show ")+item.name,item.visible && on);
        }
        if(n>room) rect({w-6,top+6+room*slot*e.layerScroll/n,3,room*slot*room/n},soft,1);
        int y=top+10+std::min(n,room)*slot;
        rect({x,y,r,1},border);
        int gap=r/5;
        action({x,y+6,gap,30},Up,upGlyph,L"Move layer up",false,d.layer>0&&d.layer<n-1,13);
        action({x+gap,y+6,gap,30},Down,down,L"Move layer down",false,d.layer>1,13);
        action({x+2*gap,y+6,gap,30},CopyLayer,copyGlyph,L"Duplicate layer");
        action({x+3*gap,y+6,gap,30},DelLayer,trash,L"Delete layer",false,d.layer>0);
        action({x+4*gap,y+6,gap,30},LayerMenu,more,L"Layer options");
        y+=44;
        rect({R,y,w-R,1},border);
        label({x,y+9,r-34,30},d.track().name,text,15,1);
        action({w-46,y+8,30,30},RenameLayer,pencil,L"Rename layer",false,true,13);
        label({x,y+44,r,22},L"Opacity",muted);
        label({x,y+44,r,22},num((d.track().alpha*100+127)/255)+L"%",text,13,1,2);
        e.opacity={x+4,y+66,r-8,24};
        int z=(r-8)*d.track().alpha/255;
        rect({x+4,y+76,r-8,4},lift,2); rect({x+4,y+76,z,4},teal,2);
        rect({x+z-2,y+72,13,13},teal,6);
        add(e.opacity,Opacity,L"Layer opacity");
        label({x,y+92,r,24},L"Move across",muted);
        segments({x,y+120,r,34},Scope,{L"Frame",L"Direction",L"Motion"},e.scope);
        auto& c=d.current();
        label({x,y+161,r-80,32},L"X  "+num(c.x)+L"      Y  "+num(c.y),text,13,1);
        button({w-86,y+161,70,32},Reset,L"Reset",false,L"Reset offsets in scope");
        if(y+240<h) {
            rect({x,y+201,r,34},surface,6,border);
            button({x,y+201,r,34},Replace,L"Replace artwork",false,L"Load a cel, strip or sheet  ·  Ctrl Shift I",importGlyph);
        }
    }
    void docks() {
        if(!e.swapDocks){library();inspector();return;}
        auto offsetPanel=[&](int dx,bool left) {
            size_t start=e.hot.size();
            auto transform=g.Save();
            g.TranslateTransform(float(dx),0);
            if(left) {library();e.clips.x+=dx;}
            else {inspector();e.items.x+=dx;e.opacity.x+=dx;}
            for(size_t i=start;i<e.hot.size();i++)e.hot[i].box.x+=dx;
            g.Restore(transform);
        };
        offsetPanel(w-L,true);offsetPanel(-R,false);
        int temp=L;L=w-R;R=w-temp;C=(L+R)/2;
    }
    void viewport();
    void timeline();
    void overlays();
};
}
}

namespace cw {
namespace {
void Viewport::viewport() {
    rect({L,55,R-L,49},panel);
    segments({L+12,62,191,34},View,{L"Frame",L"Grid",L"Sheet"},e.view);
    int z=R-12;
    if(e.view==0) {
        action({z-32,63,32,32},Fit,fit,L"Fit to window  ·  0");
        action({z-70,63,32,32},ZoomIn,plus,L"Zoom in",false,true,13);
        action({z-158,63,32,32},ZoomOut,minus,L"Zoom out",false,true,13);
        action({z-204,63,32,32},Lines,grid,L"Pixel grid  ·  G",e.lines);
        action({z-240,63,32,32},Onion,onionGlyph,L"Onion skin  ·  O",e.onion);
        double factor=std::min((R-L-134.)/p.w,(time-158.)/p.h)*e.zoom;
        label({z-125,63,54,32},num(int(factor*100+.5))+L"%",text,12,1,1);
        rect({z-166,69,1,20},border);
    }
    e.stage={L,104,R-L,time-104};
    auto saved=g.Save();
    g.SetClip(gd::Rect(L,104,R-L,time-104));
    rect(e.stage,bg);
    for(int y=116;y<time;y+=20) for(int x=L+12;x<R;x+=20) rect({x,y,1,1},0xff3a3e47);
    if(e.browsing) {
        rect(e.stage,bg);
        label({L+18,114,R-L-256,35},L"Project library",text,16,1);
        button({R-245,114,105,34},AddAsset,L"Browse…",false,L"Open a project or import art");
        button({R-129,114,112,34},AssetBrowser,L"Close   Esc",true);
        if(e.assets.empty()) label({L+15,172,R-L-30,78},L"Use Browse or place PNG and .celw files in Library.",muted,14,1,1);
        int tw=(R-L-32)/3,th=(time-211)/3;
        for(int i=0;i<int(e.tiles.size());i++) {
            int id=AssetOpen+i;
            auto& path=e.assets[e.page*9+i];
            Rect tile{L+17+i%3*tw,160+i/3*th,tw-7,th-7};
            rect(tile,e.hover==id?selected:panel,8,e.hover==id?teal:border);
            sprite(e.tiles[i],{tile.x+6,tile.y+4,tile.w-12,tile.h-33});
            label({tile.x+7,tile.y+tile.h-29,tile.w-14,25},path.filename().wstring(),text,12,1,1);
            add(tile,id,path.extension()==L".celw"?L"Open project in new window":L"Import PNG as a layer");
        }
        action({C-83,time-47,36,32},BrowserBack,back,L"Previous page",false,e.page>0);
        action({C+47,time-47,36,32},BrowserNext,forward,L"Next page",false,(e.page+1)*9<int(e.assets.size()));
        label({C-42,time-47,84,32},num(e.page+1)+L" / "+num(std::max(1,(int(e.assets.size())+8)/9)),muted,12,1,1);
    } else if(e.playtest) {
        auto stage=e.stage;
        int floor=stage.cy()+68;
        rect(stage,0xff1c2944);
        for(int i=0;i<90;i++) {
            int x=L+((i*293+e.travel/6)%stage.w+stage.w)%stage.w;
            int y=112+(i*37)%(stage.h/2);
            rect({x,y,i%3+1,i%3+1},0xff697ca1);
        }
        for(int layer=1;layer<=2;layer++) {
            int space=150/layer;
            for(int i=-1;i<stage.w/space+2;i++) {
                int x=L+i*space+(e.travel/(4-layer))%space;
                int y=floor-38-((i+11)*73+layer*47)%95+32*layer;
                rect({x,y,space-2,floor-y+1},layer==1?0xff344364:0xff253555);
                for(int j=y+9;j<floor-15;j+=16)
                    rect({x+9,j,7,5},j%4?0xff4c5679:0xffefb163);
            }
        }
        rect({L,floor,stage.w,time-floor},0xff161f33);
        for(int j=floor;j<time;j+=24) rect({L,j,stage.w,1},0xff2b3e52);
        for(int i=L-64;i<R;i+=64) rect({i+e.travel%64,floor,1,time-floor},0xff2b3e52);
        int side=std::min(stage.h-85,254);
        int cx=C+e.walkX,cy=floor+e.walkY;
        rect({cx-48,cy-5,96,16},0x90040c1d,8);
        sprite(e.preview(d.frame,d.dir),{cx-side/2,cy-side*82/100,side,side});
        rect({L+12,116,R-L-24,39},field,6);
        label({L+25,116,R-L-140,39},L"WASD   Move      Shift   Run      Space   Jump",text,13,1);
        button({R-109,120,92,31},Playground,L"Exit   Esc",true);
        label({L+20,time-44,R-L-38,35},d.clip().name+L"    /    "+compass[d.dir],teal,14,1);
    } else if(e.view==0) {
        double scale=std::min((R-L-134.)/p.w,(time-158.)/p.h)*e.zoom;
        int dw=std::max(1,int(std::round(scale*p.w))),dh=std::max(1,int(std::round(scale*p.h)));
        int xx=C-dw/2+e.panX,yy=e.stage.cy()-dh/2-6+e.panY;
        e.art={xx,yy,dw,dh};
        rect({xx-1,yy-1,dw+2,dh+2},0xff363943);
        rect(e.art,0xff23262e);
        int sq=std::clamp(int(scale*4),10,24);
        for(int i=std::max(0,(L-xx)/sq);i*sq<dw && xx+i*sq<R;i++)
            for(int j=std::max(0,(104-yy)/sq);j*sq<dh && yy+j*sq<time;j++)
                if((i+j)%2) rect({xx+i*sq,yy+j*sq,std::min(sq,dw-i*sq),std::min(sq,dh-j*sq)},0xff292c35);
        if(e.onion && d.clip().count>1) {
            const auto& before=e.preview((d.frame+d.clip().count-1)%d.clip().count,d.dir);
            Image ghost(before);
            for(auto& pixel:ghost.px) pixel=((pixel>>26)<<24)|0x86b9ff;
            sprite(ghost,e.art);
        }
        auto now=GetTickCount64();
        if(now<e.blendUntil && e.oldMotion<int(p.motions.size()) && e.oldFrame<p.motions[e.oldMotion].count)
            sprite(dissolve(p.compose(e.oldMotion,e.oldFrame,d.dir,e.mode,d.layer),e.preview(d.frame,d.dir),
                255-int((e.blendUntil-now)*255/220)),e.art);
        else sprite(e.preview(d.frame,d.dir),e.art);
        add(e.stage,Surface);
        auto handle=[&](int u,int v,int id,Pixel color,const Name& tip) {
            if(!e.stage.has(u,v))return;
            rect({u-6,v-6,13,13},e.hover==id?color:field,5,color);
            rect({u-2,v-2,5,5},e.hover==id?field:color,2);
            add({u-8,v-8,17,17},id,tip);
        };
        if(e.showMesh) {
            const auto mesh=p.sample(d.layer,d.motion,d.frame,d.dir).mesh;
            std::array<std::pair<int,int>,9> nodes{};
            for(int i=0;i<9;i++){
                auto [a,b]=mesh.vertex(i,p.w,p.h);
                nodes[i]={xx+int(round(a*dw/p.w)),yy+int(round(b*dh/p.h))};
            }
            auto join=[&](int i,int j,Pixel color){
                auto [a,b]=nodes[i];auto [u,v]=nodes[j];
                line(a,b,u,v,color);
            };
            for(int i=0;i<9;i++) {
                if(i%3)join(i-1,i,0xa463e4cc);
                if(i>=3)join(i-3,i,0xa463e4cc);
                if(i!=4 && i%2==0)join(i,4,0x6884ceff);
            }
            for(int i=0;i<9;i++)handle(nodes[i].first,nodes[i].second,MeshPoint+i,teal,L"Drag to warp this layer");
        }
        if(e.bones) for(int i=0;i<int(p.layers.size());i++) {
            auto& item=p.layers[i];
            if(!item.length && i!=d.layer) continue;
            auto b=p.pose(i,d.motion,d.frame,d.dir);
            int ax=xx+int((b.x+.5)*scale),ay=yy+int((b.y+.5)*scale);
            int bx=xx+int((b.endX(item.length)+.5)*scale),by=yy+int((b.endY(item.length)+.5)*scale);
            Pixel tint=i==d.layer?teal:0xffffc153;
            line(ax,ay,bx,by,field,5);line(ax,ay,bx,by,tint,2);
            rect({ax-5,ay-5,11,11},field,5,tint);rect({bx-3,by-3,7,7},tint,3);
            int parent=p.findId(item.parent);
            if(i==d.layer && item.length && parent>=0 && p.layers[parent].length && !p.layers[parent].locked)
                handle(bx,by,DragTip,0xffffbf56,L"Drag the two-bone IK target");
        }
        if(e.lines && scale>=3) {
            for(int i=1;i<p.w;i++) line(xx+i*dw/p.w,yy,xx+i*dw/p.w,yy+dh,0x54121620);
            for(int j=1;j<p.h;j++) line(xx,yy+j*dh/p.h,xx+dw,yy+j*dh/p.h,0x54121620);
        }
        for(int a:{-1,1}) for(int b:{-1,1}) {
            int x=a>0?xx:xx+dw,y=b>0?yy:yy+dh;
            line(x,y,x+10*a,y,soft); line(x,y,x,y+10*b,soft);
        }
        rect({L+14,118,40,224},panel,9,border);
        const wchar_t glyphs[]={moveGlyph,pencil,eraserGlyph,0xe790,pickerGlyph,hand};
        const Name tips[]={L"Move layer  ·  V",L"Pencil  ·  B",L"Eraser  ·  E",L"Flood fill  ·  F",L"Pick color  ·  I",L"Pan  ·  H"};
        for(int i=0;i<6;i++) action({L+18,123+i*36,32,32},Tool+i,glyphs[i],tips[i],e.tool==i);
        int x=R-109,y=time-109;
        rect({x,y,96,96},panel,8,border);
        const int map[]={5,4,3,6,-1,2,7,0,1};
        const wchar_t arrows[]={L'↖',L'↑',L'↗',L'←',L'·',L'→',L'↙',L'↓',L'↘'};
        for(int i=0;i<9;i++) {
            Rect b{x+4+(i%3)*30,y+4+(i/3)*30,28,28};
            if(map[i]<0) { icon(b,fit,soft,12); add(b,Center,L"Center canvas"); continue; }
            bool on=d.dir==map[i];
            if(on || e.hover==Direction+map[i]) rect(b,on?teal:lift,5);
            label(b,Name(1,arrows[i]),on?deep:text,18,0,1);
            add(b,Direction+map[i],compass[map[i]]);
        }
        if(e.bounds) {
            auto& a=d.clip().markers[d.frame*8+d.dir];
            rect({xx+int(a.x*scale),yy+int(a.y*scale),int(a.w*scale),int(a.h*scale)},0x227bffe1,0,teal);
            int wx=xx+int(a.handX*scale),wy=yy+int(a.handY*scale);
            line(wx-10,wy,wx+10,wy,0xffffb342,2);line(wx,wy-10,wx,wy+10,0xffffb342,2);
            label({xx+8,yy+7,dw-16,20},a.event,teal,12,1);
            if(a.w || a.h)handle(xx+int(a.x*scale),yy+int(a.y*scale),DragBox,teal,L"Move hitbox");
            handle(xx+int((a.x+a.w)*scale),yy+int((a.y+a.h)*scale),SizeBox,teal,L"Resize hitbox");
            handle(wx,wy,DragHand,0xffffb342,L"Move weapon anchor");
        }
        if(e.graph) {
            int u=L+66,v=time-139;
            rect({u,v,187,102},field,8,border);
            auto k=p.sample(d.layer,d.motion,d.frame,d.dir);
            label({u+10,v,165,24},L"Ease   "+num(k.curve)+L"    ·    drag ↕",text,12,1);
            Rect plot{u+12,v+30,162,60};
            e.curveBox=plot;
            for(int i=0;i<5;i++) line(plot.x,plot.y+i*15,plot.x+plot.w,plot.y+i*15,border);
            int prevY=plot.y+60;
            for(int i=1;i<=81;i++) {
                double t=i/81.;
                int curveY=plot.y+60-int(60*(t+.01*k.curve*t*(1-t)));
                line(plot.x+2*i-2,prevY,plot.x+2*i,curveY,teal,2);prevY=curveY;
            }
            add(plot,CurvePoint,L"Drag to set outgoing ease");
        }
        Name info=dimensions(p.w,p.h)+L" px    /    "+compass[d.dir];
        rect({L+12,time-34,184,25},0xee111318,5);
        label({L+20,time-34,180,25},info,muted,12);
    } else {
        bool sheet=e.view==2;
        int n=d.clip().count,rows=sheet?8:2,cols=sheet?n:4;
        int available=R-L-48;
        int tile=std::min(available/cols,(time-164)/rows);
        int ox=C-cols*tile/2,oy=e.stage.cy()-rows*tile/2+10;
        for(int j=0;j<rows;j++) for(int i=0;i<cols;i++) {
            int dir=sheet?j:j*4+i,f=sheet?i:d.frame;
            Rect b{ox+i*tile,oy+j*tile,tile-1,tile-1};
            int id=Cell+f*8+dir;
            bool on=d.dir==dir && f==d.frame;
            rect(b,on?selected:e.hover==id?lift:surface,3,on?teal:border);
            sprite(e.preview(f,dir),b);
            if(!sheet) label({b.x+7,b.y+4,26,16},facing[dir],on?teal:muted,11,1);
            add(b,id,Name(compass[dir])+L"   ·   "+num(f+1));
        }
        label({L,112,R-L,26},sheet?L"Frames across   /   Directions down":L"All directions   /   "+num(d.frame+1)+L" of "+num(n),muted,13,1,1);
    }
    g.Restore(saved);
}
void Viewport::timeline() {
    rect({L,time,R-L,h-time},panel); rect({L,time,R-L,1},border);
    int y=time+8,n=d.clip().count;
    label({L+18,y,C-L-100,34},d.clip().name,text,14,1);
        label({C-140,y,64,34},num(d.frame+1)+L" / "+num(n),muted,12,1,2);
    action({C-58,y,32,32},Prev,prev,L"Previous frame  ·  ,",false,true,14);
    rect({C-17,y,34,34},e.hover==Play?accent:teal,17);
    icon({C-17,y,34,34},e.playing?pause:play,deep,14);
    add({C-17,y,34,34},Play,L"Play / pause  ·  Space");
    action({C+26,y,32,32},Next,next,L"Next frame  ·  .",false,true,14);
    button({R-163,y,76,34},Speed,num(d.clip().fps)+L" fps",false,L"Playback speed");
    action({R-85,y,34,34},DupFrame,plus,L"Duplicate frame  ·  Ctrl D");
    action({R-49,y,34,34},FrameMenu,more,L"Frame options");
    int avail=R-L-28;
    int count=std::min(n,std::max(8,avail/71));
    int b=std::min(avail/count,h-time-60);
    int start=std::min(n-count,d.frame/count*count),x=C-b*count/2;
    for(int i=start;i<start+count;i++,x+=b) {
        int bh=h-time-66;
        Rect r{x+3,time+51,b-6,bh};
        bool on=d.frame==i;
        rect(r,on?selected:e.hover==SetFrame+i?lift:field,7,on?teal:border);
        int off=b<78?0:4;
        sprite(e.preview(i,d.dir),{r.x+off,r.y+6,r.w-2*off,r.h-8});
        label({r.x+6,r.y+3,22,14},num(i+1),on?teal:muted,11,1);
        if(!d.clip().markers[i*8+d.dir].event.empty()) rect({r.x+r.w-12,r.y+r.h-12,6,6},0xfff39283,3);
        if(d.track().clips[d.motion][i*8+d.dir].key.on) label({r.x+5,r.y+r.h-23,16,20},L"◆",0xffffbd59,12);
        if(d.track().clips[d.motion][i*8+d.dir].link) icon({r.x+r.w-22,r.y+4,18,16},0xe71b,teal,12);
        if(e.active>=SetFrame && e.active<SetLayer && e.hover==SetFrame+i) rect({r.x,r.y,3,r.h},teal);
        if(on) rect({r.x+7,r.y+r.h-3,r.w-14,3},teal,1);
        add(r,SetFrame+i,L"Frame "+num(i+1));
    }
}
void Viewport::overlays() {
    add({L-3,55,6,h-55},e.swapDocks?ResizeInspector:ResizeLibrary,L"Resize panel");
    add({R-3,55,6,h-55},e.swapDocks?ResizeLibrary:ResizeInspector,L"Resize panel");
    add({L,time-4,R-L,8},ResizeTimeline,L"Resize timeline");
    rect({C-20,time-1,40,3},e.hover==ResizeTimeline?teal:soft,1);
    if(e.active==DockMotions || e.active==DockLayers) {
        bool right=e.mx>=w/2;
        rect(right?Rect{R,55,w-R,h-55}:Rect{0,55,L,h-55},0x244fc9be,0,teal);
        rect({C-114,time-68,228,36},field,7,border);
        label({C-114,time-68,228,36},right?L"Dock on the right":L"Dock on the left",teal,13,1,1);
    }
    if(e.keyboard) for(auto& i:e.hot) if(i.id==e.focus)
        rect(i.box,0x1165e3c2,5,teal);
    if(e.job.valid()) {
        rect({C-150,time-68,300,49},field,7,border);
        label({C-139,time-59,170,30},L"Processing   "+num(e.progress->done)+L" / "+num(e.progress->total),teal,13,1);
        button({C+63,time-59,78,30},CancelJob,L"Cancel");
    } else if(!e.notice.empty()) {
        int a=std::min(R-L-42,30+int(e.notice.size())*8);
        rect({C-a/2,time-59,a,35},field,7,border);
        label({C-a/2+4,time-59,a-8,35},e.notice,accent,13,1,1);
    } else if(e.hover && !e.active && !e.keyboard && GetTickCount64()-e.hoverSince>550) {
        for(auto& i:e.hot) if(i.id==e.hover && !i.tip.empty()) {
            int a=std::min(340,18+int(i.tip.size())*7);
            Rect b{std::clamp(e.mx+8,4,w-a-5),e.my+48>=h?e.my-35:e.my+18,a,27};
            rect(b,0xff080a10,5,border); label(b,i.tip,text,12,1,1); break;
        }
    }
}
}
void Editor::paint(HDC dc) {
    RECT rc; GetClientRect(hwnd,&rc);
    if(rc.right<=0||rc.bottom<=0||doc.p.layers.empty()) return;
    dpi=std::min({GetDpiForWindow(hwnd)/96.f,rc.right/960.f,rc.bottom/650.f});
    width=int(std::ceil(rc.right/dpi)); height=int(std::ceil(rc.bottom/dpi));
    hot.clear();
    HDC mem=CreateCompatibleDC(dc);
    HBITMAP bmp=CreateCompatibleBitmap(dc,rc.right,rc.bottom);
    auto old=SelectObject(mem,bmp);
    {
        gd::Graphics g(mem);
        g.ScaleTransform(dpi,dpi);
        Viewport v(*this,g);
        v.header(); v.docks(); v.viewport(); v.timeline(); v.overlays();
    }
    BitBlt(dc,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);
    SelectObject(mem,old); DeleteObject(bmp); DeleteDC(mem);
}
}
