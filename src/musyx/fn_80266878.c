typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;

typedef struct LookupNode {
    struct LookupNode* next;
    struct LookupNode* prev;
    u8 state;
    u8 id;
    unsigned short flags;
    u32 key;
} LookupNode;

extern LookupNode* lbl_80347C78;
extern LookupNode* lbl_80347C7C;

s32 fn_80266878(u32 value) {
    u32 original = value;
    LookupNode* node;

    value &= 0x7FFFFFFF;

    for (node = lbl_80347C7C; node != 0; node = node->next) {
        if (node->key == value) {
            return node->id | (original & 0x80000000);
        }
    }

    for (node = lbl_80347C78; node != 0; node = node->next) {
        if (node->key == value) {
            return node->id | (original & 0x80000000);
        }
    }

    return -1;
}
