typedef unsigned char u8;
typedef unsigned int u32;

typedef struct Fn80284450Entry {
    u32 pad0;
    u32 kind;
    u32 field_08;
    u32 queue_id;
    u32 field_10;
    u32 field_14;
    u32 field_18;
    void *field_1c;
    void (*callback)(void *);
    void *callback_arg;
} Fn80284450Entry;

extern Fn80284450Entry lbl_80342278[];
extern Fn80284450Entry lbl_803424FC[];

static inline Fn80284450Entry *select_queue(u32 queue_id) {
    Fn80284450Entry *base = lbl_80342278;

    if (queue_id == 1) {
        base = lbl_803424FC;
    }

    return base;
}

void fn_80284450(Fn80284450Entry *entry) {
    Fn80284450Entry *base = select_queue(entry->queue_id);
    Fn80284450Entry *cursor;
    u32 i;

    i = 0;
    cursor = base;

    for (; i < 16; i++) {
        if (entry == cursor && cursor->callback != 0) {
            cursor->callback(cursor->callback_arg);
        }
        cursor++;
    }

    ((u8 *)base)[0x281]--;
}
