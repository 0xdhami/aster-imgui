#include "ui.hpp"

namespace aster {
void systemMotion(bool reduced) { menu().reduced=reduced; }

float UI::progress(float age,float duration,float delay) const {
    // Solve x(t) for cubic-bezier(.23, 1, .32, 1). Entrance times are in
    // seconds, so the stagger stays the same on a 60 or 240 Hz display.
    float x=clamp((age-(reduced?0.f:delay))/duration);
    if (x<=0 || x>=1) return x;
    float u=x;
    for (int i=0;i<4;i++) {
        float error=((.73f*u-.42f)*u+.69f)*u-x;
        u=clamp(u-error/((2.19f*u-.84f)*u+.69f));
    }
    return 1-(1-u)*(1-u)*(1-u);
}
void UI::updateMotion() {
    intro=std::min(1.f,intro+dt);
    pageAge=std::min(1.f,pageAge+dt);
    tabAge=std::min(1.f,tabAge+dt);
    popupAge=std::min(1.f,popupAge+dt);
    dialogAge=std::min(1.f,dialogAge+dt);
    badge=ease(badge,unread?1.f:0.f,25);
    favoriteFill=ease(favoriteFill,favorites?1.f:0.f);
    activeZoom=reduced?zoom:ease(activeZoom,zoom,23);
    dragLift=ease(dragLift,dragging?1.f:0.f,25);
    if(reduced) wipe=1;
    if(pageAge>=.12f) outgoing.clear();
}
void UI::react(Feedback& f,Rect r,bool active) {
    if (passive) return;
    bool over=hover(r);
    bool pointer=ImGui::GetIO().MouseSource!=ImGuiMouseSource_TouchScreen;
    f.hover=ease(f.hover,(over && pointer)||active?1.f:0.f,22);
    f.press=ease(f.press,down && over && r.contains(pressed)?1.f:0.f,25);
}
void UI::transform(int start,ImVec2 pivot,float factor,float dy,float coverage,float angle) {
    if (reduced) {factor=1;dy=0;angle=0;}
    if(factor==1 && dy==0 && coverage==1 && angle==0) return;
    float cs=factor*std::cos(angle),sn=factor*std::sin(angle);
    for(int i=start;i<dl->VtxBuffer.Size;i++) {
        auto& v=dl->VtxBuffer[i];
        float x=v.pos.x-pivot.x,y=v.pos.y-pivot.y;
        v.pos={pivot.x+cs*x-sn*y,pivot.y+sn*x+cs*y+dy*scale};
        if (coverage<1) v.col=fade(v.col,coverage);
    }
}
void UI::turn(Icon i,float x,float y,float size,Color c,float angle) {
    int start=dl->VtxBuffer.Size;
    icon(i,x,y,size,c);
    transform(start,at(x,y),1,0,1,angle);
}
void UI::shade(Rect r,float radius,Color tint,Color edge) {
    // The narrow highlight catches the upper edge. Keep the lower edge subdued.
    int start=dl->VtxBuffer.Size;
    box(r,tint,radius,edge);
    float y=at(0,r.y).y;
    float inverse=1/std::max(1.f,r.h*scale);
    for(int i=start;i<dl->VtxBuffer.Size;i++) {
        auto& v=dl->VtxBuffer[i];
        float a=clamp((v.pos.y-y)*inverse);
        if ((v.col>>24)<64) v.col=fade(v.col,1-.58f*a);
        else {
            float tintWeight=(1-a)*(1-a);
            auto highlight=(t.text&0xffffffu)|(v.col&0xff000000u);
            v.col=blend(v.col,highlight,.018f*tintWeight);
        }
    }
}
void UI::glass(Rect r,float radius,Color tint,float strength,bool live) {
    gfx::glass(dl,at(r.x,r.y),at(r.r(),r.b()),radius*scale,fade(t.glassFilter,opacity),live);
    shade(r,radius,fade(tint,strength),t.tint(.17f));
}
}


namespace aster {
void UI::caption(Caption& value,float x,float y,const std::string& label,float size,Color ink,float align) {
    if (!passive) {
        if (value.label!=label) {
            value.age=value.label.empty()?1.f:0;
            value.label=label;
        }
        value.age=std::min(1.f,value.age+dt);
    }
    float phase=progress(value.age,.15f);
    int start=dl->VtxBuffer.Size;
    text(x,y,label,size,ink,true,align);
    transform(start,at(x,y),1,4*(1-phase),phase);
}

void UI::hint(Rect r,const std::string& label) {
    if (!hover(r) || down || ImGui::GetIO().MouseSource==ImGuiMouseSource_TouchScreen) return;
    pendingHint=label;
    pendingAnchor=r;
}

void UI::drawHint() {
    if (modal>=0 || pop!=Popup::None || down) pendingHint.clear();
    if (!pendingHint.empty() && hintText==pendingHint) hintDelay+=dt;
    else hintDelay=0;
    hintAlpha=ease(hintAlpha,hintDelay>.45f?1.f:0.f,25);
    if (!pendingHint.empty() && hintAlpha<.015f) {
        hintText=pendingHint;
        hintAnchor=pendingAnchor;
    }
    pendingHint.clear();
    if(hintAlpha<.01f) return;
    float w=width(hintText,15.3f)+24;
    auto screen=ImGui::GetIO().DisplaySize;
    float left=(8-origin.x)/scale,right=(screen.x-origin.x-8)/scale-w;
    float top=(8-origin.y)/scale,bottom=(screen.y-origin.y-8)/scale-32;
    Rect q{hintAnchor.cx()-w/2,hintAnchor.b()+8,w,32};
    if (nav.contains({hintAnchor.cx(),hintAnchor.cy()}) || header!=0) {
        q.x=hintAnchor.cx()>410?hintAnchor.x-w-10:hintAnchor.r()+10;
        q.y=hintAnchor.cy()-16;
    }
    q.x=std::clamp(q.x,left,std::max(left,right));
    q.y=std::clamp(q.y,top,std::max(top,bottom));
    int start=dl->VtxBuffer.Size;
    box(q,fade(t.top,.98f),11,t.tint(.15f));
    text(q.cx(),q.cy(),hintText,15.3f,t.text,true,.5f);
    transform(start,at(q.cx(),q.cy()),.97f+.03f*hintAlpha,-3*(1-hintAlpha),hintAlpha);
}
}

