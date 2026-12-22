/* GXLoadTexObj as lib/dolphin/gx/GXTexture.cpp has it, written to the stream in one piece. */
#include "fast_fifo.hpp"
#include <arm_neon.h>
#include <cmath>
#include <cstdlib>
#include "gx.hpp"
#include "__gx.h"

void aurora::gx::fifo::write_slowly(uint64_t big_endian, uint32_t size) { write_data(&big_endian, size); }

// GXParamData, which copies into a display list a word at a time so that a full one keeps what
// single writes would have: the same in one copy when there is room.
extern "C" void vita_param_data(const void* data, u32 size) {
  using namespace aurora::gx::fifo;
  if (detail::sInDisplayList && size <= detail::sDlSize - detail::sDlWritePos) {
    std::memcpy(detail::sDlBuffer + detail::sDlWritePos, data, size);
    detail::sDlWritePos += size;
    return;
  }
  GXParamData(data, size);
}

// Where the next `size` bytes of the FIFO or the display list being recorded go, taken when
// `take`; null when there is no room for them without growing.
extern "C" unsigned char* vita_fifo_room(u32 size, int take) {
  using namespace aurora::gx::fifo;
  const bool list = detail::sInDisplayList;
  auto& at = list ? detail::sDlWritePos : detail::sBufferSize;
  if ((list ? detail::sDlSize : detail::sBufferCapacity) - at < size) {
    return nullptr;
  }
  unsigned char* here = (list ? detail::sDlBuffer : detail::sBufferData) + at;
  if (take) {
    at += size;
  }
  return here;
}

// The last `size` bytes written are not wanted after all.
extern "C" void vita_fifo_back(u32 size) {
  using namespace aurora::gx::fifo;
  (detail::sInDisplayList ? detail::sDlWritePos : detail::sBufferSize) -= size;
}

namespace vita {
Known bp_known[256], xf_known[0x60], cp_known[2];
uint32_t known_epoch = 1;
bool bp_masked;
uint32_t tev_changes, chan_changes;
} // namespace vita

// Whether the combiner still is as the setup `asked` left it (TEV_HELD, src/engine/render/state.c).
// The number of stages is looked at by itself: it waits in genMode for the next primitive.
namespace {
u32 tev_setup, tev_epoch, tev_changes_then;
}
extern "C" void skies_gx_end(void); // src/sdk/gx_draw.c
extern "C" int skies_tev_held(u32 asked, u32 stages) {
  if (asked != tev_setup || tev_epoch != vita::known_epoch || tev_changes_then != vita::tev_changes) {
    return 0;
  }
  skies_gx_end(); // as each of the setup's calls would (src/sdk/bridge_generated.c)
  if ((__gx->genMode >> 10 & 15) != stages - 1) {
    GXSetNumTevStages(u8(stages));
  }
  return 1;
}
extern "C" void skies_tev_done(u32 asked) {
  tev_setup = asked;
  tev_epoch = vita::known_epoch;
  tev_changes_then = vita::tev_changes;
}

// The same for the lighting channels (material_set_lit_channels and material_set_unlit_channels, src/engine/render/material.c).
namespace {
uint64_t chan_setup;
u32 chan_epoch, chan_changes_then;
}
extern "C" int skies_channels_held(uint64_t asked) {
  if (asked != chan_setup || chan_epoch != vita::known_epoch || chan_changes_then != vita::chan_changes) {
    return 0;
  }
  skies_gx_end();
  return 1;
}
extern "C" void skies_channels_done(uint64_t asked) {
  chan_setup = asked;
  chan_epoch = vita::known_epoch;
  chan_changes_then = vita::chan_changes;
}

// Whether the light is in place already: an unlit model's every part loads its two again.
extern "C" int vita_light_held(const GXLightObj* light, u32 id) {
  static struct {
    GXLightObj light;
    u32 epoch;
  } held[8];
  auto& known = held[__builtin_ctz(id | 0x80) & 7];
  if (known.epoch == vita::known_epoch && std::memcmp(&known.light, light, sizeof(*light)) == 0) {
    return 1;
  }
  known.light = *light;
  known.epoch = vita::known_epoch;
  return 0;
}

