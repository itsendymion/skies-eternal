#ifndef MUSYX_SYNTH_VOICE_TYPES_H
#define MUSYX_SYNTH_VOICE_TYPES_H

typedef signed char MusyxS8;
typedef unsigned char MusyxU8;
typedef signed short MusyxS16;
typedef unsigned short MusyxU16;
typedef signed int MusyxS32;
typedef unsigned int MusyxU32;
typedef unsigned long long MusyxU64;

typedef struct MusyxVidList MusyxVidList;

typedef struct MusyxSynthQueue {
    struct MusyxSynthQueue *next;
    struct MusyxSynthQueue *previous;
    MusyxU8 voice;
    MusyxU8 jobTableIndex;
} MusyxSynthQueue;

typedef struct MusyxStep {
    MusyxU32 parameter[2];
} MusyxStep;

typedef struct MusyxCallStack {
    MusyxStep *address;
    MusyxStep *currentAddress;
} MusyxCallStack;

#pragma pack(push)
#pragma pack(4)
typedef struct MusyxSynthVoicePrefix {
    MusyxSynthQueue lowPrecisionJob;
    MusyxSynthQueue zeroOffsetJob;
    MusyxSynthQueue eventJob;
    MusyxU64 lastLowCallTime;
    MusyxU64 lastZeroCallTime;
    MusyxStep *address;
    MusyxStep *currentAddress;
    struct MusyxSynthVoicePrefix *nextActiveMacro;
    struct MusyxSynthVoicePrefix *previousActiveMacro;
    struct MusyxSynthVoicePrefix *nextTimedMacro;
    struct MusyxSynthVoicePrefix *previousTimedMacro;
    MusyxS32 macroState;
    MusyxStep *trapEventAddress[3];
    MusyxStep *trapEventCurrentAddress[3];
    MusyxU8 trapAnyEvent;
    MusyxCallStack callStack[4];
    MusyxU8 callStackEntryCount;
    MusyxU8 callStackIndex;
    MusyxU64 macroStartTime;
    MusyxU64 wait;
    MusyxU64 waitTime;
    MusyxU8 timeUsedByInput;
    MusyxU16 loopCount;
    MusyxS32 localVariables[16];
    MusyxU32 childVoiceId;
    MusyxU32 parentVoiceId;
    MusyxU32 voiceId;
    MusyxVidList *voiceIdList;
    MusyxVidList *voiceIdMasterList;
    MusyxU16 allocationId;
    MusyxU16 macroId;
    MusyxU8 keyGroup;
    MusyxU32 lastVoiceId;
    MusyxU8 priority;
    MusyxU16 ageSpeed;
    MusyxU32 age;
    MusyxU64 controlFlags;
    MusyxU8 blocked;
    MusyxU8 effectsVoice;
    MusyxU8 volumeGroup;
    MusyxU8 studio;
    MusyxU8 track;
    MusyxU8 midiChannel;
    MusyxU8 midiSet;
    MusyxU8 section;
} MusyxSynthVoicePrefix;
#pragma pack(pop)

#endif
