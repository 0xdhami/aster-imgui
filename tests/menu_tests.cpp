#include "ui.hpp"
#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <set>

namespace {
using namespace aster;
int failures=0;
void check(bool ok,const char* name) {
    if (!ok) {std::fprintf(stderr,"FAIL %s\n",name); ++failures;}
}
void step(int count=1,float dt=1.f/60) {
    for(int i=0;i<count;i++) {
        ImGui::GetIO().DeltaTime=dt;
        ImGui::NewFrame();
        frame();
        ImGui::Render();
    }
}
void move(float x,float y) {
    auto p=menu().at(x,y);
    ImGui::GetIO().AddMousePosEvent(p.x,p.y);
    step();
}
void button(bool pressed) {
    ImGui::GetIO().AddMouseButtonEvent(0,pressed);
    step();
}
void click(float x,float y) { move(x,y);button(true);button(false);step(20); }
void drag(float x,float y,float a,float b) {
    move(x,y);button(true);move(a,b);button(false);step(38);
}
void secondary(float x,float y) {
    move(x,y);
    auto& io=ImGui::GetIO();
    io.AddMouseButtonEvent(1,true);
    step();
    io.AddMouseButtonEvent(1,false);
    step();
}
void motionChecks() {
    auto& m=menu();
    auto& cards=m.data.cards;
    step(24);
    for(int hz:{60,120,240}) {
        auto& row=m.rowLayout[0][1].front();
        row.expanded=true;
        float prior=cards[0].rect.w;
        for(int i=0;i<hz/4+2;i++) {
            step(1,1.f/hz);
            auto a=cards[0].rect,b=cards[1].rect;
            check(a.w>=prior && a.r()<=m.area.r()-27.9f,"card stays inside grid during expansion");
            check(a.r()+11.99f<=b.x || a.b()+11.99f<=b.y,"expanding cards retain gutter");
            check(std::max(a.b(),b.b())+11.99f<=cards[2].rect.y,"following row retains gutter");
            prior=a.w;
        }
        check(cards[0].rect.w==508 && cards[1].rect.x==284,"expanded pair");
        row.expanded=false;
        step(hz/4+2,1.f/hz);
        check(cards[0].rect.w==248 && cards[1].rect.x==544,"return to two columns");
    }
    secondary(355,120);
    step(9);
    check(cards[0].rect.w>248 && cards[0].rect.w<508,"partially expanded on right-click");
    secondary(355,120);
    step(20);
    check(cards[0].rect.w==248 && cards[1].rect.x==544,"mid-flight reversal");
    m.change(1,0);
    step(2);
    check(!m.outgoing.empty() && m.lastPage.front().alpha>m.lastPage.back().alpha,"staggered rows");
    m.change(2,1);
    step(2);
    m.change(0,1);
    step(25);
    check(m.outgoing.empty() && m.lastPage.front().id==0 && m.lastPage.back().alpha==1,"rapid page switching");
    m.show(Popup::Theme,{660,10,40,40});
    step(2);
    float opening=m.open;
    escape();step();
    check(m.open<opening,"popover exit reverses from current state");
    step(18);
    click(792,31);
    click(m.popupBox.cx(),m.popupBox.y+172);
    check(m.reduced,"reduced motion via settings");
    click(m.popupBox.cx(),m.popupBox.y+209);
    check(cards[0].rect.w==508 && cards[20].rect.w==508,"full page expansion");
    click(792,31);
    click(m.popupBox.cx(),m.popupBox.y+209);
    check(cards[0].rect.w==248 && cards[20].rect.w==248,"full page contraction");
    systemMotion(false);
    step(20);
}
void panelChecks() {
    auto& m=menu();
    auto closeTo=[](float a,float b){return std::abs(a-b)<.1f;};
    auto fit=[&]() {
        check(m.at(m.nav.x,m.nav.y).x>=-1 && m.at(m.nav.r(),m.nav.b()).x<=ImGui::GetIO().DisplaySize.x+1,
              "sidebar inside screen");
        check(m.tabs[2].r()+4<=m.actions[0].x,"toolbar tabs clear action icons");
    };
    // Return the vertical tool strip to the top, then pull its upper edge as at 0:19.
    drag(167,30,877,372);
    check(m.header==2 && closeTo(m.bar.h,438),"outside right toolbar");
    drag(m.bar.cx(),m.bar.y+66,413,81);
    check(m.header==0 && m.panels.topInside && m.panels.labels<.01f,"inset icon toolbar");
    move(m.bar.cx(),m.bar.y+2);
    check(ImGui::GetMouseCursor()==ImGuiMouseCursor_ResizeNS,"top resize cursor");
    drag(m.bar.cx(),m.bar.y+2,m.bar.cx(),m.bar.y-47);
    check(m.panels.labels>.99f && closeTo(m.bar.h,61) && m.tabs[1].w>130,"top edge reveals labels");
    drag(413,m.bar.y+2,413,m.bar.y+57);
    check(m.panels.labels<.01f && closeTo(m.tabs[1].w,40),"top edge folds labels");
    drag(413,m.bar.y+2,413,m.bar.y-46);
    drag(59,m.nav.y+37,-118,151);
    check(m.side==-2 && closeTo(m.nav.x,-264) && closeTo(m.nav.r(),0) && closeTo(m.nav.h,862) &&
          closeTo(m.nav.y,m.body.y) && closeTo(m.area.w,820),"full sidebar outside left at 0:21");
    fit();
    move(-2,m.nav.cy());
    check(ImGui::GetMouseCursor()==ImGuiMouseCursor_ResizeEW,"sidebar horizontal cursor");
    drag(-2,m.nav.cy(),-186,m.nav.cy());
    check(m.compact && closeTo(m.nav.w,74) && closeTo(m.nav.h,862),"side pull preserves height at 0:22");
    drag(m.nav.cx(),m.nav.y+2,m.nav.cx(),m.nav.y+142);
    check(closeTo(m.nav.h,472) && closeTo(m.nav.cy(),m.body.cy()),"short centered rail at 0:25");
    drag(m.nav.cx(),m.nav.y+2,m.nav.cx(),m.nav.y-133);
    check(closeTo(m.nav.h,862),"pull up restores height at 0:26");
    drag(m.nav.x+2,m.nav.cy(),m.nav.x-181,m.nav.cy());
    check(!m.compact && closeTo(m.nav.w,264),"outer edge restores full labels");
    drag(m.nav.cx(),m.nav.b()-1,m.nav.cx(),m.nav.b()-165);
    check(closeTo(m.nav.h,554),"category-only height at 0:30");
    drag(m.nav.cx(),m.nav.b()-1,m.nav.cx(),m.nav.b()+62);
    check(closeTo(m.nav.h,679),"pin height");
    drag(m.nav.cx(),m.nav.b()-1,m.nav.cx(),m.nav.b()+120);
    check(closeTo(m.nav.h,862),"external full-height restore");
    move(m.nav.cx(),m.nav.y+37);
    button(true);
    move(39,20);
    Rect preview=m.drop;
    button(false);step(38);
    check(closeTo(preview.y,m.nav.y) && closeTo(preview.h,m.nav.h),"corner drop outline matches sidebar");
    check(m.side==-1 && m.panels.fullInset && closeTo(m.nav.y,m.body.y) &&
          closeTo(m.nav.r(),m.bar.x),"left inset extends beside toolbar");
    fit();
    move(m.bar.x+3,m.bar.cy());
    check(m.grip.index==4,"toolbar owns inner side of shared boundary");
    move(m.nav.r()-3,m.bar.cy());
    check(m.grip.index==1,"sidebar owns outer side of shared boundary");
    click(m.actions[3].cx(),m.actions[3].cy());
    click(m.popupBox.cx(),m.popupBox.y+246);
    check(m.side==-2 && m.nav.r()<1,"one-click left dock in motion");
    step(18);
    check(closeTo(m.nav.r(),0) && closeTo(m.nav.h,m.body.h),"one-click full left");
    drag(m.bar.r()-2,m.bar.cy(),m.bar.r()-148,m.bar.cy());
    check(m.bar.w<540 && m.bar.w>512 && closeTo(m.bar.cx(),410),"centered narrow toolbar");
    fit();
    drag(m.bar.x+2,m.bar.cy(),-20,m.bar.cy());
    check(closeTo(m.bar.w,820),"restore horizontal length");
    drag(168,m.bar.cy(),878,330);
    drag(m.bar.cx(),m.bar.y+2,m.bar.cx(),m.bar.y-155);
    check(m.header==2 && m.bar.h>730 && m.bar.h<765,"vertical toolbar edge resize");
    for(auto size:{ImVec2{1280,720},ImVec2{950,950},ImVec2{1920,1080}}) {
        ImGui::GetIO().DisplaySize=size;
        step(3);
        check(m.at(m.nav.x,m.nav.y).x>0 && m.at(m.bar.r(),m.bar.b()).x<size.x,"both rails on screen");
    }
    click(m.actions[3].cx(),m.actions[3].cy());
    click(m.popupBox.cx(),m.popupBox.y+135);
    step(32);
    check(m.side==-1 && m.header==0 && closeTo(m.nav.w,264) && closeTo(m.bar.w,820),"reset panel sizes");
    for(auto size:{ImVec2{1280,720},ImVec2{950,950},ImVec2{1920,1080}}) {
        ImGui::GetIO().DisplaySize=size;
        step(10);
        move(58,m.nav.y+37);
        button(true);
        move(-60,162);
        preview=m.drop;
        button(false);step(38);
        check(closeTo(preview.y,m.nav.y) && closeTo(preview.h,m.nav.h) && closeTo(preview.w,m.nav.w),
              "external drop outline matches full sidebar");
        check(m.joinedSidebar() && closeTo(m.nav.h,923),"full left from default toolbar");
        fit();
        move(m.nav.cx(),m.nav.y+2);
        button(true);
        move(m.nav.cx(),m.nav.y+10);
        step(18);
        check(m.nav.h>900 && m.nav.h<915,"short pull uses actual menu height");
        button(false);step(38);
        check(m.joinedSidebar(),"short pull returns to full height");
        drag(m.nav.r()-2,m.nav.cy(),m.nav.r()-162,m.nav.cy());
        check(m.compact && m.joinedSidebar(),"rail stays joined");
        drag(m.nav.x+2,m.nav.cy(),m.nav.x-108,m.nav.cy());
        check(!m.compact && m.joinedSidebar(),"wide panel stays joined");
        drag(m.nav.cx(),m.nav.y+37,90,200);
        check(m.side==-1 && closeTo(m.nav.w,264),"redock after resize");
    }
}
void checks() {
    auto& m=menu();
    auto& items=m.data.cards;
    std::set<std::string> titles;
    std::array<int,8> count{};
    for(auto& c:items) {
        ++count[c.category];
        check(titles.insert(c.title).second,"unique titles");
    }
    for(int i=0;i<8;i++) check(count[i]==m.data.categories[i].count,"category counts");
    check(m.shown.size()==22 && m.shown.front()==0,"initial page");
    check(items[0].rect.x==284 && items[0].rect.w==248 && items[0].rect.y==80,"first card");
    panelChecks();
    motionChecks();
    click(500,104);
    check(!items[0].on && items[0].enabled<.002f,"toggle");
    click(500,104);
    click(467,135);
    check(m.pop==Popup::Picker,"color picker opens");
    auto box=m.popupBox;
    auto old=items[0].color;
    drag(box.x+17,box.y+156,box.x+145,box.y+156);
    check(old!=items[0].color,"hue updates");
    escape();step(16);
    click(647,30);
    check(m.favorites && m.shown.size()==11,"favorites");
    click(647,30);
    click(694,30);
    check(m.pop==Popup::Theme,"palette opens");
    click(m.popupBox.x+52,m.popupBox.y+243);
    check(m.theme==6 && m.wipe>.4f && m.wipe<1,"theme transition");
    step(26);
    std::set<Color> filters;
    for(int theme:{0,1,2,3,4,5,7,8,6}) {
        click(m.popupBox.x+63+(theme%3)*104,m.popupBox.y+88+(theme/3)*80);
        step(26);
        check(m.theme==theme && m.wipe==1 && m.t.glassFilter==themes[theme].glassFilter,
              "finished theme transition updates glass");
        filters.insert(m.t.glassFilter);
    }
    check(filters.size()==9,"independent glass colors");
    escape();step(26);
    click(90,240);
    check(m.category==1,"movement tab");
    click(365,110);
    check(m.modal==m.data.find("Movement Speed"),"detail modal");
    auto r=m.dialog;
    click(r.x+110,r.y+159);
    check(!items[m.modal].option.moving,"checkbox");
    click(r.x+277,r.y+249);
    check(m.pop==Popup::Options,"options");
    click(m.popupBox.cx(),m.popupBox.y+58);
    check(items[m.modal].option.mode==1,"choice");
    click(r.cx(),r.b()-30);
    check(m.data.pins.size()==4,"pin");
    click(r.r()-75,r.b()-30);
    check(m.modal==-1,"close modal");
    click(90,195);
    drag(368,110,632,270);
    check(m.shown[3]==0,"live reorder");
    drag(375,110,108,600);
    check(m.data.pins.size()==5,"drop on sidebar");
    click(59,99);
    check(m.compact && m.area.w>740,"collapse sidebar");
    drag(36,98,-48,404);
    check(m.side==-2 && m.nav.h<480 && m.area.w>819,"detach sidebar");
    drag(160,29,875,438);
    check(m.header==2 && m.bar.w<66 && m.bar.h>430,"vertical toolbar");
    check(m.tabs[2].b()+10<=m.actions[0].y,"gap after vertical tabs");
    click(m.actions[0].cx(),m.actions[0].cy());
    check(m.favorites && m.data.categories[0].current==1,"vertical favorite button");
    click(m.actions[0].cx(),m.actions[0].cy());
    drag(m.bar.cx(),m.bar.y+69,240,43);
    check(m.header==0 && m.bar.w>819,"restore toolbar");
    drag(m.nav.cx(),m.nav.y+36,808,201);
    check(m.side==1,"right sidebar");
    click(m.nav.cx(),m.nav.y+36);
    check(!m.compact && m.area.x<1,"expand");
    for (int hz:{60,120,240}) {
        m.dt=1.f/hz;
        float u=0;
        for (int i=0;i<hz/10;i++) u=m.ease(u,1.f,23);
        check(std::abs(u-.89974f)<.0001f,"frame-rate independence");
    }
    for(auto size:{ImVec2{1280,720},ImVec2{1920,1080},ImVec2{2560,1440}}) {
        ImGui::GetIO().DisplaySize=size;
        step(2);
        check(m.origin.x>=0 && m.origin.y>=0 && m.at(820,923).y<size.y,"window fits");
        for(int i=0;i<8;i++) for(int j=0;j<int(m.data.categories[i].tabs.size());j++) {
            m.change(i,j);
            step();
            for (int id:m.shown) {
                auto& c=items[id];
                float w=c.rect.w-(c.kind==Kind::Detail?72:36);
                auto lines=m.wrap(c.description,w);
                check(75+lines.size()*17.7f<c.rect.h,"bottom inset");
                for(auto& line:lines) check(m.width(line,16.2f,false)<=w,"line wrap");
            }
        }
    }
}
}
int main() {
    using Microsoft::WRL::ComPtr;
    if (FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED))) return 2;
    ComPtr<ID3D11Device> device;
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
                                &device,nullptr,nullptr))) return 3;
    ImGui::CreateContext();
    auto& io=ImGui::GetIO();
    io.IniFilename=nullptr;io.DisplaySize={1920,1080};
    if(!aster::initialize(device.Get())) return 4;
    step(4);
    checks();
    aster::shutdown();
    ImGui::DestroyContext();
    CoUninitialize();
    return failures?1:0;
}
