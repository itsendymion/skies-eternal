#include <stdio.h>
#include <time.h>
unsigned long long bench_now_us(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC_RAW, &ts);
    return ts.tv_sec * 1000000ull + ts.tv_nsec / 1000;
}
void cpubench_run(void (*print)(const char *));
static void print(const char *l) { puts(l); }
int main(void) { cpubench_run(print); return 0; }
