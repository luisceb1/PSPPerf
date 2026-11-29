#ifndef AUDIO_TIMING_H
#define AUDIO_TIMING_H
#include <stdint.h>
#define AUDIO_SUBMISSIONS 16
#define AUDIO_DRAIN_TIMEOUT_US 1000000u
typedef struct {
    int (*reserve)(unsigned frames);
    int (*submit)(int channel);
    int (*remaining)(int channel);
    int (*release)(int channel);
    uint64_t (*now)(void);
    void (*pause)(void);
} AudioOps;
typedef struct {
    uint64_t first_us, steady_us, drain_us;
} AudioTiming;
/* 0 success, -1 invalid/reserve/submit/drain failure, -2 release failure. */
int audio_measure(const AudioOps *ops, unsigned frames, AudioTiming *result);
#endif
