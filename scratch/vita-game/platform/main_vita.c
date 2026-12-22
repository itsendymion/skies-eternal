/* Starts the port on the Vita: its command line is ux0:data/skies-game/arguments.txt, one
 * argument a line, its output output.txt beside it. */
#include <psp2/appmgr.h>
#include <psp2/io/stat.h>
#include <psp2/rtc.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <dirent.h>
#include <malloc.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

int _newlib_heap_size_user = 200 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 2 * 1024 * 1024;
int aurora_main(int argc, char **argv);

#define FOLDER "ux0:/data/skies-game/"
unsigned vita_idle_limit;
int vita_someone_plays;
void vita_show_message(const char *message);
int vita_has_compiler(void);
static void end_logs(void);
/* A soft reset starts the program again (src/host/log.c): the app loads itself and finds its arguments in the file. */
int execv(const char *path, char *const argv[]) {
    FILE *f = fopen(FOLDER "arguments.txt", "w");
    (void)path;
    if (f != NULL) {
        for (int i = 1; argv[i] != NULL; i++) {
            fprintf(f, "%s\n", argv[i]);
        }
        fclose(f);
    }
    end_logs();
    return sceAppMgrLoadExec("app0:eboot.bin", NULL, NULL);
}
void vita_say_slow_card(void);
int vita_read_intro(SceSize size, void *arguments); /* title_logo.c */
unsigned vita_memory_mb(void) {
    return (unsigned)mallinfo().arena >> 20;
}
static void ended(void) {
    end_logs();
    FILE *f = fopen(FOLDER "ended.txt", "w");
    if (f != NULL) {
        fputs("ended\n", f);
        fclose(f);
    }
}
/* A message written to the card as it comes takes the game about 3 ms, and now and then a write there lasts a second.
 * So what goes to stdout and stderr, flushed by the game or not, ends up in memory (keep), and a thread of its own
 * writes it to the files twice a second, holding nothing the game could wait for. Stopping on purpose writes the rest,
 * and a crash's dump holds it. */
static struct { char text[128 * 1024]; unsigned head, tail; _ssize_t (*write)(struct _reent *, void *, const char *, _READ_WRITE_BUFSIZE_TYPE); void *cookie; } logs[2];
static SceKernelLwMutexWork logs_lock, card_lock; /* of the texts, for moments; of the files */
static int direct; /* the program ends: as it comes */
static int synced; /* VITA_FLUSH: the emulator keeps a file's bytes to itself until told */

