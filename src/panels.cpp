#include "ui.hpp"

namespace aster {
namespace {
constexpr float fullHeight=862, fullWidth=820, rail=74;
constexpr float iconHeight=472,categoryHeight=554;
constexpr float topMargin=61, bottom=topMargin+fullHeight;

bool horizontal(Edge edge) { return edge==Edge::Left || edge==Edge::Right; }

ImVec2 midpoint(Rect r,Edge edge) {
    if (horizontal(edge)) return {edge==Edge::Left?r.x:r.r(),r.cy()};
    return {r.cx(),edge==Edge::Top?r.y:r.b()};
}

float snap(float value,float stop,float distance) {
    return std::abs(value-stop)<=distance?stop:value;
}

float sideWidth(int side,bool compact,const Panels& p) {
    return compact?rail:std::min(p.width,std::abs(side)==1?264.f:328.f);
}

struct Geometry {
    Rect body,area,nav,bar;
};

Geometry geometry(int side,int header,bool compact,const Panels& p) {
    const bool docked=std::abs(side)==1, vertical=header!=0, inside=std::abs(header)==1;
    float nw=sideWidth(side,compact,p),nwInside=docked?nw:0.f;
    float bw=inside?p.railWidth:0.f;
    float left=(side<0?nwInside:0)+(header<0?bw:0);
    bool fullSide=docked && p.fullInset && !vertical;
    float avail=fullWidth-(fullSide?nw:0);
    bool shortTop=!vertical && p.topWidth<avail-1;
    float panelTop=(vertical || p.topInside || shortTop)?topMargin:0;
    float contentTop=vertical || shortTop?topMargin:panelTop+p.topHeight;
    Rect b{0,panelTop,fullWidth,bottom-panelTop};
    Rect a{left,contentTop,fullWidth-nwInside-bw,bottom-contentTop};
    float ny=fullSide?panelTop:contentTop;
    Rect n{side<0?(docked?0.f:-nw):(docked?fullWidth-nw:fullWidth),ny,nw,bottom-ny};
    if (!docked) {
        n.h=p.height==0?b.h:std::clamp(p.height,compact?iconHeight:categoryHeight,b.h);
        n.y=b.cy()-n.h/2;
    }
    float hw=std::min(avail,p.topWidth);
    Rect h{(fullSide && side<0?nw:0)+(avail-hw)/2,shortTop?0:panelTop,hw,p.topHeight};
    if (shortTop) h.h=std::min(h.h,topMargin);
    if (vertical) {
        float w=p.railWidth,height=inside?fullHeight:p.railHeight;
        h={header<0?(inside?0.f:-w):(inside?fullWidth-w:fullWidth),
           topMargin+(fullHeight-height)/2,w,height};
    }
    return {b,a,n,h};
}
}

float UI::sidebarWidth() const {
    return sideWidth(side,compact,panels);
}

bool UI::joinedSidebar() const {
    if(std::abs(side)!=2 || (dragging && drag==Drag::Side)) return false;
    float gap=side<0?nav.r()-body.x:nav.x-body.r();
    return std::abs(gap)<1 && std::abs(nav.y-body.y)<1 && std::abs(nav.b()-body.b())<1;
}

void UI::switchSidebar() {
    compact=!compact;
    if (compact) {
        if (std::abs(side)==2 && panels.height>0) panels.height=iconHeight;
    } else {
        if(std::abs(header)==1 && std::abs(side)==1) header*=2;
        panels.width=std::max(264.f,panels.width);
        if(panels.height>0 && panels.height<categoryHeight) panels.height=std::min(fullHeight,574+35*float(data.pins.size()));
    }
}

void UI::fullLeft() {
    if(header==-2) header=2;
    side=-2;
    compact=false;
    panels.fullInset=false;
    panels.width=264;
    panels.height=0;
}

void UI::fitPanels() {
    auto size=ImGui::GetIO().DisplaySize;
    // Keep external panels attached to the outside edge, even on a narrow window.
    float left=side==-2?sidebarWidth():0;
    float right=side==2?sidebarWidth():0;
    if(header==-2) left+=panels.railWidth;
    if(header==2) right+=panels.railWidth;
    float natural=std::max(1.08f,size.y/1280);
    float target=std::max(.01f,std::min({natural*activeZoom,size.x/(fullWidth+left+right+34),size.y/963}));
    scale=target;
    float room=(size.x-fullWidth*scale)*.5f;
    offset.x=std::clamp(offset.x,left*scale-room,room-right*scale);
}

void UI::resizePanels() {
    bool resizing=drag==Drag::Resize;
    if (!resizing) {
        grip.index=-1;
        if (drag!=Drag::None || modal>=0 || pop!=Popup::None) return;
        float nearest=8.f;
        bool within=false;
        for(int i=0;i<8;++i) {
            Rect r=i<4?nav:bar;
            Edge edge=Edge(i%4);
            auto p=midpoint(r,edge);
            float dx=std::abs(mouse.x-p.x),dy=std::abs(mouse.y-p.y);
            float across=horizontal(edge)?dx:dy;
            float along=horizontal(edge)?dy:dx;
            float length=horizontal(edge)?r.h:r.w;
            if (across>=8 || along>length*.5f-12) continue;
            // Either panel can own a shared edge. Respect which side the pointer is on.
            bool inside=r.contains(mouse);
            if (across>nearest || (across==nearest && (!inside || within))) continue;
            within=inside;
            nearest=across;
            grip.index=i;
        }
        if(grip.index<0 || !click) return;
        drag=Drag::Resize;
        grip.initial=panels;
        grip.scale=scale;
        grip.pointer=ImGui::GetIO().MousePos;
        source=grip.index<4?nav:bar;
    }
    consumed=true;
    auto now=ImGui::GetIO().MousePos;
    if (!ImGui::IsMousePosValid(&now)) return;
    Edge edge=Edge(grip.index%4);
    const auto& base=grip.initial;
    float dx=(now.x-grip.pointer.x)/grip.scale;
    float dy=(now.y-grip.pointer.y)/grip.scale;
    float grow=horizontal(edge)?(edge==Edge::Left?-dx:dx):(edge==Edge::Top?-dy:dy);
    if (!dragging && std::abs(grow)<4) return;
    dragging=true;
    if(grip.index<4) {
        if(horizontal(edge)) {
            float width=std::clamp(source.w+grow,rail,std::abs(side)==1?264.f:328.f);
            // A decisive pull steps between the labeled panel and the icon rail.
            if (released) {
                if(source.w<=rail+1 && grow>38 && width<225) width=264;
                else if(width<190) width=rail;
                else if(width<224) width=224;
                width=snap(width,264,15);
            }
            compact=width<=rail+.5f;
            if (released && std::abs(side)==2 && base.height>0) {
                if(compact) panels.height=iconHeight;
                if(!compact && base.height<categoryHeight) panels.height=categoryHeight;
            }
            if(!compact) {
                panels.width=width;
                if (std::abs(header)==1 && std::abs(side)==1) header*=2;
            }
        } else {
            if(std::abs(side)==1) {
                if(grow>=0) { panels.fullInset=true; return; }
                if (header==2*side) header=-header;
                side*=2; panels.fullInset=false;
            }
            float minHeight=compact?iconHeight:categoryHeight;
            float height=std::clamp(source.h+2*grow,minHeight,body.h);
            if(released) {
                float pins=std::min(body.h,574+35*float(data.pins.size()));
                if (!compact && height<610) height=categoryHeight;
                if (compact && grow<-40 && source.h>810) height=iconHeight;
                if (compact && grow>40 && source.h<510) height=body.h;
                if (!compact && height>categoryHeight) height=snap(height,pins,39);
                height=snap(height,body.h,40);
            }
            panels.height=height>=body.h?0:height;
        }
    } else if (header==0) {
        if (horizontal(edge)) {
            panels.topWidth=std::clamp(source.w+2*grow,438.f,fullWidth);
            float available=fullWidth-(panels.fullInset && std::abs(side)==1?sidebarWidth():0.f);
            if (released && panels.topWidth>=available-32) panels.topWidth=fullWidth;
        } else {
            // The recording keeps the standard bar height as labels fold in.
            // Pulling farther adds vertical room without stretching the icons.
            if(grow>16) panels.iconsOnly=false;
            else if(grow<-16) panels.iconsOnly=true;
            else panels.iconsOnly=base.iconsOnly;
            float travel=grow;
            if(base.iconsOnly && grow>0) travel=std::max(0.f,grow-70);
            panels.topHeight=std::clamp(base.topHeight+travel,52.f,96.f);
            if (released && panels.topHeight<70) panels.topHeight=61;
        }
    } else if(horizontal(edge)) {
        panels.railWidth=std::clamp(base.railWidth+grow,54.f,100.f);
        if (released) panels.railWidth=snap(panels.railWidth,65,6);
    } else {
        if(std::abs(header)==1) {
            if(grow>=0) return;
            if (side==header*2) side=-side;
            header*=2;
        }
        panels.railHeight=std::clamp(source.h+2*grow,438.f,fullHeight);
        if(released) panels.railHeight=snap(panels.railHeight,fullHeight,38);
    }
}

void UI::drawGrips() {
    for(int i=0;i<8;++i) {
        bool selected=i==grip.index && modal<0 && pop==Popup::None;
        auto edge=Edge(i%4);
        auto& glow=grip.light[i];
        glow=ease(glow,selected?1.f:0.f,25);
        if (selected) ImGui::SetMouseCursor(horizontal(edge)?ImGuiMouseCursor_ResizeEW:ImGuiMouseCursor_ResizeNS);
        if (glow<.01f) continue;
        Rect r=i<4?nav:bar;
        auto p=midpoint(r.inset(4),edge);
        float length=24+8*glow;
        Rect handle=horizontal(edge)?Rect{p.x-1,p.y-length/2,2,length}:Rect{p.x-length/2,p.y-1,length,2};
        box(handle,fade(t.accent,glow*(drag==Drag::Resize?1.f:.78f)),1);
    }
}

void UI::layout() {
    nextSide=side; nextHeader=header;
    drop={};
    bool movingPanel=dragging && (drag==Drag::Side || drag==Drag::Header);
    if (movingPanel) {
        int dir=mouse.x<410?-1:1;
        bool outer=mouse.x<0 || mouse.x>fullWidth;
        bool corner=mouse.y<topMargin && (mouse.x<100 || mouse.x>720) && header==0;
        bool topIn=mouse.y>=topMargin;
        Panels target=panels;
        if (drag==Drag::Side) {
            nextSide=dir*(outer?2:1);
            target.fullInset=corner && !outer;
            if (outer && std::abs(side)==1) target.height=compact?iconHeight:0.f;
        } else {
            nextHeader=mouse.y<145 && !outer?0:dir*(outer?2:1);
            if (nextHeader==0) {
                if (header!=0) target.iconsOnly=topIn;
                target.topInside=topIn;
                target.topWidth=fullWidth;
                target.fullInset=false;
            }
        }
        if (nextHeader==nextSide) {
            if (drag==Drag::Side) nextHeader=-nextHeader;
            else nextSide=-nextSide;
        }
        bool slim=compact || (std::abs(nextHeader)==1 && std::abs(nextSide)==1);
        if (released) {
            panels=target;
            header=nextHeader;
            side=nextSide;
            compact=slim;
        } else {
            auto preview=geometry(nextSide,nextHeader,slim,target);
            drop=drag==Drag::Side?preview.nav:preview.bar;
        }
    }
    const auto g=geometry(side,header,compact,panels);
    animate(body,g.body); animate(area,g.area); animate(nav,g.nav); animate(bar,g.bar,26);
    if (movingPanel && !released) {
        Rect& r=drag==Drag::Side?nav:bar;
        r.x=mouse.x-grab.x; r.y=mouse.y-grab.y;
    }
}
}