// The matrices the XF holds, by number: the CPU drawers load the same identity and projection
// before nearly every part. Numbers are multiples of three rows, so no two overlap.
namespace {
struct Matrix {
  uint32_t epoch, count;
  float values[12];
} positions[43], normals[43];

bool matrix_held(Matrix& known, const float* values, u32 count) {
  if (known.epoch == vita::known_epoch && known.count == count && std::memcmp(known.values, values, count * 4) == 0) {
    return true;
  }
  known.epoch = vita::known_epoch;
  known.count = count;
  std::memcpy(known.values, values, count * 4);
  return false;
}

void load_matrix(u32 address, const float* values, u32 count) {
  aurora::gx::fifo::write_u8(0x10);
  aurora::gx::fifo::write_u32(address | (count - 1) << 16);
  for (u32 i = 0; i < count; i++) {
    aurora::gx::fifo::write_f32(values[i]);
  }
}
} // namespace

// The projection and the current position matrix as the drawing core will have them, for the test below:
// each is known while no display list has run since it was set (vita_registers_unknown).
namespace {
uint32_t projection_epoch, current_epoch, current_row;
}
extern "C" void vita_projection_set(void) { projection_epoch = vita::known_epoch; } // gx_adapters.c
extern "C" void vita_current_matrix_set(u32 id) { // src/sdk/gx_draw.c
  current_row = id;
  current_epoch = vita::known_epoch;
}

// Whether a character's strips (src/engine/render/strips_direct.c), their positions the first three
// floats of the records from `low` to `high`, are wholly off screen: the drawing core's own test
// (box_off_screen, scratch/vita-gles/draw.c) on the game core, so that a draw the drawing core would throw
// away is never sent (on the Valuan deck 1,275 of some 1,330 a frame). Its margin is wider than the
// drawing core's, so what it leaves out that core leaves out too; 0 whenever the projection or the
// matrix is not known, or a position is not a number (the drawing core then has no box either).
extern "C" int gxr_cull_off_screen; // scratch/vita-gles/draw.c: 0 with VITA_NO_CULL

