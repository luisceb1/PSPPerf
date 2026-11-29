#include "audio_timing.h"

int audio_measure(const AudioOps *ops, unsigned frames, AudioTiming *result) {
    if (!ops || !result || !ops->reserve || !ops->submit || !ops->remaining ||
        !ops->release || !ops->now || !ops->pause ||
        (frames != 256 && frames != 1024 && frames != 2048)) return -1;
    *result = (AudioTiming){0, 0, 0};
    int channel = ops->reserve(frames);
    if (channel < 0) return -1;
    int status = 0;
    uint64_t start = ops->now();
    if (ops->submit(channel) != (int)frames) status = -1;
    result->first_us = ops->now() - start;
    start = ops->now();
    for (unsigned i = 0; i < AUDIO_SUBMISSIONS && status == 0; ++i)
        if (ops->submit(channel) != (int)frames) status = -1;
    result->steady_us = ops->now() - start;

    /* Drain even after a failed submission; the caller's buffer stays immutable. */
    start = ops->now();
    for (;;) {
        int remaining = ops->remaining(channel);
        if (remaining == 0) break;
        if (remaining < 0 || ops->now() - start >= AUDIO_DRAIN_TIMEOUT_US) {
            status = -1;
            break;
        }
        ops->pause();
    }
    result->drain_us = ops->now() - start;
    if (ops->release(channel) < 0) return -2;
    return status;
}
