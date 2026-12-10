/*
 * Texture copies into a destination larger than what they copy (GXCopyTex).
 *
 * On the console GXCopyTex writes the source rectangle's pixels one to one from the
 * texture's first texel; GXSetTexCopyDst's width and height only give the texture's
 * row stride and size (without the mipmap box filter they are the source's own), and
 * the source is cut at the EFB's edge. A game can therefore copy the 640x480 frame
 * into a 1024x512 texture and draw it with texture coordinates up to 0.625 and 0.9375:
 * capture_copy_frame captures the frame so for the battle-intro swirl (screen_transition_swirl). Aurora
 * instead scales the source rectangle, clamped to the EFB, over the whole destination
 * (lib/dolphin/gx/GXFrameBuffer.cpp copy_tex), so those coordinates sampled the
 * frame's top-left 400x450 pixels, magnified.
 *
 * For such a copy the adapter keeps aurora's copy (and its clear), then rebuilds the
 * destination as the console has it: it snapshots the EFB before the copy
 * (aurora::gfx::resolve_pass), draws the copied rectangle one to one into the top-left
 * corner of an offscreen target of the destination's size (create_pass and a custom
 * draw), and copies that target into the destination with GXCopyTex, which converts
 * it to the destination's format. The rest of the texture is what its memory holds, as
 * on the console: the target is first filled with the destination's own texels
 * (decoded from RAM in the copy's format), and the copy drawn over its corner. The
 * world map's option panel (worldmap_ship_menu_draw) draws its parchment from the right of the
 * 1024x512 RGB5A3 atlas whose left the capture fills; filled with black, it drew black.
 */

#include <aurora/gfx.h>
#include <aurora/gfx.hpp>
#include <dolphin/gx/GXAurora.h>
#include <dolphin/gx/GXFrameBuffer.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
#include <vector>

#include "../../extern/aurora/lib/dolphin/vi/vi_internal.hpp"
#include "../../extern/aurora/lib/gfx/texture.hpp"
#include "../../extern/aurora/lib/gx/gx.hpp"

extern "C" {
#include "platform.h"
void skies_gx_end(void); /* src/sdk/gx_draw.c */
}

#define MODULE "skies::gx"

namespace {

struct CopyState {
    u16 left = 0, top = 0, width = 640, height = 480;
    u16 dst_width = 640, dst_height = 480;
    GXTexFmt format = GX_TF_RGBA8;
    GXBool mipmap = GX_FALSE;
};

CopyState state;

/* The draw's payload: the snapshot's slot, and the part of it to draw. */
struct Blit {
    uint32_t slot;
    aurora::gfx::Range uniforms;
    float width, height; /* the area drawn, in target pixels, from the top-left corner */
};

constexpr uint32_t Slots = 8;
std::mutex slot_mutex;
/* The destination's RAM texels as a texture, kept while they are unchanged. */
struct Backdrop {
    const void *dest = nullptr;
    uint32_t width = 0, height = 0, format = 0;
    uint64_t hash = 0;
    aurora::gfx::TextureHandle handle;
};
Backdrop backdrop;
wgpu::TextureView slot_views[Slots];
uint32_t next_slot;

struct Pipeline {
    aurora::gfx::RenderTargetLayout layout;
    wgpu::RenderPipeline pipeline;
};

/* Render worker only. */
std::vector<Pipeline> pipelines;
wgpu::BindGroupLayout bind_layout;
wgpu::Sampler sampler;
wgpu::ShaderModule module;
aurora::gfx::DrawTypeId draw_type;

const char *const Shader = R"(
struct Rect { uv: vec4f, opaque: vec4f };
@group(0) @binding(0) var samp: sampler;
@group(0) @binding(1) var tex: texture_2d<f32>;
@group(0) @binding(2) var<uniform> rect: Rect;

struct Out {
    @builtin(position) pos: vec4f,
    @location(0) uv: vec2f,
};

@vertex
fn vs(@builtin(vertex_index) index: u32) -> Out {
    var corners = array<vec2f, 4>(vec2f(0.0, 0.0), vec2f(1.0, 0.0), vec2f(0.0, 1.0), vec2f(1.0, 1.0));
    let t = corners[index];
    var out: Out;
    out.pos = vec4f(t.x * 2.0 - 1.0, 1.0 - t.y * 2.0, 0.0, 1.0);
    out.uv = mix(rect.uv.xy, rect.uv.zw, t);
    return out;
}

@fragment
fn fs(in: Out) -> @location(0) vec4f {
    let color = textureSampleLevel(tex, samp, in.uv, 0.0);
    return vec4f(color.rgb, select(color.a, 1.0, rect.opaque.x > 0.5));
}
)";

