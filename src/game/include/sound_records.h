/*
 * The sound manager's records (engine/sound), at their retail layouts: the disc
 * stream pool and its streams, the sound effect playback slots, the track table and
 * the music requests. Retail-layout globals in .bss; the four sound units read and
 * write them by field.
 *
 * - audio_stream_requests: the two stream requests (handles 0x10 and 0x11), each a pair
 *   of channels: the file's name and where its sound data starts.
 * - audio_stream_pool: four 0x80-byte streams, used in stereo pairs (the two halves
 *   of a pair point at each other), then the pool's round-robin cursor and its nested
 *   interrupt lock (the saved interrupt state and the depth). A stream's partner and
 *   owner words and its buffer are guest addresses (decision 0008).
 * - sound_effect_slots: the six playback slots of the sound effects' MusyX sequences.
 * - sound_tracks: the track table, the sound banks MusyX plays from.
 * - music_request_current, music_request_pending, music_request_set_aside: a music
 *   request is a list of up to sixteen (track, variant) pairs and a position in it.
 */
#ifndef SKIES_SOUND_RECORDS_H
#define SKIES_SOUND_RECORDS_H

#include "guest.h"

/* One channel of a stream request: the file it plays and where in it. */
typedef struct AudioStreamChannel {
    GuestPtr file_name;              /* the /sound file's path */
    signed short field_04;
    unsigned char pad_06[2];
    unsigned int data_offset;        /* where the sound data starts: past the 0x60-byte header */
    unsigned int data_length;        /* its length, from the file's header */
    unsigned char data_10[0x20];     /* copied from the file's header */
} AudioStreamChannel;

typedef struct AudioStreamRequest {
    AudioStreamChannel channels[2];
} AudioStreamRequest;

/* A disc stream: one channel of a stereo stream read from /sound. */
typedef struct AudioStream {
    unsigned char state;             /* 0 free; 2 once audio_stream_configure_slot starts it */
    unsigned char pad_01[3];
    unsigned int id;                 /* the id audio_stream_claim_slot gave it */
    GuestPtr right_stream;           /* on a pair's left stream: the right one */
    GuestPtr left_stream;            /* on a pair's right stream: the left one */
    GuestPtr channel;                /* the request channel it plays (AudioStreamChannel) */
    unsigned char volume;            /* sndStreamMixParameterEx's volume */
    unsigned char pan;               /* and pan: 0 the left stream, 0x7F the right */
    unsigned char pad_16[2];
    unsigned char file_info[0x3C];   /* its DVD file-info block */
    unsigned int musyx_handle;       /* its MusyX stream handle */
    unsigned char pad_58[8];
    GuestPtr buffer;
    unsigned int buffer_size;        /* the buffer's size in bytes */
    unsigned int buffer_samples;     /* the buffer's length in samples */
    unsigned char pad_6C[4];
    signed int playing;
    signed int stopped;
    signed int read_pending;         /* a disc read is in flight */
    signed int release_pending;      /* stopped while a read was in flight: release when it ends */
} AudioStream;

typedef struct AudioStreamPool {
    AudioStream streams[4];
    unsigned int next;               /* the next id audio_stream_claim_slot gives */
    unsigned int saved_interrupts;   /* the interrupt state the outermost lock saved */
    unsigned int lock_depth;
} AudioStreamPool;

/* A sound effect playback slot: the handle of its MusyX sequence. */
typedef struct SoundEffectSlot {
    unsigned int sequence;           /* the MusyX sequence handle playing in it */
    signed int track;                /* the track (sound_tracks index) it plays from */
    signed int age;
    signed int state;
    unsigned char volume;
    unsigned char pad_11[3];
} SoundEffectSlot;

/* A track: a sound bank file and the song MusyX plays from it. */
typedef struct SoundTrack {
    GuestPtr table;
    GuestPtr samples;
    unsigned int group;
    unsigned int song;
    signed int state;
    char name[0x20];
    signed int kind;
    unsigned char level;             /* its volume level, 0..0x7F */
    unsigned char pad_39[3];
} SoundTrack;

typedef struct MusicRequestEntry {
    signed char track;
    signed char variant;
} MusicRequestEntry;

/* A music request: up to sixteen (track, variant) pairs, played in turn. */
typedef struct MusicRequest {
    signed int position;
    signed int count;
    MusicRequestEntry entries[16];
} MusicRequest;

_Static_assert(sizeof(AudioStreamRequest) == 0x60, "a stream request keeps its retail 0x60 bytes");
_Static_assert(sizeof(AudioStream) == 0x80, "a stream keeps its retail 0x80 bytes");
_Static_assert(sizeof(AudioStreamPool) == 0x20C, "the stream pool keeps its retail 0x20C bytes");
_Static_assert(sizeof(SoundEffectSlot) == 0x14, "a playback slot keeps its retail 0x14 bytes");
_Static_assert(sizeof(SoundTrack) == 0x3C, "a track keeps its retail 0x3C bytes");
_Static_assert(sizeof(MusicRequest) == 0x28, "a music request keeps its retail 0x28 bytes");

#endif
