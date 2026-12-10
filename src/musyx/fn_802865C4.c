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

extern void fn_802855E4(void *address);

void fn_802865C4(ReverbHiWork *reverb)
{
    u8 index;

    for (index = 0; index < 9; ++index) {
        fn_802855E4(reverb->all_pass[index].samples);
    }

    for (index = 0; index < 9; ++index) {
        fn_802855E4(reverb->comb[index].samples);
    }

    if (reverb->pre_delay_time != 0) {
        for (index = 0; index < 3; ++index) {
            fn_802855E4(reverb->pre_delay_line[index]);
        }
    }
}
