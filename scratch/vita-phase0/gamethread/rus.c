/* rus PID [PID...]: a process's retired instructions and CPU cycles (proc_pid_rusage),
 * as "pid instructions cycles user_s system_s". */
#include <libproc.h>
#include <mach/mach_time.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc, char **argv) {
    mach_timebase_info_data_t tb;
    mach_timebase_info(&tb);
    for (int i = 1; i < argc; i++) {
        struct rusage_info_v4 r;
        int pid = atoi(argv[i]);
        if (proc_pid_rusage(pid, RUSAGE_INFO_V4, (rusage_info_t *)&r) != 0) { perror("proc_pid_rusage"); return 1; }
        printf("%d %llu %llu %.4f %.4f\n", pid, r.ri_instructions, r.ri_cycles,
               r.ri_user_time * tb.numer / tb.denom / 1e9, r.ri_system_time * tb.numer / tb.denom / 1e9);
    }
    return 0;
}
