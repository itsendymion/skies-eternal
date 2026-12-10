/*
 * The sound test (--sound-test NAME[:VARIANT], docs/audio.md): plays one of the
 * game's songs through the game's own load and play path, once the sound manager is
 * up and the title screen has started, so the port's output can be heard, dumped
 * (--dump-audio) and compared with Dolphin's.
 *
 * NAME is a file stem under /sound on the disc:
 *
 * - A MusyX song bank (mXXXX, with mXXXX.info and mXXXX.samp): the game's sound
 *   manager loads it into its track (sound_track_index_from_name maps m02xx to track 2, m03xx to 3,
 *   m04xx to 4) and waits for it (sound_bank_load_and_wait, as the game-over screen loads
 *   m0367), then queues it as background music (music_queue_request(0, track, variant), as
 *   scene scripts do through script_cmd_music_request). The sound manager's per-frame pump
 *   (sound_manager_update, from main_mode_dispatch) starts it with sndSeqPlayEx and restarts it
 *   when it ends. VARIANT (default 0) picks the bank's song: single-song banks have
 *   only 0; battle banks hold their segments as 0..13 (m0462 0..14).
 * - A stream (mNN, with mNN_L.dsp and mNN_R.dsp, DSP-ADPCM): started as the title
 *   screen starts m02 (title_screen_setup: audio_stream_request_mode1 with "/sound/m02s.p16", then
 *   audio_stream_start_by_handle), and kept in the title's stream handle title_stream_handle.
 *
 * The test waits for the title screen to start its music (main mode main_mode at
 * 3 or above, the sound manager's ready flag sound_initialised at 1, and the title's
 * stream handle title_stream_handle set: mode 3 begins with the logos, about 17 s before
 * the title screen) and a few frames more, fades the title's stream out
 * (sound_handle_stop_longest_fade), waits for the fade, then starts the song and the
 * --dump-audio recording together. From then on it holds the title screen: the title
 * times itself from title_stream_start_tick (title_movie_state_restart_music, title_movie_state_run_menu), restarting its stream
 * a second after it stops and leaving for the opening demo after 0x1686B ms (the
 * stream's 92 s), so the test sets that tick to the current one every frame from
 * the fade on. It runs at the VI frame boundary, on the game
 * thread. A bank whose request has not started a sequence 2 seconds later (no such
 * variant, or a load that failed) ends the run with status 2.
 */

#include "platform.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::soundtest"

#define SETTLE_FRAMES 30  /* after the title screen starts */
#define FADE_FRAMES 60    /* the title stream's fade takes 0x20 frames */
#define CHECK_FRAMES 120  /* before checking that a bank's song started */
#define TITLE_MODE 3

extern int32_t sound_initialised; /* 1 once the sound manager is initialised */
extern int32_t main_mode; /* main mode: 3 title, 6 field, 7 battle */
extern uint32_t music_sequence_handle; /* the background music's sequence handle, -1 for none */
extern uint32_t title_stream_handle; /* the title screen's stream handle */
extern uint32_t title_stream_start_tick; /* the tick the title screen times its stream from */
/* The game's tick (OSGetTick in game code, renamed by the prelude): the virtual
 * clock under --fast. aurora's own OSGetTick is the host clock, and under --fast the
 * title compared that against the virtual clock, read the elapsed time as anything,
 * and restarted its stream under the song whenever it came out between 1 and 92 s. */
extern uint32_t skies_os_get_tick(void);

extern void sound_bank_load_and_wait(char *path);
extern int sound_track_index_from_name(int8_t *path);
extern int32_t music_queue_request(int32_t owner, int track, int variant);
extern uint32_t audio_stream_request_mode1(uint32_t mode, uint32_t rate, uint32_t channels, uint32_t arg3, uint32_t arg4,
                            uint32_t arg5, const char *path, uint32_t size);
extern void audio_stream_start_by_handle(uint32_t handle);
extern void sound_handle_stop_longest_fade(uint32_t object);

enum { WAITING, FADING, PLAYING, CHECKED };

static char song[32];
static int variant;
static int stream;
static int state = -1;
static unsigned int since;