namespace {
// Whether a box, under the position matrix `m` (3x4, rows) and the projection the game last set, is wholly
// beyond one side of the view by more than `slack` of w: draw.c's box_off_screen, with its own margin.
// 1: wholly beyond one side of the view; 2: wholly inside; 0: neither. A corner is beyond side k when f = w - q[k] is
// less than -slack * |w|, that is when both (1 + slack) w - q[k] and (1 - slack) w - q[k] are below 0: two planes a side,
// and the most each comes to over the box is at its middle plus its reach along the plane. The planes are kept while the
// projection and the matrix stay.
// With a radius, the box is a point and the radius a sphere's about it.
int box_side(const float lo[3], const float hi[3], const float* m, float slack, float radius = 0.0f) {
  static float key[20];
  static float planes[3][4][4] __attribute__((aligned(16))); // four at a time: x, y, z and the offset
  float now[20];
  std::memcpy(now, m, 48);
  std::memcpy(now + 12, __gx->projMtx, 24);
  now[18] = __gx->projType == GX_PERSPECTIVE ? 1.0f : 0.0f;
  now[19] = slack;
  if (std::memcmp(now, key, sizeof(key)) != 0) {
    const float* pr = __gx->projMtx;
    const bool persp = __gx->projType == GX_PERSPECTIVE;
    std::memcpy(key, now, sizeof(key));
    float proj[4][4] = {}; // stream.c's 4x4 from the six projection values, then draw.c's clip rows
    proj[0][0] = pr[0], proj[1][1] = pr[2], proj[2][2] = pr[4], proj[2][3] = pr[5];
    if (persp) {
      proj[0][2] = pr[1], proj[1][2] = pr[3], proj[3][2] = -1.0f;
    } else {
      proj[0][3] = pr[1], proj[1][3] = pr[3], proj[3][3] = 1.0f;
    }
    float c[4][4], q[4][4];
    for (int j = 0; j < 4; j++) {
      c[0][j] = proj[0][j];
      c[1][j] = -proj[1][j];
      c[2][j] = 2.0f * proj[2][j] + proj[3][j];
      c[3][j] = proj[3][j];
    }
    for (int i = 0; i < 4; i++) {
      for (int j = 0; j < 4; j++) {
        q[i][j] = c[i][0] * m[j] + c[i][1] * m[4 + j] + c[i][2] * m[8 + j] + (j == 3 ? c[i][3] : 0.0f);
      }
    }
    for (int k = 0; k < 12; k++) {
      const float* row = q[k / 4];
      for (int j = 0; j < 4; j++) {
        planes[k / 4][j][k % 4] = (1.0f + ((k & 1) ? -slack : slack)) * q[3][j] - ((k & 2) ? -row[j] : row[j]);
      }
    }
  }
  const float32x4_t half = vdupq_n_f32(0.5f);
  const float32x4_t low = {lo[0], lo[1], lo[2], 0.0f}, high = {hi[0], hi[1], hi[2], 0.0f};
  const float32x4_t middle = vmulq_f32(vaddq_f32(low, high), half), reach = vmulq_f32(vsubq_f32(high, low), half);
  const float32x2_t mxy = vget_low_f32(middle), mz = vget_high_f32(middle), rxy = vget_low_f32(reach), rz = vget_high_f32(reach);
  uint32x4_t out = vdupq_n_u32(0), in = vdupq_n_u32(~0u);
  for (int g = 0; g < 3; g++) {
    const float32x4_t x = vld1q_f32(planes[g][0]), y = vld1q_f32(planes[g][1]), z = vld1q_f32(planes[g][2]);
    const float32x4_t at =
        vmlaq_lane_f32(vmlaq_lane_f32(vmlaq_lane_f32(vld1q_f32(planes[g][3]), x, mxy, 0), y, mxy, 1), z, mz, 0);
    float32x4_t by = vmlaq_lane_f32(vmlaq_lane_f32(vmulq_lane_f32(vabsq_f32(x), rxy, 0), vabsq_f32(y), rxy, 1), vabsq_f32(z), rz, 0);
    if (radius != 0.0f) { // the plane's length times the radius, a thousandth over for the estimate
      const float32x4_t square = vmlaq_f32(vmlaq_f32(vmulq_f32(x, x), y, y), z, z);
      float32x4_t inverse = vrsqrteq_f32(square);
      inverse = vmulq_f32(inverse, vrsqrtsq_f32(vmulq_f32(square, inverse), inverse));
      inverse = vmulq_f32(inverse, vrsqrtsq_f32(vmulq_f32(square, inverse), inverse));
      by = vmlaq_n_f32(by, vmulq_f32(square, inverse), radius * 1.001f);
    }
    const uint32x4_t below = vcltq_f32(vaddq_f32(at, by), vdupq_n_f32(0.0f)); // the most it comes to is below 0
    out = vorrq_u32(out, vandq_u32(below, vrev64q_u32(below)));
    in = vandq_u32(in, vcgeq_f32(vsubq_f32(at, by), vdupq_n_f32(0.0f)));
  }
  const uint32x2_t o = vorr_u32(vget_low_u32(out), vget_high_u32(out)), n = vand_u32(vget_low_u32(in), vget_high_u32(in));
  if ((vget_lane_u32(o, 0) | vget_lane_u32(o, 1)) != 0) {
    return 1;
  }
  return (vget_lane_u32(n, 0) & vget_lane_u32(n, 1)) != 0 ? 2 : 0;
}

const float identity_rows[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

int model_skip_enabled = -1;
extern "C" void skies_model_reach_say(const void* root, u32 depth); // src/engine/render/motion.c
struct Checked { // VITA_MODEL_SKIP=3: the models being drawn, one inside another
  u32 key;
  float root[3], far;
  bool beyond;
  const void* tree;
  float matrix[12], reach;
  const void* motion;
  float frame;
} checked[16];
unsigned long reach_vertices, reach_models, reach_unknown, reach_beyond, reach_wrong;
float reach_most; // of what a model's reach allows, the most any vertex came to
} // namespace
int vita_reach_check, vita_reach_depth;
extern "C" void skies_model_reach_say_motion(const void* motion, float frame);
float vita_reach_frame;
const void *vita_reach_tree, *vita_reach_motion; // src/engine/graphics/actor_draw.c

// Whether the model about to be drawn (key: its data's handle; m: the 3x4 matrix it is drawn under, the view's; reach: as
// far as its motion takes any of it from there, in its own units, below 0 when that isn't known: skies_model_reach,
// src/engine/render/motion.c) is wholly off screen: 2, and actor_draw.c leaves out its motion walk and its drawing.
// 0 when the projection is not known. VITA_MODEL_SKIP=1 animates it still; VITA_MODEL_SKIP=0 turns the skip off;
// VITA_MODEL_SKIP=3 draws every model and looks at every vertex sent for one that is farther than its reach allows.
extern "C" float skies_model_loose; // src/engine/render/motion.c
extern "C" int skies_model_as_measured(void);
bool vita_models_say; // VITA_MODEL_STATS: this frame is in its range (aurora_vita.cpp)
extern "C" int vita_model_begin(u32 key, const float* m, float reach) {
  if (model_skip_enabled < 0) {
    const char* said = getenv("VITA_MODEL_SKIP");
    model_skip_enabled = said == nullptr ? 2 : atoi(said);
    vita_reach_check = model_skip_enabled == 3;
  }
  float scale = 0.0f;
  for (int j = 0; j < 3; j++) {
    const float n = m[j] * m[j] + m[4 + j] * m[4 + j] + m[8 + j] * m[8 + j];
    scale = n > scale ? n : scale;
  }
  scale = std::sqrt(scale);
  const float root[3] = {m[3], m[7], m[11]}, loose = skies_model_loose;
  const float far = reach * scale * (1.05f + loose) + std::sqrt(root[0] * root[0] + root[1] * root[1] + root[2] * root[2]) * loose * 1.05f + 0.1f;
  bool beyond = model_skip_enabled != 0 && gxr_cull_off_screen && reach >= 0.0f && scale < 1e6f && far < 1e9f &&
                      projection_epoch == vita::known_epoch && box_side(root, root, identity_rows, 0.05f, far) == 1;
  if (reach >= 0.0f && (beyond || vita_reach_check) && !skies_model_as_measured()) {
    beyond = false;
    reach = -1.0f;
  }
  if (vita_models_say) {
    fprintf(stderr, "  model %08x at %.1f %.1f %.1f, reach %.2f, loose %.4f, scale %.3f: %s\n", unsigned(key), m[3], m[7], m[11], reach, loose, scale, beyond ? "left out" : "drawn");
  }
  if (vita_reach_check) {
    if (vita_reach_depth < 16) {
      checked[vita_reach_depth] = {unsigned(key), {m[3], m[7], m[11]}, reach < 0.0f ? -1.0f : far, beyond, vita_reach_tree, {}, reach, vita_reach_motion, vita_reach_frame};
      std::memcpy(checked[vita_reach_depth].matrix, m, 48);
    }
    vita_reach_depth++;
    reach_models++, reach_unknown += reach < 0.0f, reach_beyond += beyond;
    if (reach_models % 100000 == 0) {
      fprintf(stderr, "REACH CHECK: %lu models, %lu of no known reach, %lu beyond the view; %lu vertices, %lu wrong, the farthest at %.3f of its reach\n",
              reach_models, reach_unknown, reach_beyond, reach_vertices, reach_wrong, reach_most);
    }
    return 0;
  }
  return beyond ? model_skip_enabled : 0;
}

// The strips (`strips` of them at `stream`, `step` halves a vertex) of the model being drawn, by the records they use.
extern "C" void vita_reach_look(const void* records, u32 record_size, const s16* stream, u32 strips, u32 step) {
  if (vita_reach_depth <= 0 || vita_reach_depth > 16 || checked[vita_reach_depth - 1].far < 0.0f || current_row % 3 != 0 ||
      std::memcmp(positions[current_row / 3].values, identity_rows, sizeof(identity_rows)) != 0) { // not in view space
    return;
  }
  const Checked& model = checked[vita_reach_depth - 1];
  for (u32 s = 0; s < strips; s++) {
    s32 count = *stream < 0 ? -*stream : *stream;
    for (stream++; count > 0; count--, stream += step) {
      const auto* p = reinterpret_cast<const float*>(static_cast<const unsigned char*>(records) + *stream * s32(record_size));
      const float x = p[0] - model.root[0], y = p[1] - model.root[1], z = p[2] - model.root[2];
      const float part = std::sqrt(x * x + y * y + z * z) / model.far;
      reach_vertices++;
      if (part > 1.0f) { // a character whose place is not a number is drawn nowhere
        reach_wrong++;
      }
      if (part > reach_most && part > 1.0f && part > 1.05f * reach_most) {
        const float* m = model.matrix;
        fprintf(stderr, "REACH CHECK: model %08x has a vertex at %.3f of its reach %.2f (%g): record %d, %.2f %.2f %.2f from its root; under %g %g %g  %g %g %g  %g %g %g\n",
                model.key, part, model.far, model.reach, *stream, x, y, z, m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10]);
        skies_model_reach_say_motion(model.motion, model.frame);
        skies_model_reach_say(model.tree, 1);
      }
      reach_most = part > reach_most ? part : reach_most;
    }
  }
}

