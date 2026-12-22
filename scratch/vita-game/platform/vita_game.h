#ifndef VITA_GAME_H
#define VITA_GAME_H
#include <stddef.h>
#include <stdint.h>
/* stream_vita.c: the commands of the GX stream, read as far as they go or to a draw-done (*done). */
void vita_stream_start(int width); /* of the picture; its height is the screen's 544 */
size_t vita_stream(const uint8_t *data, size_t size, int *done);
/* sound_thread.c */
int vita_on_sound_thread(void);
void vita_sound_post(void (*handler)(void *), void *context);
void vita_sound_join(void);
void vita_sound_ticks(void (*callback)(void), int count);
void vita_sound_times(unsigned *ticks, unsigned *waits); /* microseconds since the last call */
void vita_sound_state(int state[5]); /* sound_thread.c */
void vita_capture(void); /* barrier.c */
void vita_capture_end(void);
void vita_capture_stats(unsigned *pieces, unsigned *bytes);
const void *vita_captured(const void *base);
size_t vita_texture_size(uint32_t format, uint32_t width, uint32_t height, uint32_t mips); /* aurora_vita.cpp */
unsigned vita_show_time(void); /* stream_vita.c: microseconds in showing pictures since the last call */
void vita_hash_frame(unsigned frame); /* stream_vita.c */
int vita_speakers(unsigned *ran_dry, unsigned *drops, unsigned *ms); /* audio_vita.c */
void vita_probe_start(void); /* probe.c */
void vita_screen_watch_start(void); /* screen_watch.c */
void vita_sound_print_waits(unsigned frames); /* those of each MusyX call, over as many frames */
void skies_interrupt_run_posted(void); /* src/host/interrupts.c: the posted handlers, now */
extern unsigned vita_idle_limit; /* main_vita.c: seconds without a press after which the screen may go off; 0: never */
#endif