static void write_logs(void) {
    static char out[16 * 1024];
    sceKernelLockLwMutex(&card_lock, 1, NULL);
    for (int i = 0; i < 2; i++) {
        for (;;) {
            unsigned size = 0;
            sceKernelLockLwMutex(&logs_lock, 1, NULL);
            while (size < sizeof(out) && logs[i].head != logs[i].tail) {
                out[size++] = logs[i].text[logs[i].head++ % sizeof(logs[i].text)];
            }
            sceKernelUnlockLwMutex(&logs_lock, 1);
            if (size == 0) {
                break;
            }
            for (unsigned at = 0; at < size;) {
                const int put = logs[i].write(_REENT, logs[i].cookie, out + at, size - at);
                if (put <= 0) {
                    break;
                }
                at += (unsigned)put;
            }
        }
    }
    sceKernelUnlockLwMutex(&card_lock, 1);
}
static _ssize_t keep(struct _reent *reent, void *cookie, const char *data, _READ_WRITE_BUFSIZE_TYPE size) {
    const int i = cookie == logs[1].cookie;
    _READ_WRITE_BUFSIZE_TYPE at = 0;
    (void)reent;
    while (at < size) {
        sceKernelLockLwMutex(&logs_lock, 1, NULL);
        while (at < size && logs[i].tail - logs[i].head < sizeof(logs[i].text)) {
            logs[i].text[logs[i].tail++ % sizeof(logs[i].text)] = data[at++];
        }
        sceKernelUnlockLwMutex(&logs_lock, 1);
        if (at < size || direct) {
            write_logs();
        }
    }
    return (_ssize_t)size;
}
static void keep_logs(void) {
    FILE *const files[2] = {stdout, stderr};
    static char kept[2][65536];
    sceKernelCreateLwMutex(&logs_lock, "messages", 0, 0, NULL);
    sceKernelCreateLwMutex(&card_lock, "message files", 0, 0, NULL);
    for (int i = 0; i < 2; i++) {
        setvbuf(files[i], kept[i], _IOFBF, sizeof(kept[i]));
        logs[i].write = files[i]->_write;
        logs[i].cookie = files[i]->_cookie;
        files[i]->_write = keep;
    }
}
static void end_logs(void) {
    direct = 1;
    fflush(stdout), fflush(stderr);
    write_logs();
}
static int flush(SceSize size, void *arguments) {
    (void)size, (void)arguments;
    for (;;) {
        sceKernelDelayThread(synced ? 200000 : 500000);
        vita_say_slow_card(); /* card_times.c */
        fflush(stdout), fflush(stderr);
        write_logs();
        if (synced) {
            fsync(fileno(stdout)), fsync(fileno(stderr));
        }
    }
}
static void aborted(int number) {
    end_logs();
    signal(number, SIG_DFL);
    raise(number);
}
/* Whether the processor and the memory are as fast as they should be. */
static void bench(void) {
    enum { SIZE = 8 << 20 };
    volatile unsigned *memory = malloc(SIZE);
    unsigned long long start = sceKernelGetProcessTimeWide();
    unsigned x = 1, sum = 0;
    for (unsigned i = 0; i < 20000000; i++) {
        __asm__ volatile("eor %0, %0, %0, lsl #1" : "+r"(x));
    }
    const unsigned spin = (unsigned)(sceKernelGetProcessTimeWide() - start);
    for (unsigned i = 0; i < SIZE / 4; i += 8) {
        memory[i] = i;
    }
    start = sceKernelGetProcessTimeWide();
    for (unsigned i = 0; i < SIZE / 4; i += 8) {
        sum += memory[i];
    }
    const unsigned far = (unsigned)(sceKernelGetProcessTimeWide() - start);
    start = sceKernelGetProcessTimeWide();
    for (unsigned k = 0; k < 1000; k++) {
        for (unsigned i = 0; i < 4096; i += 8) {
            sum += memory[i];
        }
    }
    const unsigned near = (unsigned)(sceKernelGetProcessTimeWide() - start);
    start = sceKernelGetProcessTimeWide();
    for (unsigned i = 0; i < 100000; i++) {
        sum += (unsigned)sceKernelGetProcessTimeWide();
    }
    const unsigned clock = (unsigned)(sceKernelGetProcessTimeWide() - start);
    fprintf(stderr, "clocks %d/%d/%d MHz; 20M dependent instructions %u us; 8 MB by lines %.1f ns a line; 16 KB %.1f ns a load; reading the clock %.2f us (%u)\n",
            scePowerGetArmClockFrequency(), scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency(), spin,
            far * 1e3 / (SIZE / 32), near * 1e3 / 512e3, clock / 1e5, sum & 1);
    free((void *)memory);
}
/* The C library knows no time zone of its own here: saves would carry UTC. */
static void set_time_zone(void) {
    static char zone[32];
    SceRtcTick utc, local;
    sceRtcGetCurrentTick(&utc);
    if (sceRtcConvertUtcToLocalTime(&utc, &local) >= 0) {
        const int west = (int)(((long long)utc.tick - (long long)local.tick) / 60000000); /* minutes */
        const int size = west < 0 ? -west : west;
        snprintf(zone, sizeof(zone), "TZ=VITA%c%d:%02d", west < 0 ? '-' : '+', size / 60, size % 60);
        putenv(zone);
        tzset();
    }
}
/* The disc someone put in the app's folder, by whatever name: a plain image (.iso, .gcm) or a pack of one (pack.py).
 * A compressed image needs nod, which the Vita has not (nod.c); *other says whether there is one. */
