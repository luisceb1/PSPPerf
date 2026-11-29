#include <pspaudio.h>
#include <pspkernel.h>
#include <psppower.h>
#include <pspdebug.h>
#include <stdint.h>
#include "audio_timing.h"
#include "audio_output.h"

/* Static, never mutated after cache writeback; shared by all queued calls. */
static int16_t silence[2048 * 2] __attribute__((aligned(64)));
static int reserve(unsigned frames) {
    return sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, (int)frames, PSP_AUDIO_FORMAT_STEREO);
}
static int submit(int channel) {
    return sceAudioOutputBlocking(channel, PSP_AUDIO_VOLUME_MAX, silence);
}
static void pause_poll(void) { sceKernelDelayThread(1000); }
static uint64_t now_us(void) { return sceKernelGetSystemTimeWide(); }

void audio_output_bench(FILE *f) {
    static const unsigned sizes[] = {256, 1024, 2048};
    const AudioOps ops = {reserve, submit, sceAudioGetChannelRestLen,
                          sceAudioChRelease, now_us, pause_poll};
    sceKernelDcacheWritebackRange(silence, sizeof silence);
    for (unsigned s = 0; s < sizeof sizes / sizeof sizes[0]; ++s) {
        unsigned frames = sizes[s];
        for (unsigned trial = 0; trial < 7; ++trial) {
            int cpu = scePowerGetCpuClockFrequencyInt(), bus = scePowerGetBusClockFrequencyInt();
            AudioTiming timing;
            int rc = audio_measure(&ops, frames, &timing);
            if (rc == 0 && cpu == scePowerGetCpuClockFrequencyInt() &&
                bus == scePowerGetBusClockFrequencyInt()) {
                fprintf(f, "1,audio_output_%u_first,%u,%d,%d,%u,%llu,0\n",
                        frames, trial, cpu, bus, frames, (unsigned long long)timing.first_us);
                fprintf(f, "1,audio_output_%u_steady,%u,%d,%d,%u,%llu,0\n",
                        frames, trial, cpu, bus, frames * AUDIO_SUBMISSIONS,
                        (unsigned long long)timing.steady_us);
                fprintf(f, "1,audio_output_%u_drain,%u,%d,%d,1,%llu,0\n",
                        frames, trial, cpu, bus, (unsigned long long)timing.drain_us);
            } else {
                static const char *modes[] = {"first", "steady", "drain"};
                for (unsigned m = 0; m < 3; ++m)
                    fprintf(f, "1,audio_output_%u_%s_failed,%u,%d,%d,0,0,0\n",
                            frames, modes[m], trial, cpu, bus);
                pspDebugScreenPrintf("Audio trial failed: %u/%u (%d)\n", frames, trial, rc);
                if (rc == -2) return; /* Never reserve another channel after failed release. */
            }
        }
    }
    pspDebugScreenPrintf("Audio output timing complete\n");
}