// 1: wholly off screen; 2: wholly on it, so the reader need not look closer (it goes by the vertices used, where this
// goes by every record from the lowest to the highest); 3: partly on it, as far as those records go; 0: not known.
extern "C" int vita_strips_off_screen(const void* records, u32 record_size, s32 low, s32 high) {
  const u32 row = current_row;
  const bool known = current_epoch == vita::known_epoch && row % 3 == 0 && row / 3 < 43 &&
                     positions[row / 3].epoch == vita::known_epoch && positions[row / 3].count == 12;
  if (!gxr_cull_off_screen || !known) {
    return 0;
  }
  float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
  const auto* at = static_cast<const unsigned char*>(records) + low * s32(record_size);
  { // a record is 24 bytes or more: its first four words at once, the fourth left aside
    float32x4_t least = vdupq_n_f32(1e30f), most = vdupq_n_f32(-1e30f);
    uint32x4_t size = vdupq_n_u32(0);
    for (s32 r = low; r <= high; r++, at += record_size) {
      const float32x4_t p = vreinterpretq_f32_u8(vld1q_u8(at));
      least = vminq_f32(least, p);
      most = vmaxq_f32(most, p);
      size = vmaxq_u32(size, vandq_u32(vreinterpretq_u32_f32(p), vdupq_n_u32(0x7FFFFFFFu)));
    }
    u32 sizes[4];
    vst1q_u32(sizes, size);
    if (sizes[0] >= 0x7F800000u || sizes[1] >= 0x7F800000u || sizes[2] >= 0x7F800000u) {
      return 0;
    }
    float four[4];
    vst1q_f32(four, least);
    std::memcpy(lo, four, 12);
    vst1q_f32(four, most);
    std::memcpy(hi, four, 12);
  }
  const float* m = positions[row / 3].values;
  if (projection_epoch != vita::known_epoch) {
    return 0;
  }
  const int side = box_side(lo, hi, m, 0.021f);
  return side != 0 ? side : 3;
}

