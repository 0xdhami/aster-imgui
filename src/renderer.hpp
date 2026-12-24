#pragma once
#include "host.hpp"
#include <imgui.h>
namespace aster {
enum Icon { Combat, Movement, Player, Visuals, Radar, Hud, Render, Misc, User, Trigger, Aim, Silent, Star, Favorite, Moon, Bell, More, Gear, Pin, Down, Close, Check, Reset, Left, Right, Search, Eye, Lock, Time, Info, Plus, Minus, Palette, Settings, Sun, DragIcon, Copy, Folder, Key, Activity, Grid, IconCount };
namespace gfx {
ImFont* font(bool bold);
void icon(ImDrawList* list, Icon index, ImVec2 center, float size, ImU32 color);
void begin(ImDrawList* list);
void glass(ImDrawList* list, ImVec2 a, ImVec2 b, float rounding, ImU32 filter, bool live);
void blur(ImDrawList* list, float amount);
void captureTheme(ImDrawList* list);
void reveal(ImDrawList* list, ImVec2 center, float radius);
}
}

