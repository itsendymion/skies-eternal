#include "musyx_sequence_types.h"

extern SequenceInstance *lbl_80347C70;

SequenceEvent *fn_802689EC(int trackId_wide)
{ u8 trackId = (u8)trackId_wide; /* skies: narrowed on entry, as on PowerPC */
    Track *track;
    CurrentPattern *pattern;
    SequenceEvent *event;
    u32 patternTime;
    u32 pitchTime;
    u32 modulationTime;

    track = &lbl_80347C70->tracks[trackId];
    pattern = &lbl_80347C70->patterns[trackId];

    if (track->address != 0) {
        event = &lbl_80347C70->events[trackId];
        event->trackId = trackId;
        event->info.pattern.base = pattern;

        if (pattern->address == 0) {
        null_pattern_address:
            if (track->address->pattern == 0xFFFF) {
                track->address = 0;
                return 0;
            }

            if (track->address->pattern == 0xFFFE) {
                if (lbl_80347C70->trackSectionTable == 0) {
                    if (lbl_80347C70->sections[0].loopDisabled) {
                        track->address = 0;
                        return 0;
                    }
                } else if (lbl_80347C70
                               ->sections[lbl_80347C70->trackSectionTable[trackId]]
                               .loopDisabled) {
                    track->address = 0;
                    return 0;
                }

                event->type = 3;
                event->time = track->address->time;
                track->address =
                    &track->base[*((u16 *)&track->address->transpose)];
                return event;
            }

            event->type = 4;
            event->time = track->address->time;
            event->info.trackAddress = track->address;
            ++track->address;
            return event;
        }

        pitchTime = pattern->pitchBend.nextTime;
        modulationTime = pattern->modulation.nextTime;

    loop:
        patternTime = pattern->address->time + pattern->lengthTime;
        if (patternTime >= pitchTime) {
            goto use_pitch_time;
        }
        if (patternTime >= modulationTime) {
            goto use_modulation_time;
        }
        if (pattern->address->key == 0xFF &&
            pattern->address->velocity == 0xFF) {
            pattern->address = 0;
            goto null_pattern_address;
        }

        event->info.trackAddress = (TrackEntry *)pattern->address;
        pattern->lengthTime = patternTime;

        if ((pattern->address->key & 0x80) != 0) {
            pattern->address = (NoteData *)((u8 *)pattern->address + 4);
            goto use_pattern_time;
        }
        if ((pattern->address->key | pattern->address->velocity) == 0) {
            pattern->address = (NoteData *)((u8 *)pattern->address + 4);
            goto loop;
        }
        ++pattern->address;

    use_pattern_time:
        event->type = 0;
        event->time = patternTime + pattern->baseTime;
        goto end;

    use_pitch_time:
        if (pitchTime < modulationTime) {
            event->time = pitchTime + pattern->baseTime;
            event->type = 2;
            goto end;
        }

    use_modulation_time:
        event->time = modulationTime + pattern->baseTime;
        event->type = 1;

    end:
        return event;
    }

    return 0;
}
