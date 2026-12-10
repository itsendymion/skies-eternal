#include "musyx_sequence_types.h"

typedef struct MidiChannelSetup {
    u8 program;
    u8 volume;
    u8 panning;
    u8 reverb;
    u8 chorus;
} MidiChannelSetup;

typedef struct MidiSetup {
    u16 song_id;
    u16 reserved;
    MidiChannelSetup channel[16];
} MidiSetup;

typedef struct GroupData {
    u32 next_offset;
    u16 id;
    u16 type;
    u32 macro_offset;
    u32 sample_offset;
    u32 curve_offset;
    u32 keymap_offset;
    u32 layer_offset;
    union {
        struct {
            u32 normal_pages;
            u32 drum_pages;
            u32 midi_setup;
        } song;
    } data;
} GroupData;

typedef struct GroupStackEntry {
    GroupData *group;
    void *sample_directory;
    void *project;
} GroupStackEntry;

extern s16 lbl_80347D50;
extern GroupStackEntry lbl_80339F98[];

extern void fn_80285544(void);
extern void fn_8028550C(void);
extern u32 fn_802668E0(Page *normal_pages, Page *drum_pages,
                       MidiSetup *midi_setup, void *song, void *parameters,
                       int studio, int group_id);

u32 fn_8027BDC0(int group_id_wide, int song_id_wide, void *song,
                void *parameters, int no_interrupt_wide, int studio_wide) { u16 group_id = (u16)group_id_wide; u16 song_id = (u16)song_id_wide; u8 no_interrupt = (u8)no_interrupt_wide; u8 studio = (u8)studio_wide; /* skies: narrowed on entry, as on PowerPC */
    int index;
    GroupData *group;
    Page *normal_pages;
    Page *drum_pages;
    MidiSetup *midi_setup;
    void *project;
    u32 sequence_id;

    for (index = 0; index < lbl_80347D50; ++index) {
        if (group_id != lbl_80339F98[index].group->id) {
            continue;
        }

        if (lbl_80339F98[index].group->type == 0) {
            group = lbl_80339F98[index].group;
            project = lbl_80339F98[index].project;
            normal_pages = (Page *)((u8 *)project +
                                    group->data.song.normal_pages);
            drum_pages = (Page *)((u8 *)project +
                                  group->data.song.drum_pages);
            midi_setup = (MidiSetup *)((u8 *)project +
                                       group->data.song.midi_setup);
            while (midi_setup->song_id != 0xFFFF) {
                if (midi_setup->song_id == song_id) {
                    if (no_interrupt) {
                        sequence_id = fn_802668E0(
                            normal_pages, drum_pages, midi_setup, song,
                            parameters, studio, group_id);
                    } else {
                        fn_80285544();
                        sequence_id = fn_802668E0(
                            normal_pages, drum_pages, midi_setup, song,
                            parameters, studio, group_id);
                        fn_8028550C();
                    }
                    return sequence_id;
                }
                ++midi_setup;
            }
            return (u32)-1;
        }
        return (u32)-1;
    }
    return (u32)-1;
}
