#include "ui.hpp"
#include <cctype>
#include <cstdlib>

namespace aster {
bool UI::toggle(Card& c,float x,float y,Feedback& fx) {
    Rect r{x-16.5f,y-9.5f,33,19};
    bool changed=hit(r.inset(-4));
    if (changed) c.on=!c.on;
    Color rail=blend(blend(t.card,t.text,.036f),t.accent,c.enabled);
    react(fx,r.inset(-4));
    rail=blend(rail,t.text,.11f*fx.hover);
    if(fx.hover>.01f) box(r.inset(-2),fade(t.accent,.095f*fx.hover),12);
    box(r,rail,9.5f);
    float phase=c.enabled*c.enabled*(3-2*c.enabled);
    float stretch=reduced?0:2*fx.press+7*phase*(1-phase);
    float cx=x+(phase-.5f)*(14-stretch);
    box({cx-6.5f-stretch/2,y-6.5f,13+stretch,13},blend(blend(t.card,t.body,.82f),t.window,c.enabled),6.5f);
    return changed;
}
void UI::star(Card& c,float x,float y,float a) {
    Rect r{x-10,y-11,20,22};
    if (hit(r)) c.star=!c.star;
    auto& fx=modal>=0 && &data.cards[modal]==&c && !blocked?modalStar:c.starFx;
    react(fx,r);
    float size=15+(reduced?0:2.4f*std::sin(c.marked*3.141593f)+fx.hover-2*fx.press);
    if (a>0) icon(Star,x,y,size,fade(t.body,(1-c.marked)*a));
    if (c.marked>0) icon(Favorite,x,y,size+1,fade(rgb(0xffae77),c.marked));
}
void UI::tag(const Card& c,float x,float y) {
    std::string name=data.categories[c.category].name;
    float w=width(name,13.8f,false)+41;
    box({x,y-13,w,26},t.tint(.032f),13);
    icon(Icon(c.category),x+15,y,12.5f,blend(t.body,t.accent,c.enabled));
    text(x+27,y,name,13.8f,blend(t.body,blend(t.accent,t.text,.24f),c.enabled),false);
}
void UI::slider(Rect r,float& v,float max,int id) {
    auto& fx=id<0?modalRange:data.cards[id].rangeFx;
    react(fx,r,drag==Drag::Range && picked==id);
    start(r,Drag::Range,id);
    if (drag==Drag::Range && picked==id) v=std::round(clamp((mouse.x-r.x)/r.w)*max);
    float h=r.w>180?6.f:3.6f;
    float fill=r.w*v/max;
    box({r.x,r.cy()-h/2,r.w,h},t.tint(.045f),2);
    box({r.x,r.cy()-h/2,fill,h},t.accent,2);
    if(fx.hover>.01f) dot(r.x+fill,r.cy(),h+5,fade(t.accent,.22f*fx.hover));
    dot(r.x+fill,r.cy(),h+(reduced?0:fx.hover),blend(t.body,t.text,.55f));
}
void UI::binding(Card& c,int id,Rect key,Rect gear) {
    auto& keyFx=key.h>30?modalKey:c.fieldFx;
    auto& gearFx=key.h>30?modalGear:c.gearFx;
    react(keyFx,key,waiting==id);
    react(gearFx,gear,pop==Popup::KeyMode && subject==id);
    box(key,t.tint(.042f+.07f*keyFx.hover),8,fade(t.accent,.23f*keyFx.hover));
    std::string title=waiting==id?"...":c.option.key;
    float sz=std::min(15.4f,15.4f*(key.w-10)/std::max(1.f,width(title,15.4f)));
    if(waiting==id && !reduced) {
        for (int i=0;i<3;i++) {
            float wave=.5f+.5f*std::sin(float(ImGui::GetTime())*8-i*1.25f);
            dot(key.cx()+6*(i-1),key.cy()+1-2*wave,1.5f,fade(t.accent,.45f+.55f*wave));
        }
    } else caption(key.h>30?keyCaption:c.caption,key.cx(),key.cy(),title,sz,t.text,.5f);
    if (hit(key)) waiting=id;
    box(gear,t.tint(.042f+.07f*gearFx.hover),8);
    turn(Gear,gear.cx(),gear.cy(),14,blend(t.body,t.accent,gearFx.hover),.6f*gearFx.hover);
    if (hit(gear)) show(Popup::KeyMode,gear,id);
}
void UI::show(Popup p,Rect from,int id) {
    pop=p; anchor=from; subject=id; open=0; popClosing=false;
    editHex=false;
    popupAge=0; popFx={};
    if(p==Popup::Options || p==Popup::Choice)
        optionY=p==Popup::Options?float(data.cards[id].option.mode):data.cards[id].value;
    if (p==Popup::KeyMode) detailMenu=data.cards[id].option.hold?1.f:0.f;
    if (p==Popup::Picker) {
        auto v=ImGui::ColorConvertU32ToFloat4(data.cards[id].color);
        ImGui::ColorConvertRGBtoHSV(v.x,v.y,v.z,hue,sat,val);
        alpha=v.w;
    }
}
void UI::detail(int id) {
    modal=id; modalOpen=0; modalClosing=false; dialogAge=0;
    modalArrow=0; modalSwitch={}; modalStar={}; modalField={}; modalKey={}; modalGear={}; modalRange={};
    footerFx={};checkFx={};keyCaption={};modeCaption={};pinCaption={};
    auto& o=data.cards[id].option;
    checks={float(o.moving),float(o.paused),float(o.human)};
}
void UI::dismiss() {
    if (pop!=Popup::None) popClosing=true;
    else if (modal>=0) modalClosing=true;
    waiting=-1;
}
void UI::settings() {
    auto& c=data.cards[modal];
    auto& o=c.option;
    bool movement=c.category==Movement;
    auto lines=wrap(c.description,349);
    float extra=std::max(0,int(lines.size())-2)*17.7f;
    float h=(movement?495.f:360.f)+extra;
    float top=461.5f-h/2;
    dialog={217.5f,top,385,h};
    auto r=dialog;
    shadow(r,20,.41f);
    shade(r,20,fade(t.card,.83f),t.tint(.20f));
    reveal=progress(dialogAge,.20f);
    float x=r.x+18,end=r.r()-18;
    text(x,top+27,c.title,18.5f,t.text);
    toggle(c,end-14,top+24,modalSwitch);
    star(c,end-46,top+24,1);
    tag(c,x,top+55);
    for (size_t i=0;i<lines.size();i++) text(x,top+86+i*17.7f,lines[i],16.2f,t.body,false);
    reveal=progress(dialogAge,.20f,.03f);
    rule(r.x,top+126+extra,r.w);
    float pos=top+159+extra;
    auto check=[&](const char* label,bool& value,int index) {
        Rect q{x,pos-19,349,38};
        if(hit(q)) value=!value;
        react(checkFx[index],q);
        float& a=checks[index];
        a=ease(a,value?1.f:0.f,25);
        text(x,pos,label,17.3f,t.text);
        auto& fx=checkFx[index];
        int markStart=dl->VtxBuffer.Size;
        box({end-19,pos-9.5f,19,19},blend(blend(t.card,t.text,.06f+.05f*fx.hover),t.accent,a),5,
            fade(t.accent,.22f*fx.hover));
        if (a>.02f) icon(Check,end-9.5f,pos,reduced?13.f:11+2*a,fade(t.window,a));
        transform(markStart,at(end-9.5f,pos),1-.07f*fx.press);
        pos+=45;
    };
    if (movement) {
        check("Only While Moving",o.moving,0);
        check("Pause In Menus",o.paused,1);
    }
    text(x,pos,movement?"Activation Mode":"Display Mode",17.3f,t.text);
    Rect q{end-167,pos-18.5f,167,37};
    react(modalField,q,pop==Popup::Options);
    box(q,t.tint(.04f+.055f*modalField.hover),10,fade(t.accent,.14f*modalField.hover));
    const char* modes[]={"Compact","Standard","Detailed","Automatic","Manual","On input"};
    caption(modeCaption,q.x+14,pos,modes[o.mode+(movement?3:0)],16.8f,t.text);
    modalArrow=ease(modalArrow,pop==Popup::Options && !popClosing?1.f:0.f,23);
    turn(Down,q.r()-19,pos,10,t.body,modalArrow*3.141593f);
    if (hit(q)) show(Popup::Options,q,modal);
    pos+=45;
    text(x,pos,movement?"Action Delay":"Intensity",17.3f,t.text);
    text(end,pos,std::to_string(int(o.intensity))+(movement?"ms":"%"),17.3f,t.text,true,1);
    slider({x,pos+19,end-x,20},o.intensity,movement?480.f:100.f,-2);
    pos+=70;
    if (movement) {
        check("Humanize Timing",o.human,2);
        text(x,pos-27,"Vary timing between consecutive actions.",14.4f,t.body,false);
    }
    reveal=progress(dialogAge,.20f,.06f);
    text(x,pos,"Activation Key",17.3f,t.text);
    float kw=std::clamp(width(o.key,15.4f)+26,40.f,100.f);
    binding(c,modal,{end-kw-45,pos-18,kw,37},{end-37,pos-18,37,37});
    bool pinned=std::find(data.pins.begin(),data.pins.end(),modal)!=data.pins.end();
    for (int i=0;i<3;i++) {
        Rect b{x+i*119.5f,r.b()-47,110,33};
        int startButton=dl->VtxBuffer.Size;
        auto& fx=footerFx[i];
        react(fx,b);
        box(b,i==2?blend(t.accent,t.text,.15f*fx.hover):t.tint(.035f+.06f*fx.hover),10);
        if (i<2) turn(i==0?Reset:Pin,b.cx()-23,b.cy(),13,i==1?t.accent:t.body,
                      (i==0?-.58f:.16f)*fx.hover);
        if (i==1) caption(pinCaption,b.cx()+9,b.cy(),pinned?"Unpin":"Pin",16.8f,t.text,.5f);
        else text(b.cx()+(i==2?0:9),b.cy(),i==0?"Reset":"Close",16.8f,i==2?t.window:t.text,true,.5f);
        transform(startButton,at(b.cx(),b.cy()),1-.03f*fx.press);
        if (!hit(b)) continue;
        if (i==0) {o=Option{}; if(movement) o.intensity=80;}
        if (i==1) {data.pin(modal);pinScroll=10000;}
        if (i==2) dismiss();
    }
    reveal=1;
    if (click && !blocked && !dialog.contains(mouse)) dismiss();
}
void UI::picker() {
    auto& c=data.cards[subject];
    float x=popupBox.x+12,y=popupBox.y+12;
    Rect sv{x,y,190,129},hr{x,y+139,190,10},ar{x,y+157,190,10};
    start(sv,Drag::Sat);start(hr.inset(-2),Drag::Hue);start(ar.inset(-2),Drag::Alpha);
    if (drag==Drag::Sat) {sat=clamp((mouse.x-x)/sv.w);val=1-clamp((mouse.y-y)/sv.h);}
    if (drag==Drag::Hue) hue=clamp((mouse.x-x)/hr.w);
    if (drag==Drag::Alpha) alpha=clamp((mouse.x-x)/ar.w);
    auto hsv=[](float h,float s,float v,float a=1) {
        ImVec4 col{};
        ImGui::ColorConvertHSVtoRGB(h,s,v,col.x,col.y,col.z);
        col.w=a;return ImGui::ColorConvertFloat4ToU32(col);
    };
    if (drag==Drag::Hue || drag==Drag::Sat || drag==Drag::Alpha) c.color=hsv(hue,sat,val,alpha);
    auto gradient=[&](Rect q,Color a,Color b,Color d,Color e) {
        dl->AddRectFilledMultiColor(at(q.x,q.y),at(q.r(),q.b()),fade(a,opacity),fade(b,opacity),fade(d,opacity),fade(e,opacity));
    };
    Color pure=hsv(hue,1,1);
    gradient(sv,rgb(0xffffff),pure,pure,rgb(0xffffff));
    gradient(sv,0,0,rgb(0),rgb(0));
    for (int i=0;i<6;i++) {
        auto a=hsv(i/6.f,1,1), b=hsv((i+1)/6.f,1,1);
        gradient({hr.x+i*hr.w/6,hr.y,hr.w/6,10},a,b,b,a);
    }
    for(int i=0;i<38;i++) for(int j=0;j<2;j++)
        box({ar.x+i*5,ar.y+j*5,5,5},t.tint((i+j)%2?.2f:.06f));
    Color solid=c.color|0xff000000u;
    gradient(ar,fade(solid,0),solid,solid,fade(solid,0));
    auto cursor=[&](float px,float py) {
        dl->AddCircle(at(px,py),5*scale,fade(rgb(0),opacity),24,2*scale);
        dl->AddCircle(at(px,py),4*scale,fade(rgb(0xffffff),opacity),24,1.5f*scale);
    };
    cursor(x+sat*sv.w,y+(1-val)*sv.h);
    cursor(x+hue*hr.w,hr.cy());cursor(x+alpha*ar.w,ar.cy());
    Rect field{x,y+176,120,27};
    char code[10];
    std::snprintf(code,sizeof(code),"%02X%02X%02X",c.color&255,(c.color>>8)&255,(c.color>>16)&255);
    if (hit(field)) {editHex=true;hex.clear();}
    if (editHex) {
        for(auto ch:ImGui::GetIO().InputQueueCharacters) if (ch<128 && std::isxdigit(ch) && hex.size()<6)
            hex+=char(std::toupper(ch));
        if(ImGui::IsKeyPressed(ImGuiKey_Backspace) && !hex.empty()) hex.pop_back();
        if(hex.size()==6) {
            c.color=fade(rgb(unsigned(std::strtoul(hex.c_str(),nullptr,16))),alpha);
            auto v=ImGui::ColorConvertU32ToFloat4(c.color);
            ImGui::ColorConvertRGBtoHSV(v.x,v.y,v.z,hue,sat,val);
            editHex=false;
        } else if(click && !field.contains(mouse)) editHex=false;
    }
    box(field,t.tint(.05f),7);
    text(x+8,field.cy(),std::string("#")+(editHex?hex+"_":code),14.4f,t.text);
    for(int i=0;i<2;i++) {
        Rect b{x+128+i*34,field.y,28,27};
        react(popFx[i],b);
        box(b,t.tint(.04f+.055f*popFx[i].hover),7);
        icon(i?Reset:Copy,b.cx(),b.cy(),12,t.body);
        if(hit(b)) {
            if (i==0) {ImGui::SetClipboardText((std::string("#")+code).c_str());notify("Color copied");}
            else {
                c.color=rgb(subject==0?0xcc1791:subject==1?0xffad70:0x6b91ff);
                show(Popup::Picker,anchor,subject);
            }
        }
    }
}


void UI::popup() {
    auto screen=ImGui::GetIO().DisplaySize;
    float left=(10-origin.x)/scale,top=(10-origin.y)/scale;
    float right=(screen.x-10-origin.x)/scale,bottom=(screen.y-10-origin.y)/scale;
    float w=240,h=110;
    switch(pop) {
        case Popup::Theme: w=344;h=304;break;
        case Popup::Picker: w=214;h=227;break;
        case Popup::KeyMode: h=90;break;
        case Popup::Options: case Popup::Choice: w=std::max(135.f,anchor.w);h=115;break;
        case Popup::More:h=313;break;
        default:break;
    }
    float x=anchor.cx()-w*.5f,y=anchor.b()+11;
    if (pop==Popup::Choice || pop==Popup::Options) x=anchor.r()-w;
    if (pop==Popup::KeyMode) x=anchor.r()-w;
    if (pop==Popup::Picker) {
        x=anchor.r()+10;
        y=anchor.cy()-h+16;
    } else if (y+h>bottom) y=anchor.y-h-10;
    x=std::clamp(x,left,std::max(left,right-w));
    y=std::clamp(y,top,std::max(top,bottom-h));
    popupBox={x,y,w,h};
    if (click && !popupBox.contains(mouse)) {dismiss();consumed=true;}
    shadow(popupBox,19,.37f);
    glass(popupBox,19,t.window,std::max(.80f,t.glassOpacity),true);
    reveal=progress(popupAge,.16f);
    clip(popupBox);
    if (pop==Popup::Theme) {
        text(x+16,y+23,"Appearance",18.5f,t.text);
        for(int i=0;i<9;i++) {
            Rect q{x+16+(i%3)*104,y+53+(i/3)*80,94,70};
            auto& p=themes[i];
            react(popFx[i],q);
            int startItem=dl->VtxBuffer.Size;
            float focus=.2f+.5f*popFx[i].hover;
            box(q,p.window,11,i==theme?p.text:fade(p.accent,focus));
            box({q.x+9,q.y+10,11,28},p.tint(.065f),4);
            box({q.x+27,q.y+10,56,11},p.tint(.065f),4);
            box({q.x+27,q.y+27,31,4.5f},p.accent,3);
            if (theme==i) icon(Check,q.r()-17,q.b()-17,13,p.body);
            float paint=progress(popupAge,.16f,.03f*(i/3));
            transform(startItem,at(q.cx(),q.cy()),1-.03f*popFx[i].press,4*(1-paint)-2*popFx[i].hover,paint);
            if (hit(q) && theme!=i) {
                theme=i; wipe=reduced?1.f:0.f; wipeCenter=at(body.cx(),area.cy());
            }
        }
    } else if (pop==Popup::Picker) picker();
    else if (pop==Popup::Choice || pop==Popup::Options) {
        auto& c=data.cards[subject];
        const char* titles[]={"Compact","Standard","Detailed","Automatic","Manual","On input",
                              "Top","Center","Base","Outline","Solid","Dash"};
        int index=pop==Popup::Options?(c.category==Movement?3:0):(c.title=="Aim Point"?6:9);
        int value=pop==Popup::Choice?int(c.value):c.option.mode;
        optionY=reduced?float(value):ease(optionY,float(value),25);
        box({x+7,y+7+34*optionY,w-14,33},fade(t.accent,.18f),9);
        for (int i=0;i<3;i++) {
            int startItem=dl->VtxBuffer.Size;
            Rect q{x+7,y+7+34*i,w-14,33};
            react(popFx[i],q);
            box(q,t.tint(.065f*popFx[i].hover),9);
            text(q.x+10,q.cy(),titles[index+i],16.5f,t.text);
            if(i==value) icon(Check,q.r()-15,q.cy(),10,t.accent);
            float paint=progress(popupAge,.15f,.03f*i);
            transform(startItem,at(q.cx(),q.cy()),1-.03f*popFx[i].press,4*(1-paint),paint);
            if(hit(q)) {
                if (pop==Popup::Choice) c.value=float(i);
                else c.option.mode=i;
                dismiss();
            }
        }
    } else if (pop==Popup::KeyMode) {
        auto& o=data.cards[subject].option;
        text(x+13,y+24,"Activation mode",17.8f,t.text);
        box({x+13,y+41,w-26,36},t.tint(.05f),12,t.tint(.075f));
        detailMenu=reduced?float(o.hold):ease(detailMenu,o.hold?1.f:0.f);
        box({x+15+105*detailMenu,y+43,105,32},t.active(),10);
        for(int i=0;i<2;i++) {
            Rect q{x+15+105*i,y+43,105,32};
            react(popFx[i],q);
            box(q,t.tint(.045f*popFx[i].hover),10);
            text(q.cx(),q.cy(),i?"Hold":"Toggle",17.f,t.text,true,.5f);
            if (hit(q)) o.hold=i!=0;
        }
    } else if (pop==Popup::More) {
        text(x+16,y+23,"Menu",18.5f,t.text);
        auto& rows=rowLayout[category][data.categories[category].current];
        bool wide=std::any_of(rows.begin(),rows.end(),[](auto& row){return row.expanded;});
        const char* names[]={"Zoom in","Zoom out","Reset layout","Reduce motion",wide?"Compact cards":"Expand cards","Full left sidebar","Exit"};
        Icon icons[]={Plus,Minus,Reset,Activity,Grid,Left,Close};
        showReduced=ease(showReduced,reduced?1.f:0.f);
        for(int i=0;i<7;i++) {
            int startItem=dl->VtxBuffer.Size;
            Rect q{x+9,y+43+37*i,w-18,36};
            react(popFx[i],q);
            box(q,t.tint(.06f*popFx[i].hover),10);
            icon(icons[i],q.x+15,q.cy(),12,t.accent);
            text(q.x+34,q.cy(),names[i],16.8f,t.text);
            if(i==3 && showReduced>0) icon(Check,q.r()-18,q.cy(),13,fade(t.accent,showReduced));
            float paint=progress(popupAge,.15f,.03f*std::min(i,3));
            transform(startItem,at(q.cx(),q.cy()),1-.03f*popFx[i].press,4*(1-paint),paint);
            if (!hit(q)) continue;
            if(i==0 || i==1) zoom=std::clamp(zoom+(i?-.05f:.05f),.7f,1.6f);
            if(i==2) {
                rowLayout={};
                panels={};side=-1;header=0;compact=false;offset={};zoom=1;favorites=false;
                std::sort(data.order.begin(),data.order.end());
                change(0,1);
            }
            if(i==3) {reduced=!reduced;continue;}
            if(i==4) for(auto& row:rows) row.expanded=!wide;
            if(i==5) fullLeft();
            if(i==6) quit=true;
            dismiss();
        }
    } else {
        bool account=pop==Popup::Account;
        text(x+16,y+23,account?"Neutron":"Notifications",18.5f,t.text);
        rule(x+15,y+44,w-30);
        icon(account?User:Bell,x+25,y+75,16,t.accent);
        text(x+46,y+65,account?"Local profile":"Layout ready",15.5f,t.text);
        text(x+46,y+86,account?std::to_string(data.pins.size())+" pinned controls":"Drag cards to rearrange.",14.3f,t.body,false);
    }
    endClip();
    reveal=1;
}
void UI::overlays() {
    if (modal>=0) {
        modalOpen=ease(modalOpen,modalClosing?0.f:1.f,22);
        gfx::blur(dl,modalOpen);
        dl->AddRectFilled({},ImGui::GetIO().DisplaySize,fade(rgb(0x030812),modalOpen*.24f));
        blocked=pop!=Popup::None || modalClosing;
        opacity=modalOpen;
        int startDialog=dl->VtxBuffer.Size;
        settings();
        transform(startDialog,at(dialog.cx(),dialog.cy()),.96f+.04f*modalOpen,12*(1-modalOpen));
        opacity=1;
        if (modalClosing && modalOpen<.02f) {modal=-1; modalClosing=false;}
    }
    if(pop!=Popup::None) {
        open=ease(open,popClosing?0.f:1.f,25);
        blocked=popClosing;
        opacity=open;
        int startPopup=dl->VtxBuffer.Size;
        popup();
        float ox=std::clamp(anchor.cx(),popupBox.x,popupBox.r());
        float oy=std::clamp(anchor.cy(),popupBox.y,popupBox.b());
        float dir=popupBox.cy()>anchor.cy()?-1.f:1.f;
        transform(startPopup,at(ox,oy),.95f+.05f*open,dir*5*(1-open));
        opacity=1;
        if (popClosing && open<.02f) {pop=Popup::None;popClosing=false;}
    }
    alertTime=std::max(0.f,alertTime-dt);
    toast=ease(toast,alertTime>0?1.f:0.f,22);
    if(toast>.001f) {
        int startToast=dl->VtxBuffer.Size;
        float w=width(alert,15.5f)+44;
        opacity=toast;
        box({410-w/2,851,w,46},t.top,20,t.tint(.16f));
        text(410,874,alert,15.5f,t.text,true,.5f);
        transform(startToast,at(410,874),.97f+.03f*toast,16*(1-toast));
        opacity=1;
    }
    if (wipe<1) {
        if (wipe==0) gfx::captureTheme(dl);
        else {
            gfx::reveal(dl,wipeCenter,1024*scale*wipe*(2-wipe));
        }
        wipe=clamp(wipe+dt/.67f);
    }
}
}