int skies_sound_test_configure(const char *argument) {
    const char *colon = strchr(argument, ':');
    size_t length = colon != NULL ? (size_t)(colon - argument) : strlen(argument);
    size_t i;

    if (length < 3 || length >= sizeof(song) - 8 || (argument[0] != 'm' && argument[0] != 'M')) {
        skies_log(SKIES_LOG_ERROR, MODULE, "--sound-test wants a song name such as m0231 or m02, not \"%s\"", argument);
        return 0;
    }
    for (i = 1; i < length; i++) {
        if (argument[i] < '0' || argument[i] > '9') {
            skies_log(SKIES_LOG_ERROR, MODULE, "--sound-test wants a song name such as m0231 or m02, not \"%s\"",
                      argument);
            return 0;
        }
    }
    memcpy(song, argument, length);
    song[0] = 'm';
    song[length] = '\0';
    stream = length == 3;
    if (colon != NULL) {
        char *end;
        long value = strtol(colon + 1, &end, 10);
        if (*end != '\0' || value < 0 || value > 15 || stream) {
            skies_log(SKIES_LOG_ERROR, MODULE, "--sound-test: \"%s\" is not a bank song's variant (0..15)", colon + 1);
            return 0;
        }
        variant = (int)value;
    }
    state = WAITING;
    skies_audio_dump_hold();
    return 1;
}

static void start(unsigned int frame) {
    char path[64];

    if (stream) {
        uint32_t handle;
        snprintf(path, sizeof(path), "/sound/%ss.p16", song);
        handle = audio_stream_request_mode1(1, 0xAC44, 2, 0, 0, 0, path, 0x3C000);
        title_stream_handle = handle;
        if (handle == 0) {
            skies_log(SKIES_LOG_ERROR, MODULE, "the stream %s did not open", song);
            skies_exit(2);
        }
        audio_stream_start_by_handle(handle);
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: playing the stream %s", frame, song);
    } else {
        int track;
        snprintf(path, sizeof(path), "/sound/%s", song);
        track = sound_track_index_from_name((int8_t *)path);
        sound_bank_load_and_wait(path);
        music_queue_request(0, track, variant);
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: playing %s variant %d (track %d)", frame, song, variant, track);
    }
    skies_audio_dump_start();
}

/* SKIES_SOUND_TRACE: logs the main mode and the background music's handle as they
 * change, with or without a test. */
static void trace(unsigned int frame) {
    static int traced = -1;
    static int32_t mode = -1;
    static uint32_t handle = 0;
    if (traced < 0) {
        traced = getenv("SKIES_SOUND_TRACE") != NULL;
    }
    if (traced && (main_mode != mode || music_sequence_handle != handle)) {
        mode = main_mode;
        handle = music_sequence_handle;
        skies_log(SKIES_LOG_INFO, MODULE, "frame %u: mode %d, music handle 0x%08X", frame, mode, handle);
    }
}

void skies_sound_test_poll(unsigned int frame) {
    trace(frame);
    if (state < 0) {
        return;
    }
    if (state != WAITING) {
        title_stream_start_tick = skies_os_get_tick();
    }
    switch (state) {
    case WAITING:
        if (sound_initialised != 1 || main_mode < TITLE_MODE || title_stream_handle == 0) {
            since = frame;
            return;
        }
        if (frame - since < SETTLE_FRAMES) {
            return;
        }
        if (title_stream_handle != 0 && getenv("SKIES_SOUND_TEST_KEEP_TITLE") == NULL) {
            /* The title screen restarts its stream when the handle is no longer
             * playing and its tick is over a second old; zeroing the handle makes it
             * "not playing" at once, so the tick is current from this frame on. */
            title_stream_start_tick = skies_os_get_tick();
            sound_handle_stop_longest_fade(title_stream_handle);
            title_stream_handle = 0;
        }
        state = FADING;
        since = frame;
        return;
    case FADING:
        if (frame - since < FADE_FRAMES) {
            return;
        }
        start(frame);
        state = PLAYING;
        since = frame;
        return;
    case PLAYING:
        if (frame - since < CHECK_FRAMES) {
            return;
        }
        state = CHECKED;
        if (!stream && music_sequence_handle == 0xFFFFFFFFu) {
            skies_log(SKIES_LOG_ERROR, MODULE, "%s variant %d did not start a sequence", song, variant);
            skies_exit(2);
        }
        return;
    default:
        return;
    }
}
