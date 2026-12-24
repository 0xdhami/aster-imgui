#pragma once
#include "renderer.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace aster {
using Color=ImU32;
struct Rect {
    float x=0,y=0,w=0,h=0;
    float r() const { return x+w; }
    float b() const { return y+h; }
    float cx() const { return x+w/2; }
    float cy() const { return y+h/2; }
    bool contains(ImVec2 p) const { return p.x>=x && p.x<r() && p.y>=y && p.y<b(); }
    Rect inset(float v) const { return {x+v,y+v,w-2*v,h-2*v}; }
};
inline float clamp(float t) {return std::clamp(t,0.f,1.f);}
inline float mix(float a,float b,float t) { return a+(b-a)*t; }
inline Color rgb(unsigned hex) {return IM_COL32((hex>>16)&255,(hex>>8)&255,hex&255,255);}
inline Color fade(Color c,float a) {return (c&0xffffffu)|(Color((c>>24)*clamp(a)+.5f)<<24);}
Color blend(Color a,Color b,float t);
struct Theme {
    Color window,top,card,accent,text,body;
    Color glassFilter;
    float glassOpacity;
    Color tint(float f) const {return fade(text,f);}
    Color active() const {return blend(top,accent,.23f);}
};
extern const Theme themes[9];
struct Feedback {
    float hover=0,press=0;
};
struct Row {
    bool expanded=false;
    float phase=0,firstHeight=0,secondHeight=0;
};
struct Caption {
    std::string label;
    float age=1;
};
struct Pose {
    int id;
    Rect rect;
    float alpha;
};
struct Option {
    bool moving=true,paused=true,human=true,hold=false;
    int mode=0;
    float intensity=65;
    std::string key="None";
};
enum class Kind { Plain,Detail,Tint,Bind,Slider,Choice };
struct Card {
    std::string title,description;
    int category=0,section=0;
    Kind kind=Kind::Plain;
    bool on=true,star=false;
    float value=0;
    Color color=0;
    Option option;
    float enabled=1,marked=0,hot=0;
    Feedback switchFx,pinSwitch,pinFx,gearFx,fieldFx,rangeFx,starFx;
    float pinAlpha=0,pinY=-1,chevron=0,press=0,tilt=0;
    Caption caption;
    Rect rect{};
    bool visible=false;
    float lineWidth=0;
    std::vector<std::string> lines;
};
struct Category {
    const char* name;
    int count;
    std::vector<const char*> tabs;
    int current=0;
};
struct Library {
    std::array<Category,8> categories;
    std::vector<Card> cards;
    std::vector<int> order,pins;
    Library();
    int find(const std::string& title) const;
    void pin(int id);
};
enum class Drag { None,Card,Header,Side,Scroll,Range,Hue,Alpha,Sat,Move,Resize };
enum class Edge { Left,Right,Top,Bottom };
struct Panels {
    float width=264, height=0; // Zero tracks the full available height.
    float topWidth=820, topHeight=61, railWidth=65, railHeight=438;
    float labels=1;
    bool iconsOnly=false,topInside=false,fullInset=false;
};
struct Grip {
    int index=-1;
    Panels initial;
    ImVec2 pointer{};
    float scale=1;
    std::array<float,8> light{};
};
enum class Popup { None,Theme,Account,Alerts,More,Options,KeyMode,Picker,Choice };
struct UI {
    Library data;
    Panels panels;
    Grip grip;
    ImDrawList* dl=nullptr;
    ImVec2 origin{},mouse{},pressed{},offset{},grab{},wipeCenter{};
    float scale=1,zoom=1,dt=0,opacity=1,scroll=0,targetScroll=0,maxScroll=0;
    float intro=0,pageAge=0,popupAge=0,dialogAge=0,activeZoom=1;
    float pageDir=1,pageAcross=0,reveal=1,tabAge=0,scrollHot=0,badge=1;
    float favoriteFill=0,toast=0,positionPin=0,dragLift=0,dockGlow=0;
    float modalArrow=0,optionY=0,showReduced=0;
    bool reduced=false,passive=false;
    std::vector<Pose> lastPage,outgoing;
    std::array<std::array<std::vector<Row>,3>,8> rowLayout;
    Caption keyCaption,modeCaption,pinCaption;
    float hintDelay=0,hintAlpha=0;
    std::string hintText,pendingHint;
    Rect hintAnchor{},pendingAnchor{};
    Feedback logoFx,profileFx,modalSwitch,modalStar,modalField,modalKey,modalGear,modalRange;
    std::array<Feedback,3> tabFx{},footerFx{},checkFx{};
    std::array<Feedback,9> popFx{};
    std::array<float,3> checks{};
    std::array<float,8> navActive{1};
    std::array<float,3> tabActive{};
    Rect dockHint{};
    float selectedRow=0,selectedTab=1,open=1,modalOpen=0,wipe=1;
    float hue=0,sat=0,val=0,alpha=1,alertTime=0,scrollStart=0;
    float pinScroll=0,detailMenu=0;
    bool down=false,click=false,released=false,blocked=false,consumed=false,quit=false;
    bool favorites=false,compact=false,unread=true,editHex=false;
    int theme=3,category=0,side=-1,header=0,nextSide=-1,nextHeader=0;
    int picked=-1,modal=-1,subject=-1,waiting=-1,reorder=-1;
    std::string alert,hex;
    Theme t=themes[3];
    Rect body{0,61,820,862},nav{0,61,264,862},bar{0,0,820,61},area{264,61,556,862};
    Rect anchor{},dialog{},popupBox{},source{},drop{},gridClip{};
    std::array<float,8> navHot{};
    std::array<Feedback,4> toolFx{};
    std::array<Rect,3> tabs{};
    std::array<Rect,4> actions{};
    std::vector<int> shown;
    Drag drag=Drag::None;
    Popup pop=Popup::None;
    bool dragging=false,modalClosing=false,popClosing=false;
    ImVec2 at(float x,float y) const { return {origin.x+x*scale,origin.y+y*scale}; }
    float progress(float age,float duration,float delay=0) const;
    void updateMotion();
    void caption(Caption& value,float x,float y,const std::string& label,float size,Color ink,float align=0);
    void hint(Rect r,const std::string& label);
    void drawHint();
    void react(Feedback& f,Rect r,bool active=false);
    void transform(int start,ImVec2 pivot,float factor,float dy=0,float coverage=1,float radians=0);
    void turn(Icon i,float x,float y,float size,Color c,float angle);
    void glass(Rect r,float radius,Color tint,float strength,bool live=false);
    void shade(Rect r,float radius,Color tint,Color edge);
    float ease(float from,float to,float speed=20) const;
    void animate(Rect& from,Rect to,float speed=22) const;
    void box(Rect r,Color c,float radius=0,Color line=0,ImDrawFlags flags=0);
    void shadow(Rect r,float radius,float a=.25f);
    void dot(float x,float y,float radius,Color c);
    void rule(float x,float y,float w);
    void clip(Rect r);
    void endClip();
    void icon(Icon i,float x,float y,float size,Color color);
    float width(const std::string& str,float size,bool bold=true) const;
    void text(float x,float y,const std::string& str,float size,Color c,bool bold=true,float align=0);
    const std::vector<std::string>& linesFor(Card& c,float w) const;
    std::vector<std::string> wrap(const std::string& s,float w) const;
    bool hover(Rect r) const;
    bool hit(Rect r);
    bool start(Rect r,Drag kind,int id=-1);
    void notify(std::string message);
    bool toggle(Card& c,float x,float y,Feedback& fx);
    void star(Card& c,float x,float y,float a);
    void tag(const Card& c,float x,float y);
    void slider(Rect r,float& v,float max,int id);
    void show(Popup p,Rect from,int id=-1);
    void detail(int id);
    void dismiss();
    void change(int group,int tab);
    void layout();
    void switchSidebar();
    void fullLeft();
    void resizePanels();
    void drawGrips();
    bool joinedSidebar() const;
    void fitPanels();
    float sidebarWidth() const;
    void sidebar(Rect r);
    void toolbar(Rect r);
    void grid();
    void card(int id,Rect r,bool ghost=false);
    void overlays();
    void settings();
    void popup();
    void picker();
    void binding(Card& c,int id,Rect key,Rect gear);
    void shortcuts();
    void render();
};
UI& menu();
} // namespace aster

