// Aurora's own layer (window, frames, log settings, pad) for the Vita: what lib/aurora.cpp,
// lib/window.cpp, lib/gx/gx.cpp and lib/dolphin/pad do on a desktop, without SDL and WebGPU.
// It also times the game: each frame's share of the game's thread and of the reader's.
#include "../../../extern/aurora/lib/internal.hpp"
#include "../../../extern/aurora/lib/window.hpp"
#include "../../../extern/aurora/lib/thread.hpp"
#include "../../../extern/aurora/lib/gx/fifo.hpp"
#include "../../../extern/aurora/lib/gx/command_processor.hpp"

#include <aurora/aurora.h>
#include <aurora/event.h>
#include <aurora/gfx.h>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/pad.h>

#include <psp2/power.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/io/fcntl.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

extern "C" {
#include "vita_game.h"
}

namespace aurora {
AuroraConfig g_config;
char g_gameName[4];

namespace thread {
// The game has core 0 to itself, the FIFO's reader core 1, the disc and the clocks core 2.
void set_current(const Options& options) noexcept {
  const bool reader = options.name.find("FIFO") != std::string::npos;
  sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), reader ? SCE_KERNEL_CPU_MASK_USER_1 : SCE_KERNEL_CPU_MASK_USER_2);
}
} // namespace thread

namespace window {
// --widescreen asks for a 16:9 window (src/app/main.c): the picture then fills the Vita's screen.
static bool wide() { return g_config.windowWidth > g_config.windowHeight * 4 / 3; }
AuroraWindowSize get_window_size() {
  return wide() ? AuroraWindowSize{960, 544, 960, 544, 960, 544, 1.0f} : AuroraWindowSize{640, 480, 640, 480, 640, 480, 1.0f};
}
void set_title(const char*) {}
void set_fullscreen(bool) {}
bool get_fullscreen() { return true; }
void set_window_size(uint32_t, uint32_t) {}
void set_window_position(uint32_t, uint32_t) {}
void center_window() {}
void request_frame_buffer_resize() {}
void set_frame_buffer_scale(float) {}
} // namespace window

namespace gfx::depth_peek {
bool read_latest(uint16_t, uint16_t, uint32_t&) noexcept { return false; }
} // namespace gfx::depth_peek

namespace gx {
void set_viewport_policy(AuroraViewportPolicy) noexcept {}
namespace replay {
bool capturing() noexcept { return false; }
void append(const u8*, u32) noexcept {}
} // namespace replay
namespace texture {
// lib/gx/texture.cpp's, without the PC-only formats.
size_t texture_source_size(u32 format, u32 width, u32 height, u32 mipCount) noexcept {
  size_t total = 0;
  for (u32 mip = 0; width != 0 && height != 0 && mip < mipCount; ++mip) {
    const u32 w = std::max(width >> mip, 1u), h = std::max(height >> mip, 1u);
    switch (format) {
    case GX_TF_I4: case GX_TF_C4: case GX_TF_CMPR: total += size_t((w + 7) / 8) * ((h + 7) / 8) * 32; break;
    case GX_TF_I8: case GX_TF_IA4: case GX_TF_C8: total += size_t((w + 7) / 8) * ((h + 3) / 4) * 32; break;
    case GX_TF_RGBA8: total += size_t((w + 3) / 4) * ((h + 3) / 4) * 64; break;
    default: total += size_t((w + 3) / 4) * ((h + 3) / 4) * 32; break;
    }
  }
  return total;
}
} // namespace texture

namespace fifo {
static std::atomic<uint32_t> s_readerTime{0}, s_readerBytes{0}, s_readerCalls{0};
static std::atomic<int> s_readerThread{0};
void clear_draw_cache() noexcept {}
ProcessResult process(const uint8_t* data, uint32_t size) noexcept {
  const uint64_t start = sceKernelGetProcessTimeWide();
  int done = 0;
  const size_t used = vita_stream(data, size, &done);
  s_readerCalls.fetch_add(1, std::memory_order_relaxed);
  s_readerThread.store(sceKernelGetThreadId(), std::memory_order_relaxed);
  s_readerTime.fetch_add(uint32_t(sceKernelGetProcessTimeWide() - start));
  s_readerBytes.fetch_add(uint32_t(used));
  if (used == 0) {
    std::fprintf(stderr, "the reader stopped at command 0x%02x 0x%02x 0x%02x, %u bytes left\n", data[0], data[1], data[2], size);
    return {size, false};
  }
  return {uint32_t(used), done != 0};
}
} // namespace fifo
} // namespace gx
} // namespace aurora

extern "C" unsigned vita_memory_mb(void); // main_vita.c
extern "C" void vita_profile_frame(unsigned frame); // profile.c
extern bool vita_models_say; // gx_texture_vita.cpp
extern "C" unsigned vita_model_stats[4]; // src/engine/graphics/actor_draw.c: VITA_MODEL_STATS

