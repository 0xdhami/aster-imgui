#include "ui.hpp"

namespace aster {
Color blend(Color a,Color b,float t) {
    Color c=0;
    for(int i=0;i<32;i+=8)
        c|=Color(mix(float((a>>i)&255),float((b>>i)&255),clamp(t))+.5f)<<i;
    return c;
}
float UI::ease(float from,float to,float speed) const {
    return std::abs(from-to)<.001f?to:mix(to,from,std::exp(-dt*speed));
}
void UI::animate(Rect& a,Rect b,float speed) const {
    if (reduced) { a=b;return; }
    a={ease(a.x,b.x,speed),ease(a.y,b.y,speed),ease(a.w,b.w,speed),ease(a.h,b.h,speed)};
}
void UI::box(Rect r,Color c,float radius,Color line,ImDrawFlags flags) {
    if (r.w<=0 || r.h<=0) return;
    auto a=at(r.x,r.y),b=at(r.r(),r.b());
    if (c) dl->AddRectFilled(a,b,fade(c,opacity),radius*scale,flags);
    if (line) dl->AddRect(a,b,fade(line,opacity),radius*scale,flags,std::max(1.f,scale));
}
void UI::shadow(Rect r,float radius,float a) {
    // Draw the penumbra as a ring. Stacking filled rectangles here costs
    // several full-screen passes on integrated graphics.
    for (int i=1;i<=12;++i) {
        Rect b=r.inset(-i*1.35f);
        b.y+=1.6f;
        float f=1-i/13.f;
        dl->AddRect(at(b.x,b.y),at(b.r(),b.b()),fade(rgb(0),opacity*a*f*f),
                    (radius+i*1.35f)*scale,0,1.6f*scale);
    }
}
void UI::dot(float x,float y,float radius,Color c) {
    dl->AddCircleFilled(at(x,y),radius*scale,fade(c,opacity),32);
}
void UI::rule(float x,float y,float w) {box({x,y,w,1},t.tint(.09f));}
void UI::clip(Rect r) { dl->PushClipRect(at(r.x,r.y),at(r.r(),r.b()),true); }
void UI::endClip() { dl->PopClipRect(); }
void UI::icon(Icon i,float x,float y,float s,Color c) { gfx::icon(dl,i,at(x,y),s*scale,fade(c,opacity)); }
float UI::width(const std::string& s,float size,bool bold) const {
    return gfx::font(bold)->CalcTextSizeA(size,FLT_MAX,0,s.c_str()).x;
}
void UI::text(float x,float y,const std::string& s,float size,Color c,bool bold,float align) {
    if (align) x-=align*width(s,size,bold);
    auto p=at(x,y-size/2);
    // ImGui snaps the baseline to integers. Move the whole run together at subpixel offsets.
    ImVec2 base{std::round(p.x),std::round(p.y)};
    int firstVertex=dl->VtxBuffer.Size;
    dl->AddText(gfx::font(bold),size*scale,base,fade(c,opacity),s.c_str());
    // Reveal glyphs in reading order without changing their advance or wrapping.
    int span=std::max(4,dl->VtxBuffer.Size-firstVertex);
    for (int i=firstVertex;i<dl->VtxBuffer.Size;i++) {
        auto& v=dl->VtxBuffer[i].pos;
        v.x+=p.x-base.x; v.y+=p.y-base.y;
        if (reveal<1) {
            float t0=reduced?reveal:clamp(reveal*1.55f-.55f*((i-firstVertex)/4*4)/span);
            auto& col=dl->VtxBuffer[i].col;
            col=fade(col,t0);
            if(!reduced) v.y+=(1-t0)*size*.22f*scale;
        }
    }
}
std::vector<std::string> UI::wrap(const std::string& s,float w) const {
    std::vector<std::string> lines;
    size_t start=0;
    while(start<s.size()) {
        auto end=s.find(' ',start);
        while(end!=std::string::npos) {
            auto next=s.find(' ',end+1);
            if (width(s.substr(start,next-start),16.2f,false)>w) break;
            end=next;
        }
        lines.emplace_back(s.substr(start,end-start));
        if (end==std::string::npos) break;
        start=end+1;
    }
    return lines;
}
const std::vector<std::string>& UI::linesFor(Card& c,float w) const {
    float usable=std::floor(w*4)/4-(c.kind==Kind::Detail?72:36);
    if (c.lineWidth!=usable) {
        c.lines=wrap(c.description,usable);
        c.lineWidth=usable;
    }
    return c.lines;
}
bool UI::hover(Rect r) const { return !blocked && !dragging && r.contains(mouse); }
bool UI::hit(Rect r) {
    if (!hover(r)) return false;
    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
    if (!released || consumed || !r.contains(pressed)) return false;
    consumed=true;
    return true;
}
bool UI::start(Rect r,Drag k,int id) {
    if (drag!=Drag::None || !click || consumed || !hover(r)) return false;
    drag=k; picked=id; source=r; grab={mouse.x-r.x,mouse.y-r.y};
    return true;
}
void UI::notify(std::string s) {alert=std::move(s); alertTime=2.2f;}
void UI::change(int group,int tab) {
    int oldTab=data.categories[category].current;
    bool lateral=group==category && tab!=oldTab;
    pageDir=(lateral?tab<oldTab:group<category)?-1.f:1.f;
    pageAcross=lateral?1.f:0.f;
    if(group!=category) tabAge=0;
    outgoing=lastPage;
    pageAge=0;
    category=group; data.categories[group].current=tab;
    scroll=targetScroll=0;
    for (auto& c:data.cards) c.visible=false;
}
void UI::sidebar(Rect r) {
    bool detached=std::abs(side)==2;
    bool moving=dragging && drag==Drag::Side;
    bool floating=(detached && !joinedSidebar()) || moving;
    float fold=clamp((214-r.w)/140);
    float fadeWidth=compact || sidebarWidth()<224?50.f:10.f;
    float labels=clamp((r.w-214)/fadeWidth);
    float space=clamp((r.w-214)/50);
    bool slim=labels==0;
    float x=r.x,y=r.y;
    if (floating) {
        bool attached=!moving && std::abs(side<0?r.r()-body.x:r.x-body.r())<1;
        Rect pane=r;
        if(attached) {
            // Clip the inside corners flat against the long edge of the menu.
            Rect bounds=r.inset(-24);
            if(side>0) {bounds.x+=24;pane.x-=23;}
            bounds.w-=24;
            pane.w+=23;
            clip(bounds);
        }
        shadow(pane,21);
        glass(pane,21,t.window,t.glassOpacity,moving);
        if(attached) {
            endClip();
            box({side<0?r.r()-1:r.x,r.y,1,r.h},t.tint(.09f));
        }
    } else box({side<0?r.r()-1:r.x,r.y,1,r.h},t.tint(.09f));
    clip(r);
    Rect brand{x,y,r.w,76};
    react(logoFx,brand);
    int logoStart=dl->VtxBuffer.Size;
    float logo=mix(x+mix(32,58,space),r.cx(),fold);
    float ly=y+38;
    dot(logo,ly,21,t.accent);
    auto white=fade(rgb(0xfcffff),opacity);
    auto pt=[&](float a,float b){ return at(logo+a,ly+b); };
    // Four tapered rays and two curved streaks share the circular badge.
    const ImVec2 points[]={pt(-5,-6),pt(-2,-1),pt(3,2),pt(-2,5),pt(-5,10),
                           pt(-8,5),pt(-13,2),pt(-8,-1)};
    dl->AddConcavePolyFilled(points,8,white);
    dl->PathLineTo(pt(-3,-6));
    dl->PathBezierCubicCurveTo(pt(3,-9),pt(11,-11),pt(16,-12));
    dl->PathBezierCubicCurveTo(pt(10,-9),pt(5,-6),pt(0,-1));
    dl->PathFillConvex(white);
    dl->PathLineTo(pt(-3,10));
    dl->PathBezierCubicCurveTo(pt(0,4),pt(8,3),pt(14,-3));
    dl->PathBezierCubicCurveTo(pt(11,2),pt(5,6),pt(-3,10));
    dl->PathFillConvex(white);
    transform(logoStart,at(logo,ly),1+.045f*logoFx.hover-.085f*logoFx.press,
              0,1,-.12f*logoFx.hover+.08f*logoFx.press);
    float before=opacity;
    reveal=progress(intro,.25f,.03f);
    opacity*=labels;
    if (!slim) {
        float tx=logo+34+3*space;
        text(tx,y+29,"Aster",18.8f,t.text);
        text(tx,y+48,"discord.gg/example",15.3f,fade(t.body,.9f),false);
    }
    opacity=before;
    reveal=1;
    if (hit(brand)) switchSidebar();
    start(brand,Drag::Side);
    rule(x,y+76,r.w);
    opacity*=labels;
    if (!slim) {
        text(x+21,y+101,"Gameplay",17.2f,fade(t.body,.96f));
        text(x+21,y+259,"Overlays",17.2f,fade(t.body,.96f));
        text(x+21,y+460,"Tools",17.2f,fade(t.body,.96f));
    }
    opacity=before;
    constexpr float row[]={135,179,223,293,337,381,425,495};
    auto cy=[&](int i){return mix(row[i],std::max(104.f,r.h*.5f-156)+44*i,fold);};
    // Interpolate in row space so the selection stays aligned as the rail folds.
    selectedRow=reduced?float(category):ease(selectedRow,float(category),23);
    int first=int(selectedRow);
    float selectY=mix(cy(first),cy(int(std::ceil(selectedRow))),selectedRow-first);
    float w=mix(r.w-22-8*space,40,fold);
    float xx=mix(x+10,r.cx()-20,fold);
    box({xx,y+selectY-20,w,40},t.active(),20,fade(t.accent,.55f));
    for (int i=0;i<8;i++) {
        float show=progress(intro,.20f,.03f*(1+i/2));
        int rowStart=dl->VtxBuffer.Size;
        float center=y+cy(i);
        Rect item{xx,center-20,w,40};
        auto& cat=data.categories[i];
        bool selected=category==i;
        navHot[i]=ease(navHot[i],hover(item)?1.f:0.f);
        if (!selected) box(item,t.tint(.06f*navHot[i]),20);
        navActive[i]=ease(navActive[i],selected?1.f:0.f,23);
        float active=navActive[i];
        auto color=blend(t.body,t.text,.17f+.72f*navHot[i]+active);
        float ix=mix(x+38-5*active,r.cx(),fold);
        icon(Icon(i),ix,center,17.5f+(reduced?0:navHot[i]),blend(color,t.accent,active));
        if (!slim) {
            opacity*=labels;
            text(ix+23,center,cat.name,17.7f,color);
            float countX=r.r()-34-12*space;
            if (active>0) {
                box({countX-14,center-10,28,20},fade(t.accent,.09f*active),6);
                dot(r.r()-29,center,2,fade(t.accent,active));
            }
            text(countX,center,std::to_string(cat.count),14.1f,blend(color,t.accent,active),false,.5f);
        }
        opacity=before;
        transform(rowStart,at(ix,center),1,5*(1-show),show);
        if (slim) hint(item,cat.name);
        if (hit(item) && (category!=i || favorites)) {favorites=false; change(i,cat.current);}
        start(item,Drag::Side);
    }
    if (!slim && r.h>555) {
        opacity*=labels*clamp((r.h-555)/49);
        rule(x+16,y+529,r.w-32);
        text(x+21,y+548,"Pinned controls",17.2f,t.body);
        Rect list{x,y+563,r.w,std::max(0.f,r.h-574)};
        float limit=std::max(0.f,float(data.pins.size())*35-list.h);
        if (hover(list)) pinScroll-=ImGui::GetIO().MouseWheel*35;
        pinScroll=std::clamp(pinScroll,0.f,limit);
        positionPin=reduced?pinScroll:ease(positionPin,pinScroll);
        clip(list);
        float pos=0;
        for(int id:data.pins) {
            auto& c=data.cards[id];
            if (c.pinY<0 || reduced) c.pinY=pos;
            c.pinY=ease(c.pinY,pos,22);
            c.pinAlpha=ease(c.pinAlpha,1,20);
            float py=y+581-positionPin+c.pinY;
            Rect item{x+14,py-16,r.w-28,32};
            int pinStart=dl->VtxBuffer.Size;
            bool locked=blocked;
            blocked|=!list.contains(mouse);
            react(c.pinFx,item);
            box(item,t.tint(.055f*c.pinFx.hover),12);
            icon(Icon(c.category),x+38,py,14.5f,t.accent);
            float sz=std::min(17.2f,17.2f*std::max(1.f,r.w-132)/width(c.title,17.2f));
            text(x+60,py,c.title,sz,t.text);
            toggle(c,r.r()-39,py,c.pinSwitch);
            if (hit(item)) detail(id);
            blocked=locked;
            float show=progress(intro,.20f,.12f+std::min(.06f,pos/35*.03f))*c.pinAlpha;
            transform(pinStart,at(item.cx(),py),1,6*(1-show),show);
            pos+=35;
        }
        endClip();
    }
    endClip();
    opacity=before;
    start(r,Drag::Side);
}
void UI::toolbar(Rect r) {
    bool vertical=r.h>r.w;
    float y=vertical?r.y+31:r.cy();
    auto& cat=data.categories[category];
    float desiredWidth=0;
    for(auto title:cat.tabs) desiredWidth+=width(title,17.f)+44;
    float minTabs=47*float(cat.tabs.size())-7;
    float roomForLabels=clamp((r.w-268-minTabs)/(desiredWidth-minTabs+83));
    float targetLabels=(vertical || panels.iconsOnly || roomForLabels<1.f)?0.f:1.f;
    panels.labels=reduced?targetLabels:ease(panels.labels,targetLabels,22);
    float labels=vertical?0:std::min(panels.labels,roomForLabels);
    float textAlpha=clamp((labels-.90f)/.09f);
    float profileWidth=40+83*labels;
    float x=vertical?r.cx():r.x+10+profileWidth/2;
    bool floating=dragging && drag==Drag::Header;
    bool free=vertical?std::abs(header)==2:panels.topWidth<819 && r.y<body.y-1;
    if (floating||free) shadow(r,20);
    ImDrawFlags rounded=vertical?(header<0?ImDrawFlags_RoundCornersLeft:ImDrawFlags_RoundCornersRight):ImDrawFlags_RoundCornersTop;
    if (!vertical && (joinedSidebar() || (panels.fullInset && std::abs(side)==1)))
        rounded=side<0?ImDrawFlags_RoundCornersTopRight:ImDrawFlags_RoundCornersTopLeft;
    if(free || floating) glass(r,20,t.top,t.glassOpacity,floating);
    else box(r,fade(t.top,.68f),vertical?20.f:23.f,0,rounded);
    if (!vertical) rule(r.x,r.b()-1,r.w);
    else box({header>0?r.x:r.r()-1,r.y,1,r.h},t.tint(.09f));
    clip(r);
    float before=opacity;
    opacity*=vertical?clamp((r.h-270)/160):clamp((r.w-335)/95);
    bool oldBlock=blocked;
    blocked|=opacity<.65f;
    Rect profile{x-profileWidth/2,y-20,profileWidth,40};
    react(profileFx,profile,pop==Popup::Account);
    int profileStart=dl->VtxBuffer.Size;
    box(profile,t.tint(.045f+.05f*profileFx.hover),20,t.tint(.075f));
    reveal=progress(intro,.25f,.03f);
    auto stroke=fade(t.accent,opacity);
    if (profileWidth<40.1f) dl->PathArcTo(at(x,y),20*scale,-1.570796f,3.141593f,54);
    else {
        dl->PathLineTo(at(x,y-20));
        dl->PathArcTo(at(profile.r()-20,y),20*scale,-1.570796f,1.570796f,36);
        dl->PathArcTo(at(profile.x+20,y),20*scale,1.570796f,3.141593f,18);
    }
    dl->PathStroke(stroke,0,1.65f*scale);
    icon(User,x-33*labels,y,14.5f,t.accent);
    if (textAlpha>0) text(x+9,y,"Neutron",17.2f,fade(t.text,textAlpha),true,.5f);
    else hint(profile,"Neutron");
    reveal=1;
    transform(profileStart,at(x,y),1-.03f*profileFx.press);
    if (hit(profile)) show(Popup::Account,profile);
    float total=mix(minTabs,desiredWidth-4,labels);
    float left=std::min(r.cx()-total/2,r.r()-203-total);
    left=std::max(left,profile.r()+10);
    if (vertical) left=std::min(r.b()-275,r.cy()-56)-float(cat.tabs.size()-1)*23.5f-20;
    for(size_t i=0;i<cat.tabs.size();i++) {
        float w=mix(40,width(cat.tabs[i],17.f)+40,labels);
        auto& q=tabs[i];
        q=vertical?Rect{r.cx()-20,left,40,40}:Rect{left,y-20,w,40};
        left+=vertical?47:w+mix(7,4,labels);
    }
    float selectedIndex=float(cat.current);
    selectedTab=reduced?selectedIndex:ease(selectedTab,selectedIndex,23);
    selectedTab=std::min(selectedTab,float(cat.tabs.size()-1));
    auto from=tabs[size_t(selectedTab)],to=tabs[size_t(std::ceil(selectedTab))];
    float u=selectedTab-std::floor(selectedTab);
    Rect active{mix(from.x,to.x,u),mix(from.y,to.y,u),mix(from.w,to.w,u),40};
    box(active,t.active(),20,fade(t.accent,.53f));
    for(size_t i=0;i<cat.tabs.size();i++) {
        auto q=tabs[i];
        bool selected=int(i)==cat.current;
        react(tabFx[i],q);
        tabActive[i]=ease(tabActive[i],selected?1.f:0.f,23);
        float tabEntrance=progress(tabAge,.18f,.03f*float(i));
        int startTab=dl->VtxBuffer.Size;
        if(!selected) box(q,t.tint(.065f*tabFx[i].hover),20);
        auto color=blend(t.text,t.accent,.72f*tabActive[i]);
        Icon symbol=category==0?Icon(Trigger+i):i==0?Icon(category):Grid;
        icon(symbol,q.x+20-4*labels,q.cy(),14.5f,blend(t.body,t.accent,tabActive[i]));
        if (textAlpha>0) {
            clip(q);
            text(q.x+30,q.cy(),cat.tabs[i],17.f,fade(color,textAlpha));
            endClip();
        }
        transform(startTab,at(q.cx(),q.cy()),1-.03f*tabFx[i].press,4*(1-tabEntrance),tabEntrance);
        if (textAlpha<.5f) hint(q,cat.tabs[i]);
        if (hit(q) && (!selected || favorites)) {favorites=false;change(category,int(i));}
    }
    const Icon tools[]={Star,Moon,Bell,More};
    for(int i=0;i<4;i++) {
        float tx=vertical?r.cx():r.r()-173+48.5f*i;
        float ty=vertical?r.b()-173+48.f*i:y;
        Rect q{tx-20,ty-20,40,40};
        actions[i]=q;
        bool selected=(i==0 && favorites) || (i==1 && pop==Popup::Theme) ||
                      (i==2 && pop==Popup::Alerts) || (i==3 && pop==Popup::More);
        auto& fx=toolFx[i];
        react(fx,q,selected);
        int toolStart=dl->VtxBuffer.Size;
        box(q,fade(t.accent,(selected?.21f:.09f)*fx.hover),20);
        Color ink=blend(t.accent,t.text,fx.hover*.52f);
        float angle=i==1?-.23f*fx.hover:i==2?.18f*fx.hover:0;
        turn(tools[i],tx,ty,14.5f+fx.hover,fade(ink,i==0?1-favoriteFill:1),angle);
        if(i==0) icon(Favorite,tx,ty,15.5f,fade(ink,favoriteFill));
        if(i==2 && badge>0) dot(tx+11,ty-11,3.f,fade(t.accent,badge));
        float showTool=progress(intro,.18f,.03f*(i+1));
        transform(toolStart,at(tx,ty),1-.08f*fx.press,4*(1-showTool),showTool);
        const char* toolLabels[]={favorites?"Show all":"Favorites","Appearance","Notifications","Menu"};
        hint(q,toolLabels[i]);
        if (hit(q)) {
            if (!i) {favorites=!favorites;change(category,cat.current);}
            else if (i==1) show(Popup::Theme,q);
            else if (i==2) {show(Popup::Alerts,q);unread=false;}
            else show(Popup::More,q);
        }
    }
    endClip();
    opacity=before; blocked=oldBlock;
    start(r,Drag::Header);
}


void UI::card(int id,Rect r,bool ghost) {
    auto& c=data.cards[id];
    const float tagEnd=r.x+18+width(data.categories[c.category].name,13.8f,false)+41;
    const float room=r.r()-17-tagEnd-9;
    float upper=clamp((r.w-273)/63);
    upper=upper*upper*(3-2*upper);
    bool wide=upper>.45f;
    float x=r.x+18,y=r.y,end=r.r()-17;
    int plateStart=dl->VtxBuffer.Size;
    if (!ghost) {
        c.hot=ease(c.hot,hover(r)?1.f:0.f,20);
        c.press=ease(c.press,down && !dragging && drag==Drag::Card && picked==id?1.f:0.f,25);
        c.tilt=ease(c.tilt,0,25);
    }
    if(ghost && !passive) gfx::glass(dl,at(r.x,r.y),at(r.r(),r.b()),19*scale,fade(t.glassFilter,opacity),true);
    shade(r,19,fade(blend(t.card,t.text,c.hot*.026f),ghost && !passive?t.glassOpacity:.58f),
        fade(blend(t.text,t.accent,.42f),ghost && !passive?.25f:.12f+c.hot*.10f));
    clip(ghost?r.inset(-24):r.inset(-5));
    float right=end;
    if (c.kind!=Kind::Choice && c.title!="Reticle Scale") {
        toggle(c,end-15.5f,y+24,c.switchFx);
        right-=42;
    }
    float extraY=y+55-30*upper;
    float controlEnd=mix(end,right,upper);
    bool extras=c.kind==Kind::Tint || c.kind==Kind::Bind || c.kind==Kind::Slider;
    if (c.kind==Kind::Choice) {
        auto title=c.title=="Aim Point"?std::array<const char*,3>{"Top","Center","Base"}:
            std::array<const char*,3>{"Outline","Solid","Dash"};
        Rect q{end-97,y+13,97,27};
        react(c.fieldFx,q,pop==Popup::Choice && subject==id);
        box(q,t.tint(.04f+.06f*c.fieldFx.hover),8);
        caption(c.caption,q.x+10,q.cy(),title[int(c.value)],15.3f,t.text);
        if(!passive) c.chevron=ease(c.chevron,subject==id && pop==Popup::Choice && !popClosing?1.f:0.f,23);
        turn(Down,q.r()-14,q.cy(),10,t.body,c.chevron*3.141593f);
        if (hit(q)) show(Popup::Choice,q,id);
        right=q.x-6;
    } else if (!extras) {
        star(c,right-5,y+24,std::max(c.marked,c.hot));
        right-=21;
    }
    if (c.kind==Kind::Tint) {
        Rect q{controlEnd-97,extraY-13.5f,97,27};
        react(c.fieldFx,q,pop==Popup::Picker && subject==id);
        box(q,t.tint(.04f+.05f*c.fieldFx.hover),8);
        char value[12];
        std::snprintf(value,sizeof(value),"#%02X%02X%02X",c.color&255,(c.color>>8)&255,(c.color>>16)&255);
        text(q.x+7,q.cy(),value,15.6f,t.text,false);
        dot(q.r()-15,q.cy(),9,fade(c.color|0xff000000u,c.fieldFx.hover*.32f));
        dot(q.r()-15,q.cy(),7,c.color|0xff000000u);
        if (hit(q)) show(Popup::Picker,q,id);
        if (wide) right=q.x-6;
    }
    if (c.kind==Kind::Bind) {
        float kw=std::clamp(width(c.option.key,15.3f)+22,39.f,wide?78.f:std::clamp(room-34,39.f,78.f));
        Rect key{controlEnd-kw-34,extraY-13.5f,kw,27};
        binding(c,id,key,{controlEnd-27,extraY-13.5f,27,27});
        if (wide) right=key.x-6;
    }
    if (c.kind==Kind::Slider) {
        float len=mix(std::clamp(room-47,32.f,73.f),105,upper);
        slider({controlEnd-47-len,extraY-9,len,18},c.value,c.title=="Reticle Scale"?175.f:100.f,id);
        text(controlEnd,extraY,std::to_string(int(std::round(c.value)))+"%",16.8f,t.text,true,1);
        if (wide) right=controlEnd-55-len;
    }
    bool gear=c.kind==Kind::Detail;
    if (gear) {
        Rect q{end-31,r.b()-48,31,31};
        react(c.gearFx,q);
        box(q,t.tint(.041f+.08f*c.gearFx.hover),10,t.tint(.06f+.08f*c.gearFx.hover));
        turn(Gear,q.cx(),q.cy(),14-1.2f*c.gearFx.press,blend(t.text,t.accent,c.gearFx.hover),.6f*c.gearFx.hover);
        if (hit(q)) detail(id);
    }
    float sz=std::min(18.5f,18.5f*std::max(1.f,right-x)/width(c.title,18.5f));
    text(x,y+27,c.title,sz,blend(t.body,t.text,.4f+.6f*c.enabled));
    tag(c,x,y+55);
    const auto& lines=linesFor(c,r.w);
    float heading=reveal;
    float pos=y+83.f;
    for(auto& line:lines) {
        reveal=clamp(heading*1.32f-.15f-(pos-y-83.f)*.0016f);
        text(x,pos,line,16.2f,fade(t.body,.8f+c.enabled*.2f),false);
        pos+=17.7f;
    }
    reveal=heading;
    endClip();
    if (!ghost) {
        float lift=std::min(.014f,4.f/r.w)*c.hot;
        transform(plateStart,at(r.cx(),r.cy()),1+lift-.028f*c.press,-1.3f*c.hot,1,c.tilt);
    }
    if (!ghost && drag!=Drag::Range && drag!=Drag::Scroll) {
        start(r,Drag::Card,id);
        if (hit(r)) detail(id);
    }
}
void UI::grid() {
    lastPage.clear();
    shown.clear();
    for (int i:data.order) {
        auto& c=data.cards[i];
        if (c.category==category && c.section==data.categories[category].current && (!favorites || c.star))
            shown.push_back(i);
    }
    float w=(area.w-60)/2;
    float top=area.y+19;
    gridClip={area.x+4,area.y+5,area.w-10,area.h-11};
    std::vector<Rect> targets;
    auto& rows=rowLayout[category][data.categories[category].current];
    size_t count=(shown.size()+1)/2;
    if (rows.size()<count) rows.resize(count);
    bool reflow=false;
    auto smooth=[](float f) {f=clamp(f);return f*f*(3-2*f);};
    float height=0;
    for(size_t n=0;n<shown.size();n+=2) {
        Row& row=rows[n/2];
        bool pair=n+1<shown.size();
        float goal=row.expanded?1.f:0.f;
        if (row.phase!=goal) {
            reflow=true;
            row.phase=reduced?goal:clamp(row.phase+(row.expanded?dt:-dt)/.25f);
        }
        // Clear the first row before widening either card. Both phases reverse
        // from their current position if a second click interrupts the motion.
        float stack=pair?smooth(row.phase*2):0;
        float spread=smooth(pair?row.phase*2-1:row.phase);
        float cardWidth=w+(w+12)*spread;
        auto measure=[&](size_t i) {
            float lines=float(linesFor(data.cards[shown[i]],cardWidth).size());
            return std::max(121.f,86+17.7f*lines);
        };
        float h1=measure(n),h2=pair?measure(n+1):0;
        float shared=std::max(h1,h2);
        h1=mix(shared,h1,stack);
        h2=mix(shared,h2,stack);
        // Let a row release spare line height smoothly as the copy rewraps.
        // On contraction reserve the required height before exposing another line.
        auto resize=[&](float& current,float target) {
            if (row.phase>0 && row.phase<1 && !reduced) current=std::max(target,ease(current,target,25));
            else current=target;
            return current;
        };
        h1=resize(row.firstHeight,h1);
        h2=resize(row.secondHeight,h2);
        targets.push_back({area.x+20,top+height,cardWidth,h1});
        if (pair) targets.push_back({area.r()-28-cardWidth,top+height+(h1+12)*stack,cardWidth,h2});
        height+=std::max(h1,(h1+12)*stack+h2)+12;
    }
    maxScroll=std::max(0.f,height+26-area.h);
    if (hover(area) && !ImGui::GetIO().KeyCtrl) targetScroll-=ImGui::GetIO().MouseWheel*110;
    bool moving=drag==Drag::Card && dragging;
    if (moving && gridClip.contains(mouse)) {
        targetScroll+=dt*520*(clamp((mouse.y-gridClip.b()+62)/62)-clamp((gridClip.y+62-mouse.y)/62));
    }
    targetScroll=std::clamp(targetScroll,0.f,maxScroll);
    scroll=reduced?targetScroll:ease(scroll,targetScroll,19);
    float trackHeight=area.h-46;
    if(maxScroll>0) {
        float thumb=trackHeight*area.h/(area.h+maxScroll);
        Rect track{area.r()-22,area.y+23,10,trackHeight};
        float pos=track.y+(trackHeight-thumb)*scroll/maxScroll;
        scrollHot=ease(scrollHot,hover(track)||drag==Drag::Scroll?1.f:0.f,20);
        box({track.x+2.5f,track.y,5,track.h},t.tint(.035f),3);
        box({track.x+2.5f,pos,5,thumb},fade(t.accent,.45f+.27f*scrollHot),3);
        if (start(track,Drag::Scroll)) scrollStart=mouse.y<pos||mouse.y>pos+thumb?mouse.y-thumb*.5f-pos:0;
        if (drag==Drag::Scroll) {
            float delta=mouse.y-pressed.y+scrollStart;
            if (click) grab.x=scroll;
            scroll=targetScroll=std::clamp(grab.x+delta*maxScroll/(trackHeight-thumb),0.f,maxScroll);
        }
    }
    float before=opacity;
    if (shown.empty()) {
        opacity*=progress(pageAge,.18f,.03f);
        icon(Star,area.cx(),area.cy()-25,24,t.accent);
        text(area.cx(),area.cy()+12,"No favorites in this tab",16,t.text,true,.5f);
        text(area.cx(),area.cy()+36,"Click the star above to show all controls.",14.5f,t.body,false,.5f);
    }
    opacity=before;
    clip(gridClip);
    bool prev=blocked;
    if(!outgoing.empty()) {
        blocked=passive=true;
        float fadeOut=1-progress(pageAge,.12f);
        for(auto& pose:outgoing) {
            Rect q=pose.rect;
            float drift=reduced?0:pageDir*(1-fadeOut)*10;
            q.x-=drift*pageAcross;
            q.y-=drift*(1-pageAcross);
            opacity=before*pose.alpha*fadeOut;
            card(pose.id,q,true);
        }
        blocked=prev;
        passive=false;
        opacity=before;
    }
    blocked|=!gridClip.contains(mouse);
    int into=-1;
    for(size_t i=0;i<shown.size();i++) {
        auto& c=data.cards[shown[i]];
        Rect q=targets[i];
        if (c.visible && !reflow) animate(c.rect,q,24);
        else c.rect=q;
        c.visible=true;
        Rect r=c.rect;
        r.y-=scroll;
        q.y-=scroll;
        if (r.y>gridClip.b() || r.b()<gridClip.y) continue;
        if (moving && q.contains(mouse)) into=shown[i];
        if (!consumed && hover(r) && ImGui::IsMouseClicked(1)) {
            rows[i/2].expanded=!rows[i/2].expanded;
            consumed=true;
        }
        if (moving && picked==shown[i]) {
            box(q,fade(t.accent,.04f),18,fade(t.accent,.24f));
        } else {
            // Time by row, with a bounded delay. Scrolling never queues animations.
            float delay=.03f*float(std::min<size_t>(3,i/2));
            float phase=progress(pageAge,.20f,delay);
            reveal=progress(pageAge,.20f,delay+.03f);
            if (hover(r) && click) phase=reveal=1;
            opacity=before*phase;
            int beginCard=dl->VtxBuffer.Size;
            card(shown[i],r);
            float dy=pageDir*(1-phase)*(1-pageAcross)*12;
            float dx=pageDir*(1-phase)*pageAcross*14;
            transform(beginCard,at(r.cx(),r.cy()),.975f+.025f*phase,dy);
            if (!reduced && dx!=0)
                for(int k=beginCard;k<dl->VtxBuffer.Size;k++) dl->VtxBuffer[k].pos.x+=dx*scale;
            lastPage.push_back({shown[i],r,phase});
            reveal=1;
            opacity=before;
        }
    }
    blocked=prev;
    endClip();
    opacity=before;
    if (moving && into>=0 && into!=picked && into!=reorder) {
        auto& ids=data.order;
        auto a=std::find(ids.begin(),ids.end(),picked);
        auto b=std::find(ids.begin(),ids.end(),into);
        if (a<b) std::rotate(a,a+1,b+1);
        else std::rotate(b,a,a+1);
        reorder=into;
    }
    if (moving && into==picked) reorder=-1;
    auto veil=[&](float y,bool bottom) {
        Color full=fade(t.window,.82f*opacity),empty=fade(t.window,0);
        Color a=bottom?empty:full,b=bottom?full:empty;
        dl->AddRectFilledMultiColor(at(area.x+6,y),at(area.r()-23,y+26),a,a,b,b);
    };
    if (scroll>1) veil(area.y+3,false);
    if (scroll<maxScroll-1) veil(area.b()-31,true);
}
void UI::shortcuts() {
    auto& io=ImGui::GetIO();
    if (waiting>=0) {
        for(int k=ImGuiKey_NamedKey_BEGIN;k<ImGuiKey_MouseLeft;k++) {
            auto key=ImGuiKey(k);
            if (!ImGui::IsKeyPressed(key,false)) continue;
            auto& opt=data.cards[waiting].option;
            opt.key=(key==ImGuiKey_Delete || key==ImGuiKey_Backspace)?"None":ImGui::GetKeyName(key);
            if (key==ImGuiKey_LeftAlt || key==ImGuiKey_RightAlt) opt.key="Alt";
            waiting=-1; break;
        }
        if (click) waiting=-1;
    } else if (io.KeyCtrl) {
        float delta=io.MouseWheel;
        if (ImGui::IsKeyPressed(ImGuiKey_Equal)) delta++;
        if (ImGui::IsKeyPressed(ImGuiKey_Minus)) delta--;
        zoom=std::clamp(zoom+delta*.05f,.7f,1.6f);
        if (ImGui::IsKeyPressed(ImGuiKey_0)) zoom=1;
    }
}
void UI::render() {
    auto& io=ImGui::GetIO();
    dl=ImGui::GetBackgroundDrawList();
    gfx::begin(dl);
    dt=std::min(io.DeltaTime,.05f);
    click=ImGui::IsMouseClicked(0); released=ImGui::IsMouseReleased(0);
    down=ImGui::IsMouseDown(0);
    consumed=false; blocked=false;
    shortcuts();
    updateMotion();
    fitPanels();
    float margin=std::max(0.f,(io.DisplaySize.y-923*scale)/2);
    float up=std::min(32.f*scale,margin*.15f);
    origin={std::round((io.DisplaySize.x-820*scale)/2),std::round(margin-up)};
    auto locate=[&](){
        mouse={(io.MousePos.x-origin.x)/scale,(io.MousePos.y-origin.y)/scale};
    };
    float room=(io.DisplaySize.x-820*scale)/2;
    offset.x=std::clamp(offset.x,-room,room);
    offset.y=std::clamp(offset.y,-margin+up,margin+up);
    origin.x+=offset.x; origin.y+=offset.y;
    locate();
    if (click) {
        pressed=mouse;
        if (popClosing) { pop=Popup::None; popClosing=false; }
        if (modalClosing) { modal=-1; modalClosing=false; }
    }
    if (drag!=Drag::None && down && ImGui::IsMouseDragging(0,4*scale)) dragging=true;
    if (dragging) {
        consumed=true;
        if (drag==Drag::Move) {
            offset.x+=io.MouseDelta.x; offset.y+=io.MouseDelta.y;
        }
    }
    t=themes[theme];
    for (auto& c:data.cards) {
        c.enabled=ease(c.enabled,c.on?1.f:0.f,23);
        c.marked=ease(c.marked,c.star?1.f:0.f,22);
    }
    resizePanels();
    layout();
    opacity=progress(intro,.25f);
    Rect backdrop=body;
    if (joinedSidebar()) {
        if (side<0) backdrop.x=nav.x;
        backdrop.w+=nav.w;
    }
    shadow(backdrop,24,.33f);
    glass(backdrop,24,t.window,t.glassOpacity);
    blocked=modal>=0 || pop!=Popup::None || drag==Drag::Resize || grip.index>=0;
    bool lock=blocked;
    blocked|=nav.contains(mouse)||bar.contains(mouse);
    grid();
    blocked=lock;
    if (drag==Drag::Header && dragging) {
        sidebar(nav); toolbar(bar);
    } else {
        toolbar(bar); sidebar(nav);
    }
    if (!lock && !nav.contains(mouse) && !bar.contains(mouse) && drag==Drag::None)
        start({-origin.x/scale,-origin.y/scale,io.DisplaySize.x/scale,io.DisplaySize.y/scale},Drag::Move);
    opacity=1;
    if (drop.w>0) {
        if(dockGlow<.01f || drop.cx()*dockHint.cx()<0) dockHint=drop;
        animate(dockHint,drop,25);
    }
    dockGlow=ease(dockGlow,drop.w>0?1.f:0.f,25);
    if (dockGlow>.01f) box(dockHint,fade(t.accent,.09f*dockGlow),19,fade(t.accent,.55f*dockGlow));
    if (drag==Drag::Card && dragging) {
        Rect r{mouse.x-grab.x,mouse.y-grab.y,source.w,source.h};
        if (nav.contains(mouse)) box(nav.inset(5),fade(t.accent,.065f),16,fade(t.accent,.6f));
        int dragStart=dl->VtxBuffer.Size;
        auto& dragged=data.cards[picked];
        float speedX=io.MouseDelta.x/(scale*std::max(dt,.001f));
        float lean=-.032f+std::clamp(speedX*.000035f,-.037f,.074f);
        dragged.tilt=ease(dragged.tilt,lean,18);
        shadow(r,18,.15f+.18f*dragLift);
        blocked=true; opacity=1-.10f*dragLift;
        card(picked,r,true);
        transform(dragStart,at(r.cx(),r.cy()),1+.022f*dragLift,-2*dragLift,1,dragged.tilt);
        opacity=1;
        if (released) {
            if (nav.contains(mouse)) {
                auto& pins=data.pins;
                if (std::find(pins.begin(),pins.end(),picked)==pins.end()) {
                    data.pin(picked); notify("Pinned "+data.cards[picked].title);
                }
            }
            r.y+=scroll;
            data.cards[picked].rect=r;
        }
    }
    if (!blocked && ImGui::IsMouseClicked(1) && nav.contains(mouse)) switchSidebar();
    drawGrips();
    overlays();
    drawHint();
    if (dragging && (drag==Drag::Side || drag==Drag::Header || drag==Drag::Move || drag==Drag::Card))
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    if (!down) {drag=Drag::None; dragging=false; picked=reorder=-1;}
    dl->AddCallback(ImDrawCallback_ResetRenderState,nullptr);
}
UI& menu() { static UI instance;return instance; }
void frame() { menu().render(); }
bool closeRequested() { return menu().quit; }
bool escape() {
    auto& m=menu();
    if (m.waiting>=0) {m.waiting=-1;return true;}
    if (m.pop!=Popup::None || m.modal>=0) {m.dismiss();return true;}
    if (m.favorites) {m.favorites=false;m.change(m.category,m.data.categories[m.category].current);return true;}
    return false;
}
}