bool same_layout(const aurora::gfx::RenderTargetLayout &a, const aurora::gfx::RenderTargetLayout &b) {
    if (a.colorAttachmentCount != b.colorAttachmentCount || a.depthStencilFormat != b.depthStencilFormat ||
        a.sampleCount != b.sampleCount) {
        return false;
    }
    for (uint32_t i = 0; i < a.colorAttachmentCount; i++) {
        if (a.colorAttachments[i].format != b.colorAttachments[i].format) {
            return false;
        }
    }
    return true;
}

const wgpu::RenderPipeline &pipeline_for(const wgpu::Device &device, const aurora::gfx::RenderTargetLayout &layout) {
    for (const auto &entry : pipelines) {
        if (same_layout(entry.layout, layout)) {
            return entry.pipeline;
        }
    }
    if (!module) {
        wgpu::ShaderSourceWGSL source;
        source.code = Shader;
        const wgpu::ShaderModuleDescriptor descriptor{.nextInChain = &source, .label = "skies copy pad"};
        module = device.CreateShaderModule(&descriptor);

        const wgpu::BindGroupLayoutEntry entries[] = {
            {.binding = 0, .visibility = wgpu::ShaderStage::Fragment,
             .sampler = {.type = wgpu::SamplerBindingType::Filtering}},
            {.binding = 1, .visibility = wgpu::ShaderStage::Fragment,
             .texture = {.sampleType = wgpu::TextureSampleType::Float,
                         .viewDimension = wgpu::TextureViewDimension::e2D}},
            {.binding = 2, .visibility = wgpu::ShaderStage::Vertex | wgpu::ShaderStage::Fragment,
             .buffer = {.type = wgpu::BufferBindingType::Uniform, .minBindingSize = 32}},
        };
        const wgpu::BindGroupLayoutDescriptor layout_descriptor{
            .label = "skies copy pad", .entryCount = 3, .entries = entries};
        bind_layout = device.CreateBindGroupLayout(&layout_descriptor);

        const wgpu::SamplerDescriptor sampler_descriptor{
            .label = "skies copy pad",
            .addressModeU = wgpu::AddressMode::ClampToEdge,
            .addressModeV = wgpu::AddressMode::ClampToEdge,
            .magFilter = wgpu::FilterMode::Linear,
            .minFilter = wgpu::FilterMode::Linear,
        };
        sampler = device.CreateSampler(&sampler_descriptor);
    }

    const wgpu::PipelineLayoutDescriptor pipeline_layout_descriptor{
        .label = "skies copy pad", .bindGroupLayoutCount = 1, .bindGroupLayouts = &bind_layout};
    const wgpu::PipelineLayout pipeline_layout = device.CreatePipelineLayout(&pipeline_layout_descriptor);

    wgpu::ColorTargetState targets[aurora::gfx::MaxColorAttachments];
    for (uint32_t i = 0; i < layout.colorAttachmentCount; i++) {
        targets[i].format = layout.colorAttachments[i].format;
        /* Only the scene colour is drawn; any other attachment is left alone. */
        targets[i].writeMask = i == aurora::gfx::SceneColorAttachmentIndex ? wgpu::ColorWriteMask::All
                                                                           : wgpu::ColorWriteMask::None;
    }
    const wgpu::FragmentState fragment{
        .module = module, .entryPoint = "fs", .targetCount = layout.colorAttachmentCount, .targets = targets};
    wgpu::DepthStencilState depth{
        .format = layout.depthStencilFormat,
        .depthWriteEnabled = wgpu::OptionalBool::False,
        .depthCompare = wgpu::CompareFunction::Always,
    };
    const wgpu::RenderPipelineDescriptor descriptor{
        .label = "skies copy pad",
        .layout = pipeline_layout,
        .vertex = {.module = module, .entryPoint = "vs"},
        .primitive = {.topology = wgpu::PrimitiveTopology::TriangleStrip},
        .depthStencil = layout.depthStencilFormat != wgpu::TextureFormat::Undefined ? &depth : nullptr,
        .multisample = {.count = layout.sampleCount},
        .fragment = &fragment,
    };
    pipelines.push_back({layout, device.CreateRenderPipeline(&descriptor)});
    return pipelines.back().pipeline;
}

