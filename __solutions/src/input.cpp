#include "editor.h"
#include <cmath>

namespace cw {
int Editor::hit(int x,int y) const {
    for(auto it=hot.rbegin();it!=hot.rend();++it)
        if(it->box.has(x,y)) return it->id;
    return No;
}
void Editor::step(int n) {
    doc.frame=(doc.frame+n+doc.clip().count)%doc.clip().count;
    redraw();
}
void Editor::tick() {
    auto now=GetTickCount64();
    if(job.valid() && !active && !browsing && !playtest) finishJob();
    if(autoSave && !active && doc.version!=saved && backedUp!=doc.version && now>=due) {
        due=now+30000;
        try { backup(); } catch(...) { message(L"Recovery save failed · check folder access"); }
    }
    if(!notice.empty() && now>=toastUntil) { notice.clear(); redraw(); }
    if(hover && now-hoverSince>550 && now-hoverSince<600 && !playing) redraw();
    if(playtest) simulate(now);
    if(blendUntil) { redraw(); if(now>=blendUntil) blendUntil=0; }
    if(!playing || IsIconic(hwnd)) { lastTick=now; subframe=0; return; }
    int rate=doc.clip().fps;
    subframe+=(now-lastTick)*rate;
    lastTick=now;
    if(subframe>=1000) {
        int steps=int(subframe/1000);
        if(playtest) {
            actionFrames=std::max(0,actionFrames-steps);
            for(int i=0;i<std::min(steps,doc.clip().count);i++) {
                auto& evt=doc.clip().markers[((doc.frame+i+1)%doc.clip().count)*8+doc.dir].event;
                if(!evt.empty()) {signal=evt;message(evt);eventSound(evt);}
            }
        }
        step(steps%doc.clip().count);
    }
    subframe%=1000;
}
void Editor::adjust(int dx,int dy) {
    auto& t=doc.track().clips[doc.motion];
    for(int i=0;i<int(t.size());i++) {
        if(scope<2 && i%8!=doc.dir) continue;
        if(scope==0 && i/8!=doc.frame) continue;
        if(!dx && !dy) t[i].x=t[i].y=0;
        else {
            t[i].x=std::clamp(t[i].x+dx,-doc.p.w,doc.p.w);
            t[i].y=std::clamp(t[i].y+dy,-doc.p.h,doc.p.h);
        }
    }
}
void Editor::mark(int x,int y) {
    auto& c=doc.current();
    if(tool==Move) {
        if(x!=lastX||y!=lastY) adjust(x-lastX,y-lastY);
    } else {
        auto b=doc.p.pose(doc.layer,doc.motion,doc.frame,doc.dir);
        auto mesh=doc.p.sample(doc.layer,doc.motion,doc.frame,doc.dir).mesh;
        auto local=[&](double i,double j) {
            if(mesh.active()) {
                auto pos=mesh.inverse(i+.5,j+.5,doc.p.w,doc.p.h);
                i=pos.first-.5;j=pos.second-.5;
            }
            double co=cos(b.angle*3.141592653589793/180)/b.scale,si=sin(b.angle*3.141592653589793/180)/b.scale;
            double v=(j-b.y)*co-(i-b.x)*si;
            double u=(i-b.x)*co+(j-b.y)*si-b.bend*std::abs(v)*v/(doc.p.h*double(doc.p.h)*.25);
            return std::pair{int(round(std::clamp(u,-4096.,4096.)))+c.pinX,int(round(std::clamp(v,-4096.,4096.)))+c.pinY};
        };
        auto [tx,ty]=local(x,y);
        auto [sx,sy]=local(lastX,lastY);
        Image& im=c.edit(doc.p.w,doc.p.h);
        if(tool==Bucket) fill(im,tx,ty,ink);
        else stroke(im,sx,sy,tx,ty,tool==Eraser?0:ink,brush);
        doc.p.propagate(doc.layer,doc.motion,doc.frame,doc.dir);
    }
    cacheVer=~0ull;
    lastX=x; lastY=y; redraw();
}
void Editor::press(int x,int y,int button) {
    if(active) return;
    keyboard=false; focus=0; mx=x; my=y;
    int id=hit(x,y); hover=id; hoverSince=GetTickCount64();
    if(browsing) {
        if(id==BrowserBack||id==BrowserNext||id==AssetBrowser||id>=AssetOpen||id==AddAsset) execute(id);
        return;
    }
    if(playtest) { if(id==Playground || id==Game) execute(Playground); return; }
    if(button==2) {
        if(id>=SetLayer && id<Toggle) { doc.layer=id-SetLayer; menu(LayerMenu); }
        else if(id>=SetFrame && id<SetLayer) { execute(id); menu(FrameMenu); }
        else if(id>=SetMotion && id<Direction) { execute(id); menu(ClipMenu); }
        else if(id==Surface) menu(EditMenu);
        return;
    }
    if(button==1 && (id==DockLayers || id==DockMotions)) {
        active=id;SetCapture(hwnd);redraw();return;
    }
    if(button==1 && id>=DragTip && id<=DragHand) {
        if(id==DragTip && protectedEdit(Surface)) return;
        pause();commit();active=id;dragX=x;dragY=y;SetCapture(hwnd);return;
    }
    if(button==1 && (id==CurvePoint || (id>=MeshPoint && id<MeshPoint+9))) {
        if(protectedEdit(Surface)) return;
        pause(); commit(); active=id;
        auto& k=doc.current().key;
        if(!k.on) k=doc.p.sample(doc.layer,doc.motion,doc.frame,doc.dir);
        k.on=true;
        dragX=x;dragY=y;SetCapture(hwnd); if(id==CurvePoint)move(x,y);return;
    }
    if(button==1 && id>=SetFrame && id<SetLayer) {
        execute(id); active=id; SetCapture(hwnd); return;
    }
    if(button==1 && id>=ResizeLibrary && id<=ResizeTimeline) {
        active=id; SetCapture(hwnd); return;
    }
    if(id==Surface && (button==3 || tool==Pan)) {
        active=Center; dragX=x-panX; dragY=y-panY;
    } else if(button!=1) return;
    else if(id==Opacity) {
        if(protectedEdit(Opacity)) return;
        commit(); active=Opacity;
    } else if(id==Surface && art.has(x,y)) {
        pause();
        lastX=(x-art.x)*doc.p.w/art.w;
        lastY=(y-art.y)*doc.p.h/art.h;
        if(tool==Picker) {
            auto color=preview(doc.frame,doc.dir).get(lastX,lastY);
            if(color>>24) { ink=color|0xff000000; tool=Pen; }
            redraw(); return;
        }
        if(protectedEdit(Surface)) return;
        if(!doc.track().visible || (mode==Preview::Base && doc.layer!=0)) {
            message(L"Show the selected layer first"); return;
        }
        // A press that only pauses playback must preserve the undo stack.
        active=Surface;
        if(tool==Move) { dragX=0; redraw(); }
        else { commit(); mark(lastX,lastY); }
        if(tool==Bucket) { active=No; return; }
    } else if(id!=Surface) { execute(id); return; }
    if(active) { SetCapture(hwnd); move(x,y); }
}
void Editor::move(int x,int y) {
    keyboard=false; mx=x; my=y;
    int id=hit(x,y);
    if(id!=hover) { hover=id; hoverSince=GetTickCount64(); redraw(); }
    if(active>=MeshPoint && active<MeshPoint+9) {
        int n=active-MeshPoint;
        auto& values=doc.current().key.mesh.offset;
        values[2*n]=int16_t(std::clamp(int(round((x-art.x)*double(doc.p.w)/art.w-n%3*doc.p.w*.5)),-512,512));
        values[2*n+1]=int16_t(std::clamp(int(round((y-art.y)*double(doc.p.h)/art.h-n/3*doc.p.h*.5)),-512,512));
        cacheVer=~0ull;redraw();
    } else if(active==DragTip) {
        int a=int(round((x-art.x)*double(doc.p.w)/art.w-.5)),b=int(round((y-art.y)*double(doc.p.h)/art.h-.5));
        doc.p.ik(doc.layer,doc.motion,doc.frame,doc.dir,a,b,elbowUp);
        cacheVer=~0ull;redraw();
    } else if(active==DragHand || active==DragBox || active==SizeBox) {
        int dx=int(round((x-dragX)*double(doc.p.w)/art.w)),dy=int(round((y-dragY)*double(doc.p.h)/art.h));
        auto& markers=doc.clip().markers;
        for(int i=0;i<int(markers.size());++i) {
            if((scope<2 && i%8!=doc.dir)||(scope==0 && i/8!=doc.frame)) continue;
            auto src=past.back().clip().markers[i];
            auto& a=markers[i];
            auto shift=[](int v){return std::clamp(v,-4096,4096);};
            if(active==DragHand){a.handX=shift(src.handX+dx);a.handY=shift(src.handY+dy);}
            if(active==DragBox){a.x=shift(src.x+dx);a.y=shift(src.y+dy);}
            if(active==SizeBox){a.w=std::clamp(src.w+dx,0,4096);a.h=std::clamp(src.h+dy,0,4096);}
        }
        redraw();
    } else if(active==CurvePoint) {
        doc.current().key.curve=std::clamp(200*(curveBox.cy()-y)/curveBox.h,-100,100);
        cacheVer=~0ull;redraw();
    } else if(active==ResizeLibrary) { libraryW=std::clamp(swapDocks?width-x:x,182,320); redraw(); }
    else if(active==ResizeInspector) { inspectorW=std::clamp(swapDocks?x:width-x,248,390); redraw(); }
    else if(active==ResizeTimeline) { timelineH=std::clamp(height-y,136,316); redraw(); }
    else if(active==Center) {
        panX=x-dragX; panY=y-dragY; redraw();
    } else if(active==Opacity) {
        doc.track().alpha=std::clamp((x-opacity.x)*255/(opacity.w-1),0,255);
        cacheVer=~0ull; redraw();
    } else if(active==Surface) {
        int tx=int(std::floor(double(x-art.x)*doc.p.w/art.w));
        int ty=int(std::floor(double(y-art.y)*doc.p.h/art.h));
        if(tx!=lastX||ty!=lastY) {
            if(tool==Move && !dragX) { commit(); dragX=1; }
            mark(tx,ty);
        }
    }
}
void Editor::release() {
    int source=active, dest=hit(mx,my);
    active=No;
    if(source==DockLayers || source==DockMotions) {
        swapDocks=(source==DockMotions)==(mx>=width/2);redraw();
    }
    if(source>=SetFrame && source<SetLayer && dest>=SetFrame && dest<SetLayer && dest!=source) {
        int from=source-SetFrame,to=dest-SetFrame,stepBy=to>from?1:-1;
        if(std::max(from,to)<doc.clip().count) edit([&]{
            for(int i=from;i!=to;i+=stepBy) doc.p.swapFrame(doc.motion,i,i+stepBy);
            doc.frame=to;
        });
    }
    if(GetCapture()==hwnd) ReleaseCapture();
}
void Editor::scroll(int n) {
    if(active||playtest) return;
    if(browsing) { libraryPage(page-n); return; }
    if(items.has(mx,my)) layerScroll-=n;
    else if(clips.has(mx,my)) clipScroll-=n;
    else if(stage.has(mx,my) && view==0) execute(n>0?ZoomIn:ZoomOut);
    else { pause(); step(-n); }
    redraw();
}
void Editor::keys(int vk) {
    if(active) return;
    if(browsing) {if(vk==VK_ESCAPE)execute(AssetBrowser);return;}
    bool shift=GetKeyState(VK_SHIFT)<0;
    if(vk>='A'&&vk<='Z'&&GetKeyState(VK_CONTROL)>=0&&shortcuts[vk-'A']) {
        execute(shortcuts[vk-'A']);return;
    }
    if(GetKeyState(VK_CONTROL)<0) {
        switch(vk) {
        case 'O':execute(Open);break; case 'N':execute(NewDoc);break;
        case 'S':execute(shift?SaveAs:Save);break; case 'I':execute(shift?Replace:Import);break;
        case 'E':execute(ExportMenu);break; case 'D':execute(DupFrame);break;
        case 'C':execute(Copy);break; case 'V':execute(Paste);break;
        case 'Z':execute(shift?Redo:Undo);break; case 'Y':execute(Redo);break;
        }
        return;
    }
    if(vk>='1' && vk<='8') { execute(Direction+vk-'1'); return; }
    if(vk>=VK_LEFT && vk<=VK_DOWN) {
        if(protectedEdit(Surface)) return;
        int amount=shift?5:1; pause();
        edit([&]{adjust(((vk==VK_RIGHT)-(vk==VK_LEFT))*amount,((vk==VK_DOWN)-(vk==VK_UP))*amount);});
        return;
    }
    switch(vk) {
    case VK_TAB: {
        if(hot.empty()) return;
        int i=0,n=int(hot.size());
        while(i<n && hot[i].id!=focus) i++;
        if(i==n) i=shift?0:-1;
        keyboard=true; focus=hot[(n+i+(shift?-1:1))%n].id; redraw(); break;
    }
    case VK_RETURN: if(keyboard) for(const auto& item:hot) if(item.id==focus) {execute(focus);break;} break;
    case VK_ESCAPE: keyboard=false; focus=0; view=0; mode=Preview::Outfit; tool=Move; redraw(); break;
    case VK_F1:execute(Help);break;
    case VK_SPACE:execute(Play);break;
    case VK_OEM_COMMA:execute(Prev);break; case VK_OEM_PERIOD:execute(Next);break;
    case VK_DELETE:execute(Clear);break;
    case 'B':execute(Tool+int(Pen));break; case 'E':execute(Tool+int(Eraser));break;
    case 'V':execute(Tool+int(Move));break; case 'I':execute(Tool+int(Picker));break;
    case 'H':execute(Tool+int(Pan));break; case 'F':execute(Tool+int(Bucket));break;
    case 'M':execute(Mirror);break; case 'G':execute(Lines);break;
    case 'O':execute(Onion);break; case '0':execute(Fit);break;
    case VK_OEM_PLUS: case VK_ADD:execute(ZoomIn);break;
    case VK_OEM_MINUS: case VK_SUBTRACT:execute(ZoomOut);break;
    }
}
}

