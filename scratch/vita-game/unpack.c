/* unpack IN OUT: a disc image in any format nod reads, as a plain .iso (the Vita's nod.c reads no other). */
#include <nod.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    NodHandle *disc = NULL;
    static uint8_t block[1 << 20];
    int64_t got;
    uint64_t total = 0;
    FILE *out;
    if (argc != 3 || nod_disc_open(argv[1], NULL, &disc) != NOD_RESULT_OK || (out = fopen(argv[2], "wb")) == NULL) {
        fprintf(stderr, "cannot unpack: %s\n", nod_error_message());
        return 1;
    }
    while ((got = nod_read(disc, block, sizeof(block))) > 0) {
        if (fwrite(block, 1, (size_t)got, out) != (size_t)got) {
            return 1;
        }
        total += (uint64_t)got;
    }
    printf("%llu bytes\n", (unsigned long long)total);
    return fclose(out) != 0 || got < 0;
}
