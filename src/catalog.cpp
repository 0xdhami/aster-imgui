#include "ui.hpp"

namespace aster {
namespace {
Theme palette(unsigned window,unsigned top,unsigned card,unsigned accent,
              unsigned title,unsigned body,unsigned filter,float opacity) {
    return {rgb(window),rgb(top),rgb(card),rgb(accent),rgb(title),rgb(body),rgb(filter),opacity};
}
}
const Theme themes[9]={
    // Window, toolbar, cards, accent, text, secondary text, transmitted light, opacity
    palette(0x080f0e,0x101e1c,0x0f1a18,0x79efbc,0xf2fcf9,0xc1d4cf,0x388e72,.75f),
    palette(0xe9f0fc,0xc6d5ec,0xe7edfa,0x214b9e,0x122348,0x2e4060,0xbedaff,.87f),
    palette(0x08121e,0x10243b,0x0e1c2c,0x7fc4ff,0xf1f8ff,0xbfd3e6,0x367fc6,.76f),
    palette(0x0b1219,0x17232f,0x141c25,0xb9d9eb,0xf4f9ff,0xc8d5df,0x5285ac,.73f),
    palette(0x1c0d16,0x311825,0x28131f,0xf1a5c7,0xfff1f8,0xe0bfd1,0xb54980,.76f),
    palette(0x08090f,0x10162b,0x0e1120,0x779aff,0xf1f4ff,0xc4ccee,0x394da1,.80f),
    palette(0x0d1730,0x142449,0x112344,0x83abff,0xf2f6ff,0xc4d4f4,0x325de0,.74f),
    palette(0x211007,0x321b0c,0x2c170c,0xffa765,0xfff4e6,0xe7c9b4,0xd17b32,.76f),
    palette(0x0f190c,0x1d2d15,0x182611,0xb3e684,0xf2fce9,0xc9dabc,0x79a84a,.77f)
};

Library::Library() : categories{{
    {"Combat",60,{"Triggerbot","Smooth Aimbot","Silent Aimbot"},1},
    {"Movement",35,{"Movement","Strafing"}},
    {"Player",39,{"Player HUD","Inventory"},1},
    {"Visuals",38,{"Players","Objects"}},
    {"Radar",28,{"Map","Markers"}},
    {"HUD",36,{"Indicators","Layout"}},
    {"Render",31,{"World","Effects"}},
    {"Misc",35,{"General","Shortcuts"}}
}} {
    using K=Kind;
    auto add=[&](const char* title,const char* desc,K kind=K::Plain,bool on=true,bool star=false,
                 int cat=0,int tab=1)->Card& {
        Card c;
        c.title=title; c.description=desc; c.kind=kind; c.category=cat; c.section=tab;
        c.on=on; c.enabled=on?1.f:0.f; c.star=star; c.marked=star?1.f:0.f;
        order.push_back(int(cards.size()));
        return cards.emplace_back(c);
    };
    add("Guide Color","Tint the alignment guides so they remain visible over both bright and dark scenes in the preview.",K::Tint).color=rgb(0xcc1791);
    add("Ring Color","Set a separate color for the ring around the selected sample marker to distinguish it from the reticle.",K::Tint).color=rgb(0xffad70);
    add("Preview Shortcut","Assign a shortcut for the reticle preview and use the switch to enable or disable the binding.",K::Bind).option.key="D";
    add("Overlay Shortcut","Assign a separate shortcut for the guides and markers shown over the reticle preview.",K::Bind).option.key="Alt";
    add("Motion Preview","Trace the reticle between sample positions to see where it accelerates, slows down, and settles.",K::Detail,true,true);
    add("Recoil Preview","Plot a sample spray pattern so the first shots and later recoil are easy to compare.",K::Plain,true,true);
    add("Bot Filter","Separate player and practice-bot markers so you can focus on the targets you want to review.",K::Plain,true,true);
    add("Smooth Aimbot","Compare a smooth reticle sweep with a direct jump between two fixed markers in the combat preview.",K::Detail,true,true);
    add("Target Ring","Draw a ring around the selected sample target so it stands out when several markers overlap.",K::Plain,true,true);
    add("FOV Circle","Draw the selection radius around the reticle so you can see which example markers are inside it.",K::Plain,false,true);
    add("Reticle Trail","Leave fading marks along the reticle path so changes in direction are easy to follow.",K::Slider).value=81;
    add("Easing Curve","Plot the reticle's speed over time and compare linear motion with a gradual start and finish.",K::Detail,true,true);
    add("Aim Point","Preview the reference point at the top, center, or base of a sample marker to compare alignment.",K::Choice);
    add("Target Priority","Rank the sample targets by distance or proximity to the reticle and show the order beside each one.");
    add("Center Dot","Place a small dot at the center of the reticle so the exact aim point stays visible on busy backgrounds.",K::Detail,true,true);
    add("Aim Guide","Draw short guides from the reticle toward the sample point to make horizontal and vertical offsets clear.",K::Detail,false,true);
    add("Arc Preview","Draw a curved path between the reticle and a sample point so you can compare it with a straight path.",K::Plain,true,true);
    add("Target Pulse","Animate a brief ring around a newly selected sample so changes in focus catch the eye.",K::Plain,false,true);
    add("Aim Reference","Keep a fixed mark at the starting position so the reticle's movement can be judged against it.",K::Plain,false);
    add("Reticle Scale","Compare reticle sizes at the same camera framing to see how much of a sample each one covers.",K::Slider).value=123;
    add("Reticle Color","Compare reticle colors against light and dark scenes to see which stays easiest to read.",K::Tint,false).color=rgb(0x6b91ff);
    add("Target Brackets","Draw open corners around the sample target to show its bounds while keeping the center clear.",K::Choice);
    add("Movement Speed","Compare movement speed with different weapons drawn and see how it changes between walking and running.",K::Detail,true,false,1,0).option.intensity=80;
    add("Buy Presets","Save weapon and utility loadouts with their total cost before the next buy round.",K::Plain,true,false,2,1);
    add("Kevlar & Helmet","Show equipped Kevlar and helmet status at a glance while checking a sample loadout.",K::Detail,true,false,2,1);
    add("Inventory HUD","Place a compact inventory panel on screen so selected items and open slots can be seen together.",K::Plain,false,false,2,1);
    add("Armor Status","Group the equipped armor pieces and their condition values in a single status row.",K::Plain,false,false,2,1);
    add("Item Durability","Show remaining durability beside the selected item so worn equipment can be spotted quickly.",K::Plain,false,false,2,1);
    add("Weapon Slots","Preview the active weapon slot alongside your secondary, knife, and grenades.",K::Detail,true,false,2,1);
    add("Stack Counter","Display how many units are in each sample stack so partial stacks are easy to distinguish.",K::Plain,true,false,2,1);
    add("Container Labels","Put a name above each sample container marker to separate nearby storage locations.",K::Detail,true,false,2,1);
    add("Item Rarity","Use a dedicated color for each sample rarity to make otherwise similar items easier to distinguish.",K::Plain,false,false,2,1);
    add("Utility Slots","Show equipped grenades and their shortcuts beside the active weapon slot.",K::Detail,true,false,2,1);
    add("Slot Numbers","Label the inventory slots with their shortcuts in the loadout preview.",K::Plain,false,false,2,1);
    add("Equipment Rows","Separate equipped items by slot so armor and tools stay easy to scan.",K::Detail,false,false,2,1);

    // Additional pages use the same local setting types as the recorded pages.
    auto page=[&](int cat,int tab,const char* names) {
        std::string titles=names;
        size_t start=0;
        int n=0;
        while (start<titles.size()) {
            size_t end=titles.find('|',start);
            std::string title=titles.substr(start,end-start);
            static const char* descriptions[]={
                "Show %s beside the selected sample so changes are easy to follow.",
                "Adjust how %s appears when the panel switches between compact and full views.",
                "Keep %s visible while comparing the current selection with the previous one.",
                "Use a separate tint for %s to keep it readable against the scene.",
                "Set the size of %s relative to the rest of the preview.",
                "Choose a shortcut for %s and select how the binding is activated.",
                "Include %s in the current layout and remember its display preferences.",
                "Show %s in the preview without moving the surrounding markers."
            };
            constexpr K kinds[]={K::Plain,K::Detail,K::Plain,K::Tint,K::Slider,K::Bind,K::Detail,K::Plain};
            char desc[220]{};
            std::snprintf(desc,sizeof(desc),descriptions[n%8],title.c_str());
            auto& c=add(title.c_str(),desc,kinds[n%8],n%3!=2,false,cat,tab);
            c.value=60; c.color=rgb(0x79a7fe);
            if (end==std::string::npos) break;
            start=end+1; ++n;
        }
    };
    page(0,0,"Triggerbot|Timing Guide|Contact Marker|Signal Color|Trigger Zone|Trigger Shortcut|Impact Preview|Hit Indicator|Release Timer|Shot History|Contact Ring|Event Color|Pulse Width|Reset Shortcut|Reaction Time|Click History|Trigger Count|Marker Delay|Burst Preview");
    page(0,2,"Silent Aimbot|Angle Preview|Focus Point|Angle Color|Capture Radius|Focus Shortcut|Point Spacing|Selection Cone|Sample Path|Snap Preview|Direction Line|Focus Color|Marker Size|Path Shortcut|Cone Preview|Distance Label|Ghost Reticle|Point History|Guide Marks");
    page(1,0,"Velocity|Jump Preview|Landing Point|Velocity Color|Speed Scale|Walk Shortcut|Momentum|Path Markers|Ground Speed|Step Height|Jump Count|Path Color|Track Width|Jump Shortcut|Acceleration|Stride Length|Airtime");
    page(1,1,"Strafe Guide|Turn Preview|Strafe History|Strafe Color|Turn Angle|Strafe Shortcut|Direction Preview|Turn Markers|Air Speed|Side Speed|Movement Keys|Key Color|Trail Scale|Reset Path|Path History|Input Graph|Ground Track");
    page(2,0,"Player HUD|Status Panel|Health Bar|Status Color|Panel Scale|Status Shortcut|Armor Bar|Player Name|Round Summary|Damage History|Player Icon|Health Color|Bar Width|Summary Shortcut|Team List|Match Timer|Score Display|Avatar");
    page(2,1,"Active Item|Item Preview|Reserve Ammo|Slot Color|Slot Size|Quick Slot|Loadout Info|Item Count|Purchase List");
    page(3,0,"Player Labels|Marker Preview|Health Labels|Label Color|Label Scale|Labels Shortcut|Outline Preview|Name Plate|Team Color|Player Distance|Status Mark|Outline Color|Outline Width|Marker Shortcut|Highlight|Edge Arrows|Marker Fade|Label Spacing|Team Icons");
    page(3,1,"Item Markers|Object Preview|Object Names|Object Color|Object Size|Object Shortcut|Pickup Labels|Objective|Zone Borders|Zone Labels|Range Marks|Zone Color|Zone Scale|Zone Shortcut|Timer Labels|Beacon|Item Symbols|Shadow|Object Count");
    page(4,0,"Radar|Map View|North Indicator|Map Color|Map Scale|Map Shortcut|Orientation|Grid Lines|Location|Zoom Preview|Compass|Compass Color|Map Opacity|Zoom Shortcut");
    page(4,1,"Markers|Marker Groups|Team Dots|Dot Color|Dot Radius|Ping Shortcut|Ping Style|Marker Trail|Ping Timer|Point Labels|Area Names|Ping Color|Icon Size|Clear Pings");
    page(5,0,"Watermark|Status Icons|Clock|Clock Color|Clock Scale|Clock Shortcut|Keybinds|Notifications|Frame Rate|Session Time|Input Meter|Meter Color|Meter Size|HUD Shortcut|Counters|Speed Display|Event Feed|Scoreboard");
    page(5,1,"Anchors|Alignment|Safe Area|Grid Color|Grid Spacing|Grid Shortcut|Snap Points|Dock Guides|Aspect Ratio|Padding|Widget Bounds|Border Color|Widget Scale|Layout Shortcut|Margins|Overlay Preview|Panel Labels|Panel Lock");
    page(6,0,"Sky|Lighting|Clouds|Sky Color|Brightness|Sky Shortcut|Cloud Cover|Weather|Shadows|Water|Reflections|Fog Color|Fog Amount|Fog Shortcut|Time of Day|Horizon");
    page(6,1,"Bloom|Motion Blur|Vignette|Bloom Color|Bloom Strength|Bloom Shortcut|Lens Effects|Particles|Color Grading|Contrast|Edge Light|Light Color|Light Strength|Light Shortcut|Exposure");
    page(7,0,"Session|Profiles|Clock Format|Profile Color|Interface Scale|Profile Shortcut|Layout Memory|Welcome Panel|Reminder|Activity|Badge|Badge Color|Badge Scale|Panel Shortcut|History|Sound|Hints|Event Log");
    page(7,1,"Shortcut List|Key Preview|Key Names|Key Tint|Key Size|Menu Shortcut|Input Mode|Key History|Mouse Buttons|Input Display|Shortcut Hints|Hint Color|Hint Scale|Reset Keys|Active Keys|Modifier Keys|Bindings");
    pins={find("Buy Presets"),find("Motion Preview"),find("Smooth Aimbot")};
}
int Library::find(const std::string& title) const {
    for (int i:order) if (cards[i].title==title) return i;
    return -1;
}
void Library::pin(int id) {
    auto it=std::find(pins.begin(),pins.end(),id);
    if (it==pins.end()) {cards[id].pinAlpha=0;cards[id].pinY=-1;pins.push_back(id);}
    else pins.erase(it);
}
} // namespace aster