namespace cw {
void Editor::gameKey(int vk,bool down) {
    if(vk<0||vk>=256) return;
    if(vk==VK_ESCAPE && down) {execute(Playground);return;}
    if(vk==VK_SPACE && down && !held[vk] && !actionFrames) {
        doc.motion=doc.p.states[3];doc.frame=0;
        actionFrames=doc.clip().count;lastTick=GetTickCount64();subframe=0;
    }
    held[vk]=down;
}
void Editor::simulate(uint64_t now) {
    if(now-lastMove<16)return;
    lastMove=now;
    int dx=int(held['D']||held[VK_RIGHT])-int(held['A']||held[VK_LEFT]);
    int dy=int(held['S']||held[VK_DOWN])-int(held['W']||held[VK_UP]);
    bool running=held[VK_SHIFT];
    if(dx||dy) {
        constexpr int directionsGrid[3][3]={{5,4,3},{6,0,2},{7,0,1}};
        doc.dir=directionsGrid[dy+1][dx+1];
        walkX=std::clamp(walkX+dx*(running?4:2),-stage.w/3,stage.w/3);
        walkY=std::clamp(walkY+dy*(running?3:1),-45,50);
        travel=(travel-dx*(running?3:1))%14400;
        redraw();
    }
    int m=doc.p.states[actionFrames?3:(dx||dy)?(running?2:1):0];
    if(m!=doc.motion) {doc.motion=m;doc.frame=0;subframe=0;lastTick=now;redraw();}
}
}
