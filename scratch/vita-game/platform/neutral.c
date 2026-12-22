/* What runtime.py's LEFT_OUT would define, with each feature off: the answers its own source gives
 * when its option is not on the command line. Declared without parameters on purpose. */
#pragma clang diagnostic ignored "-Wdeprecated-non-prototype"
#pragma clang diagnostic ignored "-Wstrict-prototypes"
#include <stddef.h>
#define NOTHING(name) void name() {}
#define ZERO(name) int name() { return 0; }

NOTHING(skies_audio_dump_hold) NOTHING(skies_audio_dump_start) NOTHING(skies_audio_dump_tick)
NOTHING(skies_audio_output_speed)
ZERO(skies_audio_dump_finished) ZERO(skies_audio_dump_configure)
ZERO(skies_battle_speed_set)
NOTHING(skies_bloom_note_blend) ZERO(skies_bloom_configure) ZERO(skies_bump_map_configure)
NOTHING(skies_capture_finish) NOTHING(skies_capture_frame) NOTHING(skies_capture_picture) NOTHING(skies_capture_request)
ZERO(skies_capture_configure)
NOTHING(skies_cel_shade_draw) ZERO(skies_cel_shade_outlines) ZERO(skies_cel_shade_perspective) ZERO(skies_cel_shade_configure)


NOTHING(skies_dialogue_log_begin) NOTHING(skies_dialogue_log_clear) NOTHING(skies_dialogue_log_draw)
NOTHING(skies_dialogue_log_end) NOTHING(skies_dialogue_log_restore) NOTHING(skies_dialogue_log_speaker)
NOTHING(skies_dialogue_log_stamp) NOTHING(skies_dialogue_log_text) NOTHING(skies_dialogue_log_enable)
NOTHING(skies_dialogue_log_prepare) ZERO(skies_dialogue_log_enabled) ZERO(skies_dialogue_log_pad)
NOTHING(skies_fast_forward_draw) NOTHING(skies_fast_forward_frame) ZERO(skies_fast_forward_set)
NOTHING(skies_frame_rate_before_picture) NOTHING(skies_frame_rate_fast_forward) NOTHING(skies_frame_rate_hidden_frame)
NOTHING(skies_frame_rate_list_begin) NOTHING(skies_frame_rate_note_free) NOTHING(skies_frame_rate_picture)
NOTHING(skies_frame_rate_tick_begin) NOTHING(skies_frame_rate_tick_end) NOTHING(skies_frame_rate_view)
NOTHING(skies_frame_rate_fit_display)
ZERO(skies_frame_rate_copied) ZERO(skies_frame_rate_fixed) ZERO(skies_frame_rate_frees_unchanged)
ZERO(skies_frame_rate_pictures) ZERO(skies_frame_rate_tick_close) ZERO(skies_frame_rate_configure)
void *skies_frame_rate_task() { return NULL; }
void *skies_frame_rate_list_call() { return NULL; }
float skies_frame_rate_lead() { return -1.0f; }
NOTHING(skies_god_rays_light_transformed) ZERO(skies_god_rays_configure)
ZERO(skies_gx_copy_short)
NOTHING(skies_launcher_imgui_init) ZERO(skies_launcher_run) ZERO(skies_launcher_wanted)
NOTHING(skies_live_battle_draw) ZERO(skies_painterly_configure) ZERO(skies_psx_configure)
NOTHING(skies_real_clouds_begin) NOTHING(skies_real_clouds_blend_mode) NOTHING(skies_real_clouds_sky_model)
ZERO(skies_real_clouds_enabled) ZERO(skies_real_clouds_configure)
NOTHING(skies_shader_notice_draw)
NOTHING(skies_spell_skip_draw) NOTHING(skies_spell_skip_pad) NOTHING(skies_spell_skip_enable)
int skies_texture_mips_enabled = 1;
ZERO(skies_texture_key) ZERO(skies_texture_pack_image) ZERO(skies_texture_pack_prefetch) ZERO(skies_texture_pack_load) ZERO(skies_dreamcast_textures_load) ZERO(skies_import_dreamcast_textures)
ZERO(skies_texture_replacement_loaded)
NOTHING(skies_trace_2d_open)