namespace {
using namespace aurora;
AuroraFrameHook s_hook;
uint64_t s_frameStart;
uint32_t s_frame;
std::FILE* s_times;

struct Row { uint32_t game, wait, reader, bytes; };
Row s_rows[300];

void write_rows(uint32_t count) {
  if (s_times == nullptr) {
    return;
  }
  for (uint32_t i = 0; i < count; i++) {
    std::fprintf(s_times, "%u %u %u %u %u\n", unsigned(s_frame - count + i), unsigned(s_rows[i].game), unsigned(s_rows[i].wait),
                 unsigned(s_rows[i].reader), unsigned(s_rows[i].bytes));
  }
  std::fflush(s_times);
}

// A game that shows no frame for 20 s is stuck: crash it, so the system's dump says where. From
// the third quiet second, watch.txt gets each thread's state, by the system's own calls: the
// stuck thread may hold the C library's locks.
std::atomic<uint32_t> s_alive{0};
std::atomic<uint32_t> s_touched{0}; // the second of the last press
SceUID s_gameThread, s_watchThread;
int report(char* line, int size) {
  int sound[5];
  vita_sound_state(sound);
  int used = sceClibSnprintf(line, size, "%u s: frame %u, reads %u, sound due %d done %d waiting %d asked %d;",
                             unsigned(sceKernelGetProcessTimeWide() / 1000000), s_alive.load(), gx::fifo::s_readerCalls.load(), sound[1], sound[2],
                             sound[3], sound[4]);
  const SceUID threads[] = {s_gameThread, gx::fifo::s_readerThread.load(), sound[0], s_watchThread};
  for (const SceUID thread : threads) {
    SceKernelThreadInfo info{};
    info.size = sizeof(info);
    const int got = thread != 0 ? sceKernelGetThreadInfo(thread, &info) : -1;
    if (got >= 0) {
      used += sceClibSnprintf(line + used, size - used, " %s status %u wait %x on %x ran %u ms;", info.name, unsigned(info.status),
                              unsigned(info.waitType), unsigned(info.waitId), unsigned(info.runClocks / 1000));
    }
  }
  line[used++] = '\n';
  return used;
}
int watch(SceSize, void*) {
  const SceUID file = sceIoOpen("ux0:/data/skies-game/watch.txt", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
  static char line[1024];
  for (uint32_t last = 0, quiet = 0, second = 0;;) {
    sceKernelDelayThread(1000000);
    const uint32_t now = s_alive.load(std::memory_order_relaxed);
    quiet = now == last ? quiet + 1 : 0;
    last = now;
    const bool starting = now == 0; // before the first frame the game may convert the disc's scripts for minutes
    const uint32_t idle = uint32_t(sceKernelGetProcessTimeWide() / 1000000) - s_touched.load(std::memory_order_relaxed);
    const bool left = vita_idle_limit != 0 && idle >= vita_idle_limit && !starting;
    if ((quiet == 0 || starting) && !left) {
      // Nobody presses a button in a test run (or a long scene): without this the screen goes
      // off after a while, and the system stops every thread of the game until a button is pressed.
      // A game left lying for vita_idle_limit seconds gets just that, or it would empty the battery.
      sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DEFAULT);
    }
    second++;
    if (quiet < 3 && second % 10 != 0) {
      continue;
    }
    sceIoWrite(file, line, report(line, sizeof(line)));
    if (quiet == (starting ? 1200 : 20)) {
      __builtin_trap();
    }
  }
}

// As lib/aurora.cpp: a frame ended without waiting (aurora_end_frame_deferred) is finished at the
// next frame's end or the first drain before it.
bool s_pending, s_frameWaiting;
uint64_t s_pendingTarget;

void close_frame() {
  static unsigned closed;
  vita_hash_frame(++closed);
  if (s_hook != nullptr) {
    s_hook(AURORA_FRAME_DECODED);
  }
  gx::fifo::end_frame();
  if (s_hook != nullptr) {
    s_hook(AURORA_FRAME_ENDED);
  }
}

void complete_pending() {
  if (!s_pending) {
    return;
  }
  s_pending = false;
  gx::fifo::set_publish_blocked(true);
  gx::fifo::wait_frame(s_pendingTarget);
  vita_capture_end();
  close_frame();
  gx::fifo::set_publish_blocked(false);
  if (s_frameWaiting) {
    s_frameWaiting = false;
    gx::fifo::begin_frame();
  }
}

void end_frame(bool defer, bool show) {
  const uint64_t played = sceKernelGetProcessTimeWide();
  const uint32_t number = __builtin_bswap32(uint32_t(s_frame + 1));
  uint8_t complete[8] = {0x50, 0x20, 0x00}; // gxr_frame_complete
  std::memcpy(complete + 3, &number, 4);
  complete[7] = show;
  gx::fifo::write_data(complete, sizeof(complete));
  complete_pending();
  if (defer) {
    vita_capture();
    s_pendingTarget = gx::fifo::publish_frame();
    gx::fifo::set_pending_frame_hook(complete_pending);
    s_pending = true;
  } else {
    gx::fifo::drain();
    close_frame();
  }
  const uint64_t end = sceKernelGetProcessTimeWide();
  s_rows[s_frame % 300] = {uint32_t(played - s_frameStart), uint32_t(end - played), gx::fifo::s_readerTime.exchange(0),
                           gx::fifo::s_readerBytes.exchange(0)};
  { // VITA_MODEL_STATS=FROM:TO (src/engine/graphics/actor_draw.c)
    static int from = -1, to;
    if (from < 0) {
      const char* range = getenv("VITA_MODEL_STATS");
      from = range ? atoi(range) : 0;
      to = range && strchr(range, ':') ? atoi(strchr(range, ':') + 1) : 0;
    }
    if (to != 0 && s_frame + 1 >= uint32_t(from) && s_frame + 1 <= uint32_t(to)) {
      fprintf(stderr, "models %u: %u, %u vertices; sending nothing %u, %u vertices\n", s_frame + 1, vita_model_stats[0],
              vita_model_stats[1], vita_model_stats[2], vita_model_stats[3]);
    }
    std::memset(vita_model_stats, 0, sizeof(vita_model_stats));
    vita_models_say = to != 0 && s_frame + 2 >= uint32_t(from) && s_frame + 2 <= uint32_t(to);
  }
  s_frame++;
  vita_profile_frame(s_frame);
  s_alive.store(s_frame, std::memory_order_relaxed);
  if (s_frame % 300 == 0) {
    write_rows(300);
    uint64_t game = 0, reader = 0, ending = 0;
    uint32_t most = 0;
    for (const Row& row : s_rows) {
      game += row.game, reader += row.reader, ending += row.wait;
      most = std::max(most, row.game);
    }
    unsigned sound = 0, waited = 0;
    vita_sound_times(&sound, &waited);
    std::fprintf(stderr, "frames to %u: the game %.2f ms (most %.2f) and %.2f at its end, the reader %.2f ms, the sound %.2f ms (waited for %.2f), %u MB in use\n",
                 unsigned(s_frame), double(game) / 300e3, most / 1e3, double(ending) / 300e3, double(reader) / 300e3, sound / 300e3, waited / 300e3, vita_memory_mb());
    std::fprintf(stderr, "battery %d%%, %s\n", scePowerGetBatteryLifePercent(), scePowerIsBatteryCharging() ? "charging" : scePowerIsPowerOnline() ? "plugged in, not charging" : "not plugged in");
    vita_sound_print_waits(300);
    unsigned dry = 0, dropped = 0, queued = 0;
    if (vita_speakers(&dry, &dropped, &queued) != 0) {
      std::fprintf(stderr, "  speakers: ran dry %u times, dropped %u blocks, %u ms waiting\n", dry, dropped, queued);
    }
    unsigned pieces = 0, bytes = 0;
    vita_capture_stats(&pieces, &bytes);
    std::fprintf(stderr, "  showing pictures took the reader %.2f ms a frame\n", vita_show_time() / 300e3);
    std::fprintf(stderr, "  copied for the reader in the last frame: %u lists, %u bytes\n", pieces, bytes);
  }
}
} // namespace

