/*
 * Whether the game runs on a handheld (docs/steam-deck.md, docs/android.md): a screen held
 * close that is the whole window. The launcher then opens full screen, widescreen on, laid
 * out bigger, with a scrollbar a finger can hold.
 *
 * Android is always a handheld. On Linux a Steam Deck is one: Steam sets SteamDeck=1 for
 * what it starts on a Deck (Game Mode and Desktop Mode alike), and the firmware names the
 * board Jupiter (the LCD model) or Galileo (the OLED one) under Valve, which covers a start
 * from a terminal or the desktop. SKIES_HANDHELD=1 or 0 decides it instead, to try the
 * handheld layout on a desktop or to turn it off on a Deck docked to a monitor.
 */

#include "platform.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MODULE "skies::host"

#if defined(__linux__) && !defined(__ANDROID__)
/* The first line of a sysfs file, without its newline; empty when it can't be read. */
static void read_line(const char *path, char *out, size_t size) {
    FILE *file = fopen(path, "r");
    out[0] = '\0';
    if (file == NULL) {
        return;
    }
    if (fgets(out, (int)size, file) == NULL) {
        out[0] = '\0';
    }
    fclose(file);
    out[strcspn(out, "\r\n")] = '\0';
}
#endif

int skies_steam_deck(void) {
    static int decided = -1;
    if (decided < 0) {
        decided = 0;
#if defined(__linux__) && !defined(__ANDROID__)
        {
            const char *steam = getenv("SteamDeck");
            char vendor[64], product[64];
            read_line("/sys/devices/virtual/dmi/id/sys_vendor", vendor, sizeof(vendor));
            read_line("/sys/devices/virtual/dmi/id/product_name", product, sizeof(product));
            if ((steam != NULL && strcmp(steam, "1") == 0) ||
                (strcmp(vendor, "Valve") == 0 && (strcmp(product, "Jupiter") == 0 || strcmp(product, "Galileo") == 0))) {
                decided = 1;
                skies_log(SKIES_LOG_INFO, MODULE, "running on a Steam Deck (%s %s%s)", vendor[0] ? vendor : "?",
                          product[0] ? product : "?", steam != NULL && strcmp(steam, "1") == 0 ? ", SteamDeck=1" : "");
            }
        }
#endif
    }
    return decided;
}

int skies_handheld(void) {
    static int decided = -1;
    if (decided < 0) {
        const char *given = getenv("SKIES_HANDHELD");
        if (given != NULL && given[0] != '\0') {
            decided = strcmp(given, "0") != 0;
        } else {
#ifdef __ANDROID__
            decided = 1;
#else
            decided = skies_steam_deck();
#endif
        }
    }
    return decided;
}