void draw(const aurora::gfx::DrawContext &ctx, const wgpu::RenderPassEncoder &pass, const void *payload, size_t,
          void *) {
    Blit blit;
    memcpy(&blit, payload, sizeof(blit));
    wgpu::TextureView view;
    {
        std::lock_guard lock(slot_mutex);
        view = std::move(slot_views[blit.slot]);
        slot_views[blit.slot] = nullptr;
    }
    if (!view) {
        return;
    }
    const wgpu::RenderPipeline &pipeline = pipeline_for(ctx.device, ctx.layout);
    const wgpu::BindGroupEntry entries[] = {
        {.binding = 0, .sampler = sampler},
        {.binding = 1, .textureView = view},
        {.binding = 2, .buffer = ctx.uniformBuffer, .offset = blit.uniforms.offset, .size = 32},
    };
    const wgpu::BindGroupDescriptor descriptor{
        .label = "skies copy pad", .layout = bind_layout, .entryCount = 3, .entries = entries};
    const wgpu::BindGroup group = ctx.device.CreateBindGroup(&descriptor);
    pass.SetPipeline(pipeline);
    pass.SetBindGroup(0, group);
    pass.SetViewport(0.0f, 0.0f, blit.width, blit.height, 0.0f, 1.0f);
    pass.Draw(4);
}

/* The destination's texels as they are in RAM, past the signature the adapter writes
 * over its first 8 bytes (src/sdk/gx_objects.c); null for a copy format that is not
 * also a texture format. */
wgpu::TextureView backdrop_view(const void *dest) {
    if (state.format >= 0x10) {
        return nullptr;
    }
    const uint32_t size = GXGetTexBufferSize(state.dst_width, state.dst_height, state.format, GX_FALSE, 0);
    if (size <= 8) {
        return nullptr;
    }
    const uint8_t *bytes = static_cast<const uint8_t *>(dest);
    uint64_t hash = 0xCBF29CE484222325ull;
    for (uint32_t i = 8; i < size; i++) {
        hash = (hash ^ bytes[i]) * 0x100000001B3ull;
    }
    if (!backdrop.handle || backdrop.dest != dest || backdrop.width != state.dst_width ||
        backdrop.height != state.dst_height || backdrop.format != uint32_t(state.format) || backdrop.hash != hash) {
        backdrop.dest = dest;
        backdrop.width = state.dst_width;
        backdrop.height = state.dst_height;
        backdrop.format = uint32_t(state.format);
        backdrop.hash = hash;
        backdrop.handle = aurora::gfx::new_static_texture_2d(state.dst_width, state.dst_height, 1, state.format,
                                                             {bytes, size}, false, "skies copy backdrop");
    }
    return backdrop.handle ? backdrop.handle->sampleTextureView : nullptr;
}

/* The copy's size in destination texels: the source cut at the EFB's edge. */
void copied_size(uint32_t fb_width, uint32_t fb_height, uint32_t *width, uint32_t *height) {
    const uint32_t right = std::min<uint32_t>(uint32_t(state.left) + state.width, fb_width);
    const uint32_t bottom = std::min<uint32_t>(uint32_t(state.top) + state.height, fb_height);
    *width = right > state.left ? right - state.left : 0;
    *height = bottom > state.top ? bottom - state.top : 0;
}

} // namespace

/* GXSetTexCopySrc */
extern "C" void fn_8024E938(int left, int top, int width, int height) {
    skies_gx_end(); /* src/sdk/gx_draw.c */
    state.left = u16(left);
    state.top = u16(top);
    state.width = u16(width);
    state.height = u16(height);
    GXSetTexCopySrc(state.left, state.top, state.width, state.height);
}

/* GXSetTexCopyDst */
extern "C" void fn_8024EA04(int width, int height, GXTexFmt format, int mipmap) {
    skies_gx_end(); /* src/sdk/gx_draw.c */
    state.dst_width = u16(width);
    state.dst_height = u16(height);
    state.format = format;
    state.mipmap = GXBool(mipmap);
    GXSetTexCopyDst(state.dst_width, state.dst_height, state.format, state.mipmap);
}

/* GXCopyTex for the adapter in gx_objects.c: copies as the console does when the
 * copied pixels do not fill the destination; otherwise returns 0 and leaves the copy
 * to aurora. It draws through the renderer directly, outside the GX stream, so under
 * --fps the tick it copies in is shown as it is, not replayed (aurora_replay_skip_tick). */
