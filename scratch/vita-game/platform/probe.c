/* `env VITA_PROBE=1`: whoever connects to port 1339 gets the state of the game's threads
 * (vita_report) and is hung up on. It uses neither the card nor the C library, so it answers
 * when a thread is stuck in either. play.py asks when a run has gone still. */
#include <psp2/kernel/threadmgr.h>
#include <psp2/net/net.h>
#include <psp2/sysmodule.h>
#include <stdlib.h>

int vita_report(char *line, int size); /* aurora_vita.cpp */

static int answer(SceSize size, void *arguments) {
    static char memory[64 * 1024], line[1024];
    SceNetInitParam init = {memory, sizeof(memory), 0};
    SceNetSockaddrIn at = {0};
    int s;
    (void)size, (void)arguments;
    sceSysmoduleLoadModule(SCE_SYSMODULE_NET);
    sceNetInit(&init);
    s = sceNetSocket("probe", SCE_NET_AF_INET, SCE_NET_SOCK_STREAM, 0);
    at.sin_len = sizeof(at);
    at.sin_family = SCE_NET_AF_INET;
    at.sin_port = sceNetHtons(1339);
    if (s < 0 || sceNetBind(s, (SceNetSockaddr *)&at, sizeof(at)) < 0 || sceNetListen(s, 2) < 0) {
        return 0;
    }
    for (;;) {
        const int peer = sceNetAccept(s, NULL, NULL);
        if (peer < 0) {
            sceKernelDelayThread(1000000);
            continue;
        }
        sceNetSend(peer, line, vita_report(line, sizeof(line)), 0);
        sceNetSocketClose(peer);
    }
}

void vita_probe_start(void) {
    if (getenv("VITA_PROBE") != NULL) {
        sceKernelStartThread(sceKernelCreateThread("probe", answer, 64, 16 * 1024, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL), 0, NULL);
    }
}