static const char *find_disc(int *other) {
    static char found[300];
    static const char *const kinds[] = {".pack", ".iso", ".gcm", ".rvz", ".wia", ".wbfs", ".gcz", ".ciso", ".nkit"};
    int best = 3;
    DIR *folder = opendir(FOLDER);
    *other = 0;
    if (folder == NULL) {
        return NULL;
    }
    if (access(FOLDER "disc-whole.pack", F_OK) == 0) { /* the tests' own, beside a smaller disc.pack */
        closedir(folder);
        return FOLDER "disc-whole.pack";
    }
    for (struct dirent *entry; (entry = readdir(folder)) != NULL;) {
        const char *end = strrchr(entry->d_name, '.');
        if (end == NULL || entry->d_name[0] == '.') { /* "._NAME" is a Mac's note beside a file */
            continue;
        }
        for (int i = 0; i < (int)(sizeof(kinds) / sizeof(kinds[0])); i++) {
            if (strcasecmp(end, kinds[i]) == 0) {
                *other |= i >= 3;
                if (i < best) {
                    best = i;
                    snprintf(found, sizeof(found), FOLDER "%s", entry->d_name);
                }
            }
        }
    }
    closedir(folder);
    return best < 3 ? found : NULL;
}
/* The options a player chose, from options.txt: one to a line, those after a # left out. The first start writes the file, with
 * the picture filling the screen and the rest of a short list left out. Returns the bytes added to the arguments, one to
 * a line, an option's value on a line of its own. */
static size_t player_options(char *to, size_t room) {
    static const char first[] = "# One option to a line. Take away the # in front of one to turn it on; the game reads this file as it starts.\n"
                                "# More of them: docs/flags.md in the source. Not every option there works on the Vita.\n"
                                "\n"
                                "# Fills the Vita's screen. With a # in front, the picture is 4:3 as on the GameCube.\n"
                                "--widescreen\n"
                                "# L + R + Select opens the save menu anywhere the field menu could open.\n"
                                "# --save-anywhere\n"
                                "# A loaded save puts you back on the spot where you saved.\n"
                                "# --load-where-saved\n"
                                "# How often random battles find you: 0.25 to 4.\n"
                                "# --encounter-rate 0.5\n"
                                "# No random battle starts while you hold B (circle).\n"
                                "# --hold-b-skips-battles\n"
                                "# Ladders climb twice as fast, and the diving suit walks at normal speed.\n"
                                "# --quick-ladders\n"
                                "# --quick-diving\n"
                                "# The party's health stays full.\n"
                                "# --invincible\n";
    char line[256];
    size_t size = 0;
    FILE *f = fopen(FOLDER "options.txt", "r");
    if (f == NULL) {
        f = fopen(FOLDER "options.txt", "w");
        if (f != NULL) {
            fputs(first, f);
            fclose(f);
            f = fopen(FOLDER "options.txt", "r");
        }
    }
    if (f == NULL) {
        return (size_t)snprintf(to, room, "--widescreen\n");
    }
    while (fgets(line, sizeof(line), f) != NULL) {
        char *option = line + strspn(line, "\xEF\xBB\xBF \t"), *value;
        option[strcspn(option, "\r\n")] = 0;
        if (strncmp(option, "--", 2) != 0 || strlen(option) + 3 > room - size) {
            continue;
        }
        value = option + strcspn(option, " \t");
        if (*value != 0) {
            *value++ = 0;
            value += strspn(value, " \t");
            for (size_t n = strlen(value); n > 0 && (value[n - 1] == ' ' || value[n - 1] == '\t'); n--) {
                value[n - 1] = 0;
            }
        }
        size += (size_t)snprintf(to + size, room - size, *value != 0 ? "%s\n%s\n" : "%s\n", option, value);
    }
    fclose(f);
    return size;
}

