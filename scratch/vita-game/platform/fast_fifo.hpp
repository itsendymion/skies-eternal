/*
 * Included ahead of aurora's GX sources (runtime.py): fifo.hpp's writes of one value, which end
 * in a call to write_data each (45,000 a frame), as a check and a store in place.
 */
#pragma once
#define write_u8 write_u8_called
#define write_u16 write_u16_called
#define write_u32 write_u32_called
#define write_u64 write_u64_called
#define write_f32 write_f32_called
#include "gx/fifo.hpp"
#undef write_u8
#undef write_u16
#undef write_u32
#undef write_u64
#undef write_f32

namespace aurora::gx::fifo {
__attribute__((noinline)) void write_slowly(uint64_t big_endian, uint32_t size); // gx_texture_vita.cpp

template <typename T>
__attribute__((always_inline)) inline void write_fast(const T out) {
  if (detail::sInDisplayList) { // most of a busy scene is recorded first; what a full list lacks room for is dropped
    const uint32_t at = detail::sDlWritePos;
    if (detail::sDlSize - at >= sizeof(T)) [[likely]] {
      std::memcpy(detail::sDlBuffer + at, &out, sizeof(T));
      detail::sDlWritePos = at + sizeof(T);
    }
    return;
  }
  const uint32_t at = detail::sBufferSize;
  if (detail::sBufferCapacity - at >= sizeof(T)) [[likely]] {
    std::memcpy(detail::sBufferData + at, &out, sizeof(T));
    detail::sBufferSize = at + sizeof(T);
    return;
  }
  write_slowly(uint64_t(out), sizeof(T));
}
__attribute__((always_inline)) inline void write_u8(const uint8_t val) { write_fast<uint8_t>(val); }
__attribute__((always_inline)) inline void write_u16(const uint16_t val) { write_fast<uint16_t>(__builtin_bswap16(val)); }
__attribute__((always_inline)) inline void write_u32(const uint32_t val) { write_fast<uint32_t>(__builtin_bswap32(val)); }
__attribute__((always_inline)) inline void write_f32(const float val) { write_u32(__builtin_bit_cast(uint32_t, val)); }
inline void write_u64(const uint64_t val) { write_u32(uint32_t(val >> 32)), write_u32(uint32_t(val)); }
} // namespace aurora::gx::fifo

/*
 * A register write that repeats what the register holds is left out: a model's every part sets its
 * lighting, texture coordinates and stages again, and reading them costs the other core as much as
 * writing them does here. Only registers that do nothing but hold a value. After a display list is
 * begun, ended or called (vita_registers_unknown) what they hold is not known.
 */
#include "dolphin/gx/__gx.h"
namespace vita {
struct Known {
  uint32_t value, epoch;
};
extern Known bp_known[256], xf_known[0x60], cp_known[2]; // gx_texture_vita.cpp
extern uint32_t known_epoch;
extern bool bp_masked;
extern uint32_t chan_changes; // counts the writes that change how many lighting channels there are, or one of them
extern uint32_t tev_changes; // counts the writes that change a stage, the alpha test or where depth is tested

__attribute__((always_inline)) inline bool held(Known& known, const uint32_t value) {
  if (known.value == value && known.epoch == known_epoch) {
    return true;
  }
  known.value = value;
  known.epoch = known_epoch;
  return false;
}
inline void write_bp(const uint32_t value) {
  const uint32_t reg = value >> 24;
  if (bp_masked) { // after a write mask the register keeps some of its old bits
    bp_masked = false;
    bp_known[reg].epoch = 0;
    tev_changes++;
  } else if (reg == 0xFE) {
    bp_masked = true;
  } else if ((reg >= 0x28 && reg < 0x30) || (reg >= 0xC0 && reg < 0xE0) || reg == 0x43 || reg == 0xF3 ||
             (reg >= 0xF6 && reg < 0xFE)) { // the last: the swap tables and constants
    if (held(bp_known[reg], value)) {
      return;
    }
    tev_changes++;
  } else if ((reg == 0 || (reg >= 0x30 && reg < 0x40) || reg == 0x41) && held(bp_known[reg], value)) {
    return;
  }
  aurora::gx::fifo::write_u8(0x61);
  aurora::gx::fifo::write_u32(value);
}
inline void write_xf(const uint32_t reg, const uint32_t value) {
  if (((reg >= 8 && reg < 0x12) || reg == 0x18 || reg == 0x19 || (reg >= 0x3F && reg < 0x58)) &&
      held(xf_known[reg], value)) {
    return;
  }
  chan_changes += reg == 9 || (reg >= 0xE && reg < 0x12);
  aurora::gx::fifo::write_u8(0x10);
  aurora::gx::fifo::write_u32(0x1000 + reg);
  aurora::gx::fifo::write_u32(value);
}
inline void write_cp(const uint32_t reg, const uint32_t value) {
  if ((reg == 0x30 || reg == 0x40) && held(cp_known[reg == 0x40], value)) {
    return;
  }
  aurora::gx::fifo::write_u8(0x08);
  aurora::gx::fifo::write_u8(uint8_t(reg));
  aurora::gx::fifo::write_u32(value);
}
template <int command>
constexpr void only_cp() {
  static_assert(command == 8);
}
} // namespace vita
#undef GX_WRITE_XF_REG
#undef GX_WRITE_RAS_REG
#undef GX_WRITE_CP_REG
#undef GX_WRITE_SOME_REG4
#define GX_WRITE_XF_REG(addr, value) vita::write_xf(uint32_t(addr), uint32_t(value))
#define GX_WRITE_RAS_REG(value) vita::write_bp(uint32_t(value))
#define GX_WRITE_CP_REG(addr, value) vita::write_cp(uint32_t(addr), uint32_t(value))
#define GX_WRITE_SOME_REG4(a, b, c, addr) (vita::only_cp<a>(), vita::write_cp(uint32_t(b), uint32_t(c)))
