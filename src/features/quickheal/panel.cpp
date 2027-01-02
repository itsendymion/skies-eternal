/* A field-menu overlay. The party screen owns all input, including confirm. */
#include <aurora/imgui.h>
#include <algorithm>
#include <cstdio>

extern "C" {
#include "heal.h"
#include "platform.h"
#include "../language/language.h"
}

ImFont *skies_launcher_overlay_font(bool heading);
ImFont *skies_dialogue_log_japanese_font();

namespace {
constexpr ImU32 ink = IM_COL32(60, 38, 24, 255);
constexpr ImU32 brown = IM_COL32(104, 66, 33, 255);
constexpr ImU32 green = IM_COL32(25, 92, 72, 255);
constexpr ImU32 gold = IM_COL32(216, 158, 71, 255);
constexpr ImU32 cream = IM_COL32(255, 241, 201, 255);
constexpr ImU32 navy = IM_COL32(30, 46, 61, 255);

struct Panel {
    ImDrawList *draw;
    ImFont *font;
    float x, y, unit;

    ImVec2 at(float left, float top) const { return {x + unit * left, y + unit * top}; }

    void box(float left, float top, float right, float bottom, ImU32 colour, float radius = 0) const {
        draw->AddRectFilled(at(left, top), at(right, bottom), colour, radius * unit);
    }

    void arrow(float left, float top, ImU32 colour) const {
        box(left, top - .055f, left + .58f, top + .055f, colour);
        draw->AddTriangleFilled(at(left + .45f, top - .23f), at(left + .45f, top + .23f),
                                at(left + .8f, top), colour);
    }

    void label(float left, float top, float size, const char *text, ImU32 colour, float align = 0) const {
        float height = size * unit;
        float width = font->CalcTextSizeA(height, 10000, 0, text).x;
        ImVec2 point = at(left, top);
        point.x -= width * align;
        draw->AddText(font, height, point, colour, text);
    }
};
} // namespace

