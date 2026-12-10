/*
 * The shader notice: while aurora compiles shader pipelines, a line in the bottom-left
 * corner says so and counts them down, so a slow start or a hitch reads as work rather
 * than a hang. Aurora compiles every pipeline in its cache at startup, in the
 * background (2,542 on Endymion's Mac on 2026-11-11); with Metal's shader cache warm
 * that takes about a second, but cold (after a macOS update) well over a minute.
 * Under --fast a frame still waits for the pipelines its own draws asked for
 * (settle_pipelines in vi.c), so the notice can't show during such a wait, only while
 * the rest compiles behind the game.
 *
 * The notice stays off in --background runs, so unattended captures are unchanged; the
 * log lines below are written either way.
 */

#include <aurora/gfx.h>
#include <aurora/imgui.h>

#include <SDL3/SDL_timer.h>

#include <cstdint>

#define MODULE "skies::shaders"

extern "C" {
#include "platform.h"
}

namespace {

constexpr Uint64 kShowAfterNs = 500000000ull; /* a short burst is not worth a notice */

Uint64 busy_since;
uint32_t most_queued;

} // namespace

/* Before aurora_end_frame: the notice, while pipelines are compiling. */
extern "C" void skies_shader_notice_draw(void) {
    const uint32_t queued = aurora_get_stats()->queuedPipelines;
    const Uint64 now = SDL_GetTicksNS();
    if (queued == 0) {
        if (busy_since != 0 && now - busy_since >= kShowAfterNs) {
            skies_log(SKIES_LOG_INFO, MODULE, "shader pipelines compiled: %u in %.1f s", most_queued,
                      (double)(now - busy_since) / 1e9);
        }
        busy_since = 0;
        most_queued = 0;
        return;
    }
    if (busy_since == 0) {
        busy_since = now;
    }
    if (queued > most_queued) {
        most_queued = queued;
    }
    if (now - busy_since < kShowAfterNs || skies_background_mode()) {
        return;
    }
    ImGuiIO &io = ImGui::GetIO();
    ImGui::SetNextWindowPos(ImVec2(16.0f, io.DisplaySize.y - 16.0f), ImGuiCond_Always, ImVec2(0.0f, 1.0f));
    ImGui::SetNextWindowBgAlpha(0.6f);
    ImGui::Begin("Shaders", nullptr,
                 ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDecoration |
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::SetWindowFontScale(1.3f);
    ImGui::Text("Compiling shaders... %u left", queued);
    ImGui::End();
}
