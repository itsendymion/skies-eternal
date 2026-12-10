typedef unsigned char u8;
typedef signed int s32;

typedef struct DelayLine {
    s32 inPoint;
    s32 outPoint;
    s32 length;
    float *inputs;
    float lastOutput;
} DelayLine;

typedef struct ReverbHiWork {
    DelayLine AP[9];
    DelayLine C[9];
    float allPassCoeff;
    float combCoef[9];
    float lpLastout[3];
    float level;
    float damping;
    s32 preDelayTime;
    float crosstalk;
    float *preDelayLine[3];
    float *preDelayPtr[3];
} ReverbHiWork;

extern void fn_802855E4(void *arg0);
extern int fn_80285728(
    ReverbHiWork *rv,
    float coloration,
    float time,
    float mix,
    float damping,
    float preDelay,
    float crosstalk);

int fn_80285C34(
    ReverbHiWork *rv,
    float coloration,
    float time,
    float mix,
    float damping,
    float preDelay,
    float crosstalk)
{
    u8 i;

    if ((coloration < 0.0f) || (coloration > 1.0f) ||
        (time < 0.01f) || (time > 10.0f) ||
        (mix < 0.0f) || (mix > 1.0f) ||
        (crosstalk < 0.0f) || (crosstalk > 1.0f) ||
        (damping < 0.0f) || (damping > 1.0f) ||
        (preDelay < 0.0f) || (preDelay > 0.1f)) {
        return 0;
    }

    rv->allPassCoeff = coloration;
    rv->level = mix;
    rv->crosstalk = crosstalk;
    rv->damping = damping;
    if (rv->damping < 0.05f) {
        rv->damping = 0.05f;
    }
    rv->damping = 1.0f - (0.05f + (0.8f * rv->damping));

    for (i = 0; i < 9; i++) {
        fn_802855E4(rv->AP[i].inputs);
    }
    for (i = 0; i < 9; i++) {
        fn_802855E4(rv->C[i].inputs);
    }
    if (rv->preDelayTime != 0) {
        for (i = 0; i < 3; i++) {
            fn_802855E4(rv->preDelayLine[i]);
        }
    }

    return fn_80285728(rv, coloration, time, mix, damping, preDelay, crosstalk);
}