void skies_quick_heal_paint(const HealPreview *view, const char *notice) {
    ImVec2 screen = ImGui::GetIO().DisplaySize;
    ImFont *font = skies_launcher_overlay_font(false);
    if (!font) {
        font = ImGui::GetFont();
    }
    float unit = std::min(screen.x / 28.f, screen.y / 23.f);
    ImDrawList *draw = ImGui::GetForegroundDrawList();
    if (!view) {
        Panel hint{draw, font, unit * .55f, unit * .38f, unit};
        const char *text = notice ? notice : "Y   Quick Heal";
        float width = font->CalcTextSizeA(.85f * unit, 10000, 0, text).x / unit;
        hint.box(0, 0, width + 1.f, 1.42f, IM_COL32(24, 27, 34, 226), .28f);
        hint.label(.5f, .27f, .85f, text, cream);
        return;
    }
    const HealParty &before = view->before, &after = view->plan.after;
    const char *methods[] = {"Magic only", "Items only", "Magic first"};
    const char *names[] = {"Sacri", "Sacres", "Sacrum", "Sacrulen"};
    int members = 0, items = 0;
    for (const auto &m : before.member) {
        members += m.id >= 0;
    }
    for (int i = 0; i < HEAL_KINDS; i++) {
        items += before.stock[i] != after.stock[i];
    }
    float height = 10.8f + members * 1.45f + (items ? 1.15f + ((items + 1) / 2) * 1.1f : 0);
    Panel p{draw, font, (screen.x - 24 * unit) * .5f, (screen.y - height * unit) * .5f, unit};
    draw->AddRectFilled({0, 0}, screen, IM_COL32(12, 14, 24, 145));
    p.box(.18f, .24f, 24.18f, height + .24f, IM_COL32(17, 12, 10, 145), .48f);
    p.box(0, 0, 24, height, ink, .4f);
    p.box(.09f, .09f, 23.91f, height - .09f, gold, .35f);
    p.box(.2f, .2f, 23.8f, height - .2f, cream, .28f);
    draw->AddRectFilledMultiColor(p.at(.28f, 2.4f), p.at(23.72f, height - 1.85f),
                                  IM_COL32(221, 165, 90, 68), IM_COL32(221, 165, 90, 16),
                                  IM_COL32(221, 165, 90, 68), IM_COL32(221, 165, 90, 16));
    p.box(.25f, .25f, 23.75f, 2.45f, navy, .2f);
    p.label(12, .65f, 1.28f, "Quick Heal", cream, .5f);
    for (float x : {1.5f, 22.5f}) {
        p.box(x - .43f, 1.2f, x + .43f, 1.5f, gold);
        p.box(x - .15f, .92f, x + .15f, 1.78f, gold);
    }
    p.label(1.1f, 2.95f, .82f, "Party", brown);
    p.label(13.8f, 2.95f, .82f, "HP", brown, 1);
    p.label(22.9f, 2.95f, .82f, "MP", brown, 1);
    p.box(1, 3.97f, 23, 4.03f, gold);
    char text[64];
    Panel names_panel = p;
    if (skies_language_japanese() && skies_dialogue_log_japanese_font()) {
        names_panel.font = skies_dialogue_log_japanese_font();
    }
    float y = 4.28f;
    for (int i = 0; i < HEAL_PARTY; i++) {
        const auto &a = before.member[i], &b = after.member[i];
        if (a.id < 0) {
            continue;
        }
        skies_game_text_utf8(a.name, text, sizeof(text));
        names_panel.label(1.1f, y, 1, text, ink);
        if (a.hp != b.hp) {
            std::snprintf(text, sizeof(text), "%d", a.hp);
            p.label(9.6f, y, 1, text, ink, 1);
            p.arrow(10.1f, y + .55f, green);
        }
        std::snprintf(text, sizeof(text), "%d", b.hp);
        p.label(13.8f, y, 1, text, a.hp == b.hp ? ink : green, 1);
        if (a.mp != b.mp) {
            std::snprintf(text, sizeof(text), "%d", a.mp);
            p.label(16.8f, y, 1, text, ink, 1);
            p.arrow(17.2f, y + .55f, brown);
            std::snprintf(text, sizeof(text), "%d (-%d)", b.mp, a.mp - b.mp);
            p.label(22.9f, y, .9f, text, brown, 1);
        } else {
            std::snprintf(text, sizeof(text), "%d", a.mp);
            p.label(22.9f, y, 1, text, ink, 1);
        }
        y += 1.45f;
    }
    if (items) {
        p.label(1.1f, y, .83f, "Crystals to use", brown);
        y += 1.1f;
        int col = 0;
        for (int k = 0; k < HEAL_KINDS; k++) {
            int cost = before.stock[k] - after.stock[k];
            if (cost) {
                std::snprintf(text, sizeof(text), "%s   x%d", names[k], cost);
                p.label(col ? 12.8f : 1.1f, y, .96f, text, ink);
                col ^= 1;
                if (!col) {
                    y += 1.1f;
                }
            }
        }
    }
    y = height - 6.48f;
    for (int row = 0; row < 2; row++, y += 1.48f) {
        bool active = view->row == row;
        bool disabled = row && view->method == ITEMS_ONLY;
        ImU32 colour = active ? cream : disabled ? brown : ink;
        if (active) {
            p.box(.75f, y, 23.25f, y + 1.44f, green, .18f);
            p.label(12.2f, y + .19f, 1, "<", cream);
            p.label(22.6f, y + .19f, 1, ">", cream, 1);
        }
        p.label(1.1f, y + .21f, .97f, row ? "MP reserve" : "Method", colour);
        const char *reserve = disabled ? "Unused" : view->use_all ? "Use all MP" : "Keep half";
        p.label(17.4f, y + .21f, .97f, row ? reserve : methods[view->method], colour, .5f);
    }
    int left = heal_missing(&after);
    if (!view->plan.count) {
        std::snprintf(text, sizeof(text), "No healing available with these settings");
    } else {
        std::snprintf(text, sizeof(text), "%s    +%d HP", left ? "Partial heal" : "Full heal",
                      heal_missing(&before) - left);
    }
    p.label(12, height - 3.18f, .95f, text, left ? brown : green, .5f);
    p.box(.25f, height - 1.92f, 23.75f, height - .25f, navy, .2f);
    p.label(12, height - 1.58f, .96f, view->plan.count ? "A   Heal          B   Cancel" : "B   Cancel", cream, .5f);
}