extern "C" int skies_gx_copy_short(void *dest, GXBool clear) {
    const auto [fb_width, fb_height] = aurora::vi::configured_fb_size();
    uint32_t width, height;
    copied_size(fb_width, fb_height, &width, &height);
    /* A colour copy of the whole frame: --cel-shade inks the 3D scene first. */
    if ((state.format & 0x10) == 0 && width * 10 >= fb_width * 9 && height * 10 >= fb_height * 9) {
        skies_cel_shade_before_copy();
    }
    /* Depth copies (GX_TF_Z*, GX_CTF_Z*) and mipmap copies keep aurora's behaviour. */
    if (state.mipmap || (state.format & 0x10) != 0 || width == 0 || height == 0 ||
        (width >= state.dst_width && height >= state.dst_height) || aurora::gfx::is_offscreen()) {
        return 0;
    }

    /* The snapshot, the offscreen pass and its draws are made here, outside the GX
     * stream: under --fps a replay of this tick would decode the copies and the pass's
     * end without them, so the tick is shown as it is. */
    aurora_replay_skip_tick();
    aurora::gfx::ResolvedTargets snapshot;
    if (!aurora::gfx::resolve_pass({.color = true}, snapshot) || !snapshot.color) {
        skies_log(SKIES_LOG_ERROR, MODULE, "GXCopyTex(%p): could not snapshot the EFB", dest);
        return 0;
    }
    GXCopyTex(dest, clear); /* aurora's copy, for its clear and its texture */

    if (draw_type == aurora::gfx::InvalidDrawType) {
        draw_type = aurora::gfx::register_draw_type({.label = "skies copy pad", .draw = draw});
    }
    const float scale_x = float(snapshot.width) / float(fb_width);
    const float scale_y = float(snapshot.height) / float(fb_height);
    const uint32_t target_width = std::max<uint32_t>(uint32_t(std::lround(state.dst_width * scale_x)), 1);
    const uint32_t target_height = std::max<uint32_t>(uint32_t(std::lround(state.dst_height * scale_y)), 1);
    /* The copied rectangle, and whether its alpha is opaque: a copy from an EFB without
     * alpha (RGB8, as the game sets it) gives every copied texel full alpha. */
    const auto &gx_state = aurora::gx::g_gxState;
    const float rect[8] = {
        float(state.left) / float(fb_width),
        float(state.top) / float(fb_height),
        float(state.left + width) / float(fb_width),
        float(state.top + height) / float(fb_height),
        aurora::gx::efb_has_alpha(gx_state.pixelFmt) ? 0.0f : 1.0f, 0.0f, 0.0f, 0.0f,
    };
    Blit blit{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(rect), sizeof(rect)),
        .width = float(width) * scale_x,
        .height = float(height) * scale_y,
    };

    /* The rest of the destination keeps the alpha its texels have in RAM. */
    static const float whole[8] = {0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    Blit back{
        .uniforms = aurora::gfx::push_uniform(reinterpret_cast<const uint8_t *>(whole), sizeof(whole)),
        .width = float(target_width),
        .height = float(target_height),
    };
    wgpu::TextureView back_view = backdrop_view(dest);
    {
        std::lock_guard lock(slot_mutex);
        back.slot = next_slot++ % Slots;
        slot_views[back.slot] = back_view;
        blit.slot = next_slot++ % Slots;
        slot_views[blit.slot] = snapshot.color;
    }

    if (!aurora::gfx::create_pass(target_width, target_height)) {
        return 1;
    }
    if (back_view) {
        aurora::gfx::push_custom_draw(draw_type, &back, sizeof(back));
    }
    aurora::gfx::push_custom_draw(draw_type, &blit, sizeof(blit));
    /* In the offscreen pass GX's logical size is the target's own. */
    GXSetTexCopySrc(0, 0, u16(target_width), u16(target_height));
    GXSetTexCopyDst(u16(target_width), u16(target_height), state.format, GX_FALSE);
    /* Copied as from an EFB with alpha, so the target's alpha reaches the destination;
     * with the game's RGB8 format aurora's copy made every texel opaque, and the save
     * menu's portrait frames (white with a transparent centre in the atlas) covered the
     * faces with white. */
    const GXPixelFmt pixel_format = gx_state.pixelFmt;
    const GXZFmt16 z_format = gx_state.zFmt;
    GXSetPixelFmt(GX_PF_RGBA6_Z24, z_format);
    GXCopyTex(dest, GX_FALSE);
    GXSetPixelFmt(pixel_format, z_format);
    GXRestoreFrameBuffer();
    GXSetTexCopySrc(state.left, state.top, state.width, state.height);
    GXSetTexCopyDst(state.dst_width, state.dst_height, state.format, state.mipmap);
    return 1;
}
