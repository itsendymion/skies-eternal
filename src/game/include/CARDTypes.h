#ifndef CARD_TYPES_H
#define CARD_TYPES_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed long long s64;
typedef int s32;

typedef void (*CARDCallback)(s32 channel, s32 result);
typedef void (*DSPCallback)(void *task);

typedef struct DSPTaskInfo {
    volatile u32 state;
    volatile u32 priority;
    volatile u32 flags;
    u16 *iram_mmem_addr;
    u32 iram_length;
    u32 iram_addr;
    u16 *dram_mmem_addr;
    u32 dram_length;
    u32 dram_addr;
    u16 dsp_init_vector;
    u16 dsp_resume_vector;
    DSPCallback init_cb;
    DSPCallback res_cb;
    DSPCallback done_cb;
    DSPCallback req_cb;
    struct DSPTaskInfo *next;
    struct DSPTaskInfo *prev;
    s64 t_context;
    s64 t_task;
} DSPTaskInfo;

typedef struct OSThreadQueue {
    void *head;
    void *tail;
} OSThreadQueue;

typedef struct OSAlarm {
    void *handler;
    u32 tag;
    s64 fire;
    struct OSAlarm *prev;
    struct OSAlarm *next;
    s64 period;
    s64 start;
} OSAlarm;

typedef struct CARDControl {
    s32 attached;
    s32 result;
    u16 size;
    u16 page_size;
    s32 sector_size;
    u16 block_count;
    u16 vendor_id;
    s32 latency;
    u8 id[12];
    s32 mount_step;
    s32 format_step;
    u32 scramble;
    DSPTaskInfo task;
    void *work_area;
    void *current_directory;
    u16 *current_fat;
    OSThreadQueue thread_queue;
    u8 command[9];
    s32 command_length;
    volatile u32 mode;
    s32 retry;
    s32 repeat;
    u32 address;
    void *buffer;
    s32 transferred;
    u16 free_block;
    u16 start_block;
    void *file_info;
    CARDCallback extension_callback;
    CARDCallback transfer_callback;
    CARDCallback exi_callback;
    CARDCallback api_callback;
    CARDCallback data_callback;
    CARDCallback erase_callback;
    CARDCallback unlock_callback;
    OSAlarm alarm;
    u32 card_id;
    const void *disk_id;
} CARDControl;

extern CARDControl lbl_80318360[2];

#endif