int main(void) {
    static char text[65536];
    static char *argv[128] = {"skies_eternal"};
    int argc = 1;
    size_t size = 0;
    FILE *f;
    scePowerSetArmClockFrequency(444);
    scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222);
    scePowerSetGpuXbarClockFrequency(166);
    set_time_zone();
    sceIoMkdir("ux0:/data", 0777), sceIoMkdir(FOLDER, 0777); /* the first start */
    remove(FOLDER "ended.txt");
    freopen(FOLDER "output.txt", "w", stdout);
    freopen(FOLDER "errors.txt", "w", stderr);
    keep_logs();
    signal(SIGABRT, aborted);
    /* A test's arguments count once. Started from the home screen there are none, and it is a game to play:
     * at its own speed, with sound, the whole disc, the whole screen, and saves the tests never touch. */
    f = fopen(FOLDER "arguments.txt", "r");
    if (f != NULL) {
        size = fread(text, 1, sizeof(text) - 1, f);
        fclose(f);
        remove(FOLDER "arguments.txt");
    } else {
        int other;
        const char *disc = find_disc(&other);
        vita_someone_plays = 1;
        if (disc == NULL) {
            const char *message = other ? "The disc image in ux0:data/skies-game is compressed. Convert it to a plain .iso (Dolphin: Convert File, ISO) and copy that there."
                                        : "No disc image found. Copy your own Skies of Arcadia Legends disc image (.iso) to ux0:data/skies-game and start the game again.";
            fprintf(stderr, "%s\n", message);
            vita_show_message(message);
            end_logs();
            return 0;
        }
        if (!vita_has_compiler() && access(FOLDER "no-compiler.txt", F_OK) != 0) { /* said once */
            FILE *said = fopen(FOLDER "no-compiler.txt", "w");
            const char *message = "This Vita has no shader compiler (ur0:data/libshacccg.suprx). The game plays without it, but now and then "
                                  "something may not be drawn. The ShaRKF00D app installs it.";
            if (said != NULL) {
                fclose(said);
            }
            fprintf(stderr, "%s\n", message);
            vita_show_message(message);
        }
        size = (size_t)snprintf(text, sizeof(text), "--disc\n%s\n%s--card-dir\n" FOLDER "saves\n",
                                disc, access(FOLDER "scripts/mods/load_order.txt", F_OK) == 0 ? "" : "--no-scripts\n"); /* mods need the Lua scripts */
        size += player_options(text + size, sizeof(text) - 1 - size);
        sceIoMkdir(FOLDER "saves", 0777);
    }
    text[size] = 0;
    /* by the saves, since a game over starts the app again with its arguments in the file */
    const int someone = strstr(text, FOLDER "saves") != NULL;
    for (char *line = strtok(text, "\r\n"); line != NULL && argc < 127; line = strtok(NULL, "\r\n")) {
        if (strncmp(line, "env ", 4) == 0) { /* env NAME=VALUE */
            putenv(line + 4);
        } else {
            argv[argc++] = line;
        }
    }
    synced = getenv("VITA_FLUSH") != NULL;
    sceKernelStartThread(sceKernelCreateThread("flush", flush, 0x10000100, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), 0, NULL);
    sceKernelStartThread(sceKernelCreateThread("intro", vita_read_intro, 0x10000100, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), 0, NULL);
    unsigned fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
#ifdef VITA_EXACT /* the Mac keeps denormals and NaNs as they are: flush-to-zero and default NaN off */
    __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr & ~0x03000000u));
#endif
    fprintf(stderr, "starting with %d arguments; fpscr %08x\n", argc - 1, fpscr);
    /* A test must never stop. In a game, a press brings the screen back and the game goes on from the same frame. */
    vita_idle_limit = getenv("VITA_IDLE") != NULL ? (unsigned)atoi(getenv("VITA_IDLE")) : someone ? 600 : 0;
    if (someone) {
        vita_someone_plays = 1;
        fprintf(stderr, "someone is playing\n"); /* play.py keeps its hands off */
    }
    {
        const time_t now = time(NULL);
        fprintf(stderr, "time zone %s; it is %s", getenv("TZ") != NULL ? getenv("TZ") : "not known", asctime(localtime(&now)));
    }
    if (getenv("VITA_NODE_CHECK") != NULL) {
        extern void vita_node_check(void);
        vita_node_check();
    }
    if (getenv("VITA_BENCH") != NULL) {
        bench();
    }
    if (getenv("VITA_STAY_AWAKE") != NULL) {
        /* The Vita has no "never" for Auto Standby, and asleep it drops off the network: play.py runs this while
         * the Vita charges, holding it awake with its screen off for that many seconds, then quits. */
        const int seconds = atoi(getenv("VITA_STAY_AWAKE"));
        fprintf(stderr, "staying awake %d s\n", seconds);
        for (int left = seconds; left > 0; left -= 5) {
            sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
            sceKernelDelayThread(5 * 1000 * 1000);
        }
        return 0;
    }
    atexit(ended);
    exit(aurora_main(argc, argv));
}