extern "C" size_t vita_texture_size(uint32_t format, uint32_t width, uint32_t height, uint32_t mips) {
  return gx::texture::texture_source_size(format, width, height, mips);
}

extern "C" int vita_report(char* line, int size) { return report(line, size); } // probe.c asks

extern "C" {
AuroraInfo aurora_initialize(int, char**, const AuroraConfig* config) {
  g_config = *config;
  g_config.userPath = strdup(config->userPath != nullptr ? config->userPath : "ux0:/data/skies-game/");
  g_config.cachePath = strdup("ux0:/data/skies-game/cache/");
  g_config.resourcesPath = strdup("ux0:/data/skies-game/");
  sceKernelChangeThreadCpuAffinityMask(sceKernelGetThreadId(), SCE_KERNEL_CPU_MASK_USER_0);
  sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);
  vita_stream_start(window::wide() ? 960 : 720);
  s_gameThread = sceKernelGetThreadId();
  s_watchThread = sceKernelCreateThread("watch", watch, 64, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, nullptr);
  sceKernelStartThread(s_watchThread, 0, nullptr);
  vita_probe_start();
  vita_screen_watch_start();
  gx::fifo::init();
  s_times = std::fopen("ux0:/data/skies-game/frames.txt", "w");
  return {BACKEND_NULL, g_config.userPath, g_config.cachePath, nullptr, window::get_window_size()};
}
void aurora_shutdown() {
  complete_pending();
  write_rows(s_frame % 300);
  if (s_times != nullptr) {
    std::fclose(s_times);
    s_times = nullptr;
  }
  gx::fifo::shutdown();
}
const AuroraEvent* aurora_update() {
  static const AuroraEvent none{};
  return &none;
}
bool aurora_begin_frame() {
  if (s_pending) {
    s_frameWaiting = true; // opened once the pending frame is finished
  } else {
    gx::fifo::begin_frame();
  }
  s_frameStart = sceKernelGetProcessTimeWide();
  return true;
}
void aurora_end_frame() { end_frame(false, true); }
void aurora_end_frame_present(bool present) { end_frame(false, present); }
void aurora_end_frame_deferred(bool present) { end_frame(true, present); }
void aurora_end_frame_hidden() { end_frame(false, false); }
void aurora_complete_frame() {}
AuroraFrameHook aurora_set_frame_hook(AuroraFrameHook hook) { return std::exchange(s_hook, hook); }
SDL_Window* aurora_get_window() { return nullptr; }
const AuroraStats* aurora_get_stats() {
  static const AuroraStats none{};
  return &none;
}
void aurora_enable_vsync(bool) {}
void aurora_gx_merge_small_draws(bool) {}
void aurora_gx_trace_begin(AuroraTraceMapper, bool, bool) {}
void aurora_gx_trace_take(uint64_t* stream, uint64_t* draws) { *stream = *draws = 0; }
bool aurora_replay_draw_at(float, float) { return false; }
void aurora_replay_end_tick() {}
GXAuroraReadHook GXAuroraSetReadHook(GXAuroraReadHook) { return nullptr; }

