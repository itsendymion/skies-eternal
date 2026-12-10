typedef signed int s32;
typedef unsigned int u32;

typedef s32 (*SearchCompare)(void *, void *);

void *fn_80283374(void *key, void *base, s32 count, s32 size, SearchCompare compare) {
    s32 low;
    s32 high;

    if (count != 0) {
        low = 1;
        high = count;

        do {
            s32 mid = (low + high) >> 1;
            void *element = (char *)base + (size * (mid - 1));
            s32 result = compare(key, element);

            if (result == 0) {
                return element;
            }

            if (result < 0) {
                high = mid - 1;
            }

            if (((u32)result >> 31) == 0) {
                low = mid + 1;
            }
        } while (low <= high);
    }

    return 0;
}
