typedef unsigned char u8;
typedef signed int s32;
typedef unsigned int u32;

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

extern s32 lbl_802FFD80[8];

extern void *fn_802855BC(u32 size);
extern void *memset(void *dest, int value, u32 size);
extern double fn_802629F0(double base, double exponent);

static inline void set_delay(DelayLine *dl, s32 lag)
{
    dl->outPoint = dl->inPoint - (lag * 4);
    while (dl->outPoint < 0) {
        dl->outPoint += dl->length;
    }
}

static inline void create_delay(DelayLine *dl, s32 maxLength)
{
    dl->length = maxLength * 4;
    dl->inputs = fn_802855BC(maxLength * 4);
    memset(dl->inputs, 0, maxLength * 4);
    dl->lastOutput = 0.0f;
    set_delay(dl, maxLength >> 1);
    dl->inPoint = 0;
    dl->outPoint = 0;
}

int fn_80285728(
    ReverbHiWork *rv,
    float coloration,
    float time,
    float mix,
    float damping,
    float preDelay,
    float crosstalk)
{
    u8 i;
    u8 k;

    if ((coloration < 0.0f) || (coloration > 1.0f) ||
        (time < 0.01f) || (time > 10.0f) ||
        (mix < 0.0f) || (mix > 1.0f) ||
        (crosstalk < 0.0f) || (crosstalk > 1.0f) ||
        (damping < 0.0f) || (damping > 1.0f) ||
        (preDelay < 0.0f) || (preDelay > 0.1f)) {
        return 0;
    }

    memset(rv, 0, sizeof(ReverbHiWork));

    for (k = 0; k < 3; k++) {
        for (i = 0; i < 3; i++) {
            create_delay(&rv->C[i + (k * 3)], lbl_802FFD80[i] + 2);
            set_delay(&rv->C[i + (k * 3)], lbl_802FFD80[i]);

            rv->combCoef[i + (k * 3)] = (float)fn_802629F0(
                10.0,
                (float)(lbl_802FFD80[i] * -3) / (32000.0f * time));
        }

        for (i = 0; i < 2; i++) {
            create_delay(&rv->AP[i + (k * 3)], lbl_802FFD80[i + 3] + 2);
            set_delay(&rv->AP[i + (k * 3)], lbl_802FFD80[i + 3]);
        }

        create_delay(&rv->AP[2 + (k * 3)], lbl_802FFD80[k + 5] + 2);
        set_delay(&rv->AP[2 + (k * 3)], lbl_802FFD80[k + 5]);

        rv->lpLastout[k] = 0.0f;
    }

    rv->allPassCoeff = coloration;
    rv->level = mix;
    rv->crosstalk = crosstalk;
    rv->damping = damping;
    if (rv->damping < 0.05f) {
        rv->damping = 0.05f;
    }
    rv->damping = 1.0f - (0.05f + (0.8f * rv->damping));

    if (preDelay != 0.0f) {
        rv->preDelayTime = (s32)(32000.0f * preDelay);
        for (i = 0; i < 3; i++) {
            rv->preDelayLine[i] = fn_802855BC(rv->preDelayTime * 4);
            memset(rv->preDelayLine[i], 0, rv->preDelayTime * 4);
            rv->preDelayPtr[i] = rv->preDelayLine[i];
        }
    } else {
        rv->preDelayTime = 0;
        for (i = 0; i < 3; i++) {
            rv->preDelayPtr[i] = 0;
            rv->preDelayLine[i] = 0;
        }
    }

    return 1;
}
