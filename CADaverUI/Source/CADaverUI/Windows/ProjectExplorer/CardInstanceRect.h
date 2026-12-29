#pragma once

#include <imgui.h>

struct CardInstanceRect
{
    ImVec2 min;
    ImVec2 max;
    bool   hovered = false;
};
