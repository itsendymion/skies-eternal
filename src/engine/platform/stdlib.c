/*
 * stdlib: the C library routines the game calls: qsort (game_qsort, a heap sort,
 * so not stable), srand (game_srand) and rand (game_rand, the generator's
 * state game_rand_state).
 */

typedef unsigned int skies_size_t;
typedef unsigned int u32;

typedef int (*CompareFunction)(const void *, const void *);

extern int game_rand_state;

extern void skies_trace_seed(unsigned int value);

void game_qsort(void *table_base, skies_size_t num_members, skies_size_t member_size, CompareFunction compare_members);
void game_srand(int value);
u32 game_rand(void);

/* --- 0x8025EB4C: qsort, a heap sort --- */

#define table_ptr(i) \
    (((char *)table_base) + (member_size * ((i) - 1)))

#define swap(dst, src, cnt)                                               \
    do {                                                                  \
        char *p;                                                          \
        char *q;                                                          \
        skies_size_t n = cnt;                                                   \
        unsigned int tmp;                                                \
                                                                          \
        for (p = (char *)src - 1, q = (char *)dst - 1, n++; --n;) {       \
            tmp = *++q;                                                   \
            *q = *++p;                                                    \
            *p = tmp;                                                     \
        }                                                                 \
    } while (0)

void game_qsort(void *table_base, skies_size_t num_members, skies_size_t member_size,
                 CompareFunction compare_members)
{
    skies_size_t l, r, j;
    char *lp;
    char *rp;
    char *ip;
    char *jp;
    char *kp;

    if (num_members < 2) {
        return;
    }

    r = num_members;
    l = (r / 2) + 1;

    lp = table_ptr(l);
    rp = table_ptr(r);

    for (;;) {
        if (l > 1) {
            l--;
            lp -= member_size;
        } else {
            swap(lp, rp, member_size);

            if (--r == 1) {
                return;
            }

            rp -= member_size;
        }

        j = l;
        jp = table_ptr(j);

        while (j * 2 <= r) {
            j *= 2;

            ip = jp;
            jp = table_ptr(j);

            if (j < r) {
                kp = jp + member_size;

                if (compare_members(jp, kp) < 0) {
                    j++;
                    jp = kp;
                }
            }

            if (compare_members(ip, jp) < 0) {
                swap(ip, jp, member_size);
            } else {
                break;
            }
        }
    }
}

/* --- 0x8025ECBC: srand --- */

/*
 * Override for src/matching/fn_8025ECBC.c (srand): the same store, and with
 * --trace-seeds the seed and the frame go to the trace, so a Dolphin run of the same
 * inputs can be given the port's seeds where the game reseeds from the OS tick
 * (field_mode_setup at each scene load, battle_mode_state_machine for each battle; the two clocks differ),
 * and random encounters and battles then play out alike (tools/oracle/oracle.py replay
 * --seeds). porting rules: none; host tooling only (src/devtools/trace.c).
 */

/*
 * game_srand: srand, seeds the game's random number generator.
 *
 * Game: the game reseeds from the OS tick at every field scene load (field_mode_setup) and for
 *   each battle (battle_mode_state_machine state 1), so random encounters and battle turns follow the
 *   clock.
 * In: value, the seed.
 * Out: nothing.
 * Side effects: stores game_rand_state (the LCG state rand, game_rand, steps); with
 *   --trace-seeds, writes the seed and frame to the trace.
 * Confirmed: Dolphin vs port: the seeds differ between the two clocks (28ca6f66 against
 *   5869b958 at frame 370); giving Dolphin the port's seeds (oracle.py replay --seeds)
 *   makes battles comparable (PR #78; docs/lessons-learned.md "Random battles need the
 *   port's seeds"; docs/lessons/battle-rng-divergence.md).
 */
void game_srand(int value) {
    game_rand_state = value;
    skies_trace_seed((unsigned int)value);
}

/* --- 0x8025ECC4: rand --- */

u32 game_rand(void) {
    u32 value = (*(u32 *)&game_rand_state) * 0x41C64E6D + 0x3039;
    (*(u32 *)&game_rand_state) = value;
    return (value >> 16) & 0x7FFF;
}
