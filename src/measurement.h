#ifndef MEASUREMENT_H
#define MEASUREMENT_H
#include <psppower.h>
#include <stdint.h>
#include <stdio.h>
#include <stdarg.h>

/* Check clocks after validation as well as before timing. This cannot detect
   transient changes between observations, but rejects observed mismatches. */
static inline void measurement(FILE *f, unsigned trial, int cpu, int bus,
    unsigned work, uint64_t us, uint32_t checksum, int valid, const char *format, ...) {
    char name[64];
    va_list args;
    va_start(args, format);
    vsnprintf(name, sizeof name, format, args);
    va_end(args);
    if (valid && cpu > 0 && bus > 0 && us > 0 &&
        cpu == scePowerGetCpuClockFrequencyInt() && bus == scePowerGetBusClockFrequencyInt())
        fprintf(f, "1,%s,%u,%d,%d,%u,%llu,%u\n", name, trial, cpu, bus,
                work, (unsigned long long)us, (unsigned)checksum);
    else fprintf(f, "1,%s_failed,%u,%d,%d,0,0,0\n", name, trial, cpu, bus);
}
#endif