// What the registers hold is not known after a display list is begun, ended or called (gx_draw.c).
extern "C" void vita_registers_unknown(void) {
  vita::known_epoch++;
}

extern "C" void GXLoadPosMtxImm(const void* matrix, u32 id) {
  const auto* values = static_cast<const float*>(matrix);
  if (id % 3 != 0 || id > 126) {
    vita::known_epoch++;
  } else if (matrix_held(positions[id / 3], values, 12)) {
    return;
  }
  load_matrix(id * 4, values, 12);
}

extern "C" void GXLoadTexMtxImm(const void* matrix, u32 id, GXTexMtxType type) {
  const auto* values = static_cast<const float*>(matrix);
  const u32 count = type == GX_MTX2x4 ? 8 : 12;
  if (id % 3 != 0 && id != GX_PTIDENTITY && id < GX_PTTEXMTX0) {
    vita::known_epoch++;
  } else if (id < GX_PTTEXMTX0 && matrix_held(positions[id / 3], values, count)) {
    return;
  }
  load_matrix(id >= GX_PTTEXMTX0 ? (id - GX_PTTEXMTX0) * 4 + 0x500 : id * 4, values, count);
}

extern "C" void GXLoadNrmMtxImm(const void* matrix, u32 id) {
  const auto* m = static_cast<const float*>(matrix);
  const float values[9] = {m[0], m[1], m[2], m[4], m[5], m[6], m[8], m[9], m[10]};
  if (id % 3 != 0 || id > 126) {
    vita::known_epoch++;
  } else if (matrix_held(normals[id / 3], values, 9)) {
    return;
  }
  load_matrix(id * 3 + 0x400, values, 9);
}

