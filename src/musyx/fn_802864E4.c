typedef unsigned char u8;
typedef signed int s32;

typedef struct DelayLine {
    s32 input_offset;
    s32 output_offset;
    s32 length;
    float *samples;
    float last_output;
} DelayLine;

typedef struct ReverbHiWork {
    DelayLine all_pass[9];
    DelayLine comb[9];
    float all_pass_coefficient;
    float comb_coefficient[9];
    float low_pass_last_output[3];
    float level;
    float damping;
    s32 pre_delay_time;
    float crosstalk;
    float *pre_delay_line[3];
    float *pre_delay_pointer[3];
} ReverbHiWork;

extern void fn_80285E48(s32 *left, s32 *right, float start, float end);
extern void fn_80285FD8(s32 *samples, ReverbHiWork *reverb, s32 channel);

void fn_802864E4(
    s32 *left,
    s32 *right,
    s32 *surround,
    ReverbHiWork *reverb)
{
    u8 channel;

    for (channel = 0; channel < 3; ++channel) {
        switch (channel) {
        case 0:
            if (reverb->crosstalk != 0.0f) {
                fn_80285E48(
                    left,
                    right,
                    reverb->crosstalk * 0.5f,
                    1.0f - (reverb->crosstalk * 0.5f));
            }
            fn_80285FD8(left, reverb, 0);
            break;
        case 1:
            fn_80285FD8(right, reverb, 1);
            break;
        case 2:
            fn_80285FD8(surround, reverb, 2);
            break;
        }
    }
}
