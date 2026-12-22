#pragma once
#include "editor.h"
namespace cw {
namespace gd=Gdiplus;
constexpr Pixel bg=0xff111318,panel=0xff1a1d24,surface=0xff232730,field=0xff14171c,
    border=0xff30343e,muted=0xffa2a9b8,soft=0xff818a9c,text=0xffeef0f6,teal=0xff65e3c2,
    selected=0xff203c3b,deep=0xff132c2a,lift=0xff303642,accent=0xffa7f5e0;
constexpr wchar_t saveGlyph=0xe74e,plus=0xe710,minus=0xe738,more=0xe712,down=0xe70d,
    folder=0xe8e5,play=0xe768,pause=0xe769,next=0xe893,prev=0xe892,undo=0xe7a7,
    redo=0xe7a6,copyGlyph=0xe8c8,trash=0xe74d,upGlyph=0xe70e,exportGlyph=0xe74a,
    pencil=0xe70f,hand=0xe815,eye=0xe7b3,hidden=0xed1a,grid=0xe80a,fit=0xe740,
    moveGlyph=0xe8f0,onionGlyph=0xe8b1,colorGlyph=0xe790,eraserGlyph=0xe75c,
    pickerGlyph=0xef3c,importGlyph=0xe898,back=0xe72b,forward=0xe72a;

struct Canvas {
    Editor& e;
    gd::Graphics& g;
    gd::FontFamily normal{L"Segoe UI"},bold{L"Segoe UI Semibold"},icons{L"Segoe MDL2 Assets"};
    Canvas(Editor& e_,gd::Graphics& g_):e(e_),g(g_) {
        g.SetTextRenderingHint(gd::TextRenderingHintClearTypeGridFit);
        g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
        g.SetInterpolationMode(gd::InterpolationModeNearestNeighbor);
        g.SetPixelOffsetMode(gd::PixelOffsetModeHalf);
    }
    void rect(Rect r,Pixel color,int radius=0,Pixel edge=0) {
        if(r.w<1||r.h<1) return;
        gd::SolidBrush brush(color);
        gd::Pen pen(edge,1.f);
        if(radius<1) {
            g.SetSmoothingMode(gd::SmoothingModeNone);
            g.FillRectangle(&brush,r.x,r.y,r.w,r.h);
            if(edge) g.DrawRectangle(&pen,r.x,r.y,r.w-1,r.h-1);
            g.SetSmoothingMode(gd::SmoothingModeAntiAlias);
            return;
        }
        int d=std::min({radius*2,r.w-1,r.h-1});
        if(d<1) return;
        gd::GraphicsPath path;
        int x=r.x+r.w-d-1,y=r.y+r.h-d-1;
        path.AddArc(r.x,r.y,d,d,180,90);
        path.AddArc(x,r.y,d,d,270,90);
        path.AddArc(x,y,d,d,0,90);
        path.AddArc(r.x,y,d,d,90,90);
        path.CloseFigure();
        g.FillPath(&brush,&path);
        if(edge) g.DrawPath(&pen,&path);
    }
    void line(int x,int y,int a,int b,Pixel c,float w=1) {
        gd::Pen pen(c,w); g.DrawLine(&pen,x,y,a,b);
    }
    void label(Rect r,const Name& s,Pixel color=text,int size=13,int weight=0,int align=0) {
        if(r.w<1 || s.empty()) return;
        gd::SolidBrush b(color);
        gd::Font font(weight==2?&icons:weight?&bold:&normal,float(size),gd::FontStyleRegular,gd::UnitPixel);
        gd::StringFormat fmt(gd::StringFormat::GenericTypographic());
        fmt.SetFormatFlags(gd::StringFormatFlagsNoWrap);
        fmt.SetAlignment(gd::StringAlignment(align));
        fmt.SetLineAlignment(gd::StringAlignmentCenter);
        fmt.SetTrimming(gd::StringTrimmingEllipsisCharacter);
        g.DrawString(s.c_str(),-1,&font,gd::RectF(float(r.x),float(r.y),float(r.w),float(r.h)),&fmt,&b);
    }
    void icon(Rect r,wchar_t code,Pixel color=muted,int size=15) {
        if(code==moveGlyph) {
            int x=r.cx(),y=r.cy();
            line(x-7,y,x+7,y,color); line(x,y-7,x,y+7,color);
            for(int sign:{-1,1}) for(int side:{-1,1}) {
                line(x+7*sign,y,x+4*sign,y+3*side,color);
                line(x,y+7*sign,x+3*side,y+4*sign,color);
            }
            return;
        }
        if(code==onionGlyph) {
            gd::Pen front(color),rear(soft);
            g.DrawEllipse(&rear,r.cx()-8,r.cy()-5,10,10);
            g.DrawEllipse(&front,r.cx()-2,r.cy()-5,10,10);
            return;
        }
        label(r,Name(1,code),color,size,2,1);
    }
    void add(Rect r,int id,Name tip=L"") { e.hot.push_back({r,id,std::move(tip)}); }
    void button(Rect r,int id,Name s,bool on=false,Name tip=L"",wchar_t code=0,bool primary=false) {
        bool hover=e.hover==id;
        if(primary || on || hover) rect(r,primary?(hover?accent:teal):on?selected:lift,6);
        Pixel color=primary?deep:on?teal:hover?text:muted;
        if(code) icon({r.x+3,r.y,30,r.h},code,color,14);
        label({r.x+(code?22:0),r.y,r.w-(code?24:0),r.h},s,color,13,1,1);
        add(r,id,std::move(tip));
    }
    void action(Rect r,int id,wchar_t code,Name tip,bool on=false,bool enabled=true,int size=15) {
        if(enabled && (e.hover==id || on)) rect(r,on?selected:lift,6);
        icon(r,code,!enabled?0xff515967:on?teal:e.hover==id?text:muted,size);
        if(enabled) add(r,id,std::move(tip));
    }
    void segments(Rect r,int id,std::initializer_list<const wchar_t*> names,int cur) {
        rect(r,field,7,border);
        int n=int(names.size()),i=0;
        for(auto name:names) {
            int x=(r.w-6)*i/n,nextX=(r.w-6)*(i+1)/n;
            Rect b{r.x+3+x,r.y+3,nextX-x,r.h-6};
            if(i==cur || e.hover==id+i) rect(b,i==cur?lift:surface,5);
            label(b,name,i==cur?text:muted,12,1,1);
            add(b,id+i); ++i;
        }
    }
    void sprite(const Image& im,Rect r,bool crop=false) {
        int x=0,y=0,w=im.w,h=im.h;
        if(crop) {
            x=im.w;y=im.h;
            int xmax=-1,ymax=-1;
            for(int j=0;j<im.h;j++) for(int i=0;i<im.w;i++) if(im.get(i,j)>>24) {
                x=std::min(x,i); y=std::min(y,j); xmax=std::max(xmax,i); ymax=std::max(ymax,j);
            }
            w=xmax-x+1; h=ymax-y+1;
            if(w<=0||h<=0) return;
        }
        gd::Bitmap bmp(im.w,im.h,im.w*4,PixelFormat32bppARGB,
            reinterpret_cast<BYTE*>(const_cast<Pixel*>(im.px.data())));
        double scale=std::min(double(r.w)/w,double(r.h)/h);
        int dw=std::max(1,int(w*scale+.5)),dh=std::max(1,int(h*scale+.5));
        g.DrawImage(&bmp,gd::Rect(r.cx()-dw/2,r.cy()-dh/2,dw,dh),x,y,w,h,gd::UnitPixel);
    }
};
}