namespace {
struct Piece {
  u8 bytes[96];
  u32 size = 0;
  __attribute__((always_inline)) void u8_(u32 v) { bytes[size++] = u8(v); }
  __attribute__((always_inline)) void u32_(u32 v) {
    v = __builtin_bswap32(v);
    std::memcpy(bytes + size, &v, 4);
    size += 4;
  }
  __attribute__((always_inline)) void bp(u32 reg, u32 v) {
    u8_(0x61);
    u32_((v & 0xFFFFFF) | reg << 24);
  }
};
} // namespace

extern "C" void GXLoadTexObj(GXTexObj* obj_, GXTexMapID id) {
  auto* obj = reinterpret_cast<GXTexObj_*>(obj_);
  const u32 at = u32(id) < 4 ? u32(id) : u32(id) + 0x1C; // maps 4-7 have their own block of registers
  Piece p;
  p.bp(0x80 + at, obj->mode0);
  p.bp(0x84 + at, obj->mode1);
  p.bp(0x88 + at, obj->image0);
  p.bp(0x8C + at, 0);
  p.bp(0x90 + at, 0);
  p.bp(0x94 + at, obj->image3);
  if ((obj->flags & 2) == 0) {
    p.bp(0x98 + at, u32(obj->tlut) & 0x3FF);
  }
  obj->mode0 = (obj->mode0 & 0xFFFFFF) | (0x80 + at) << 24;
  obj->image0 = (obj->image0 & 0xFFFFFF) | (0x88 + at) << 24;
  __gx->tImage0[id] = obj->image0;
  __gx->tMode0[id] = obj->mode0;
  __gx->dirtyState |= 1;
  __gx->bpSent = 1;
  p.u8_(GX_AURORA);
  p.u8_(u32(GX_AURORA_LOAD_TEXOBJ) >> 8);
  p.u8_(GX_AURORA_LOAD_TEXOBJ);
  p.u8_(id);
  p.u32_(0);
  p.u32_(u32(reinterpret_cast<uintptr_t>(obj->data)));
  p.u32_(obj->width());
  p.u32_(obj->height());
  p.u32_(obj->format());
  p.u32_(u32(obj->tlut));
  p.u8_(obj->has_mips());
  p.u32_(obj->texObjId);
  p.u32_(obj->texDataVersion);
  aurora::gx::fifo::write_data(p.bytes, p.size);
}