// The pad. Cross is A and Circle B, as they confirm and cancel; Select is Z.
BOOL PADInit() { return TRUE; }
BOOL PADReset(u32) { return TRUE; }
BOOL PADRecalibrate(u32) { return TRUE; }
void PADControlMotor(u32, u32) {}
u32 PADRead(PADStatus* status) {
  static const struct { u32 vita; u16 pad; } buttons[] = {
      {SCE_CTRL_CROSS, PAD_BUTTON_A}, {SCE_CTRL_CIRCLE, PAD_BUTTON_B}, {SCE_CTRL_SQUARE, PAD_BUTTON_X},
      {SCE_CTRL_TRIANGLE, PAD_BUTTON_Y}, {SCE_CTRL_START, PAD_BUTTON_START}, {SCE_CTRL_SELECT, PAD_TRIGGER_Z},
      {SCE_CTRL_LTRIGGER, PAD_TRIGGER_L}, {SCE_CTRL_RTRIGGER, PAD_TRIGGER_R}, {SCE_CTRL_LEFT, PAD_BUTTON_LEFT},
      {SCE_CTRL_RIGHT, PAD_BUTTON_RIGHT}, {SCE_CTRL_UP, PAD_BUTTON_UP}, {SCE_CTRL_DOWN, PAD_BUTTON_DOWN}};
  SceCtrlData now{};
  sceCtrlPeekBufferPositive(0, &now, 1);
  std::memset(status, 0, sizeof(*status) * PAD_CHANMAX);
  for (int i = 1; i < PAD_CHANMAX; i++) {
    status[i].err = PAD_ERR_NO_CONTROLLER;
  }
  for (const auto& b : buttons) {
    status[0].button |= (now.buttons & b.vita) != 0 ? b.pad : 0;
  }
  const auto axis = [](int v) { return s8(std::clamp(v - 128, -127, 127)); };
  status[0].stickX = axis(now.lx);
  status[0].stickY = axis(255 - now.ly);
  status[0].substickX = axis(now.rx);
  status[0].substickY = axis(255 - now.ry);
  status[0].triggerLeft = (now.buttons & SCE_CTRL_LTRIGGER) != 0 ? 255 : 0;
  status[0].triggerRight = (now.buttons & SCE_CTRL_RTRIGGER) != 0 ? 255 : 0;
  const auto tilted = [](s8 v) { return v > 40 || v < -40; };
  if (status[0].button != 0 || tilted(status[0].stickX) || tilted(status[0].stickY) || tilted(status[0].substickX) || tilted(status[0].substickY)) {
    s_touched.store(uint32_t(sceKernelGetProcessTimeWide() / 1000000), std::memory_order_relaxed);
  }
  return 0;
}
PADKeyButtonBinding* PADGetKeyButtonBindings(u32, u32* count) {
  *count = 0;
  return nullptr;
}
BOOL PADSetKeyButtonBinding(u32, PADKeyButtonBinding) { return FALSE; }
BOOL PADSetKeyAxisBinding(u32, PADKeyAxisBinding) { return FALSE; }
void PADSetKeyboardActive(u32, BOOL) {}
}
