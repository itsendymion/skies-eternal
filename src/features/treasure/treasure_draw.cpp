/* A non-interactive HUD badge. All dimensions are relative to the text height. */
#include <aurora/imgui.h>
#include <algorithm>
#include <cstdio>

extern "C" {
#include "treasure.h"
}

ImFont *skies_launcher_overlay_font(bool heading);

namespace {
void chest(ImDrawList *draw, ImVec2 origin, float unit) {
    auto at = [&](float x, float y) { return ImVec2(origin.x + unit * x, origin.y + unit * y); };
    auto box = [&](float x, float y, float w, float h, ImU32 colour, float radius = 0) {
        draw->AddRectFilled(at(x, y), at(x + w, y + h), ImGui::GetColorU32(colour), radius * unit);
    };
    constexpr ImU32 ink = IM_COL32(37, 22, 17, 255), brass = IM_COL32(236, 171, 60, 255);
    constexpr ImU32 light = IM_COL32(255, 226, 135, 255), wood = IM_COL32(151, 66, 33, 255);
    box(0, 1, 24, 19, ink, 3);
    box(1, 2, 22, 7, brass, 2);
    box(2, 2, 20, 2, light, 1);
    box(5, 3, 14, 6, wood, 1);
    box(5, 4, 14, 2, IM_COL32(215, 116, 50, 255));
    box(1, 10, 22, 9, brass, 1);
    box(4, 10, 16, 7, wood);
    box(4, 13, 16, 1, IM_COL32(99, 43, 24, 255));
    box(8, 7, 8, 8, ink, 1);
    box(9, 8, 6, 6, light, 1);
    box(11, 10, 2, 3, ink, 1);
}
} // namespace

void skies_treasure_paint(int opened, int total, float opacity, float below) {
    char count[24];
    std::snprintf(count, sizeof(count), "%d / %d", opened, total);
    ImVec2 screen = ImGui::GetIO().DisplaySize;
    float size = std::max(18.0f, std::min(screen.y, screen.x * 0.75f) / 28.0f);
    ImFont *font = skies_launcher_overlay_font(false);
    if (!font) {
        font = ImGui::GetFont();
    }
    float width = font->CalcTextSizeA(size, 10000, 0, count).x;
    float right = screen.x - size * 0.7f, top = below + size * 0.7f;
    float left = right - width - size * 2.45f;
    ImDrawList *draw = ImGui::GetForegroundDrawList();
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, opacity);
    draw->AddRectFilled(ImVec2(left, top), ImVec2(right, top + size * 1.65f),
                        ImGui::GetColorU32(IM_COL32(18, 23, 33, 205)), size * 0.35f);
    chest(draw, ImVec2(left + size * 0.35f, top + size * 0.3f), size / 20);
    draw->AddText(font, size, ImVec2(right - width - size * 0.4f, top + size * 0.32f),
                  ImGui::GetColorU32(IM_COL32(255, 244, 213, 255)), count);
    ImGui::PopStyleVar();
}
