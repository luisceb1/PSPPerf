# PSPPerf acceleration library — experimental

The acceleration research library is independent of the PSPPerf 0.6 RC1
benchmark executable and PSX-P Revival. Its original source is MIT; no
third-party kernel code is imported. The static archive is a reusable
component, not yet a hardware-validated optimization.

## Build

Host (C99 compiler and ar):

```sh
make -C accel
```

PSP (pinned SDK, from repository root):

```sh
image="$(cat build/pspdev-image.txt)"
docker run --rm --platform linux/amd64 -v "$PWD:/source" -w /source "$image"   make -C accel BUILD_DIR=build-psp CC=psp-gcc AR=psp-gcc-ar CFLAGS="-O2 -G0 -Wall -Wextra -Werror -std=c99"
```

The public experimental header is accel/include/pspperf_accel.h.
Link libpspperf_accel.a and include that header. No stable ABI is promised.

## Pixel contracts

- RGB555 numeric layout: R bits 0–4, G bits 5–9, B bits 10–14; bit 15 is
  independent mask metadata. It is not inherently alpha.
- RGBA8888 numeric layout 0xAABBGGRR; R,G,B,A bytes on a little-endian PSP.
- 5-to-8 conversion uses bit replication (v*8+floor(v/4)), not rounded
  scaling by 255/31. Reverse conversion truncates to the top five bits.
- Opaque policy sets alpha 255; zero-word-transparent policy sets alpha 0
  only for 0x0000, not 0x8000. These are explicit conversion policies,
  not a complete PS1 texture or framebuffer rendering model.
- Reverse conversion ignores alpha and explicitly sets or clears mask bit.
- Caller supplies naturally aligned, non-overlapping buffers. No allocation,
  global mutable state, volatile VRAM access or GE synchronization in kernels.

The reference computes each channel independently. The packed candidate
places the significant bits in each byte and replicates low bits with a
single mask/shift expression. The compiler may optimize both similarly.
No speed advantage is presumed.

## Correctness gates

Host tests enumerate all 65,536 RGB555 words for both alpha policies and
all 16,777,216 RGB colors for both mask choices with varying alpha. They
check reference/candidate equality, independent expected results, round trips,
odd lengths, sentinels and invalid arguments under ASan/UBSan. Native PSP
cross-compilation is a separate build gate, not execution validation.

## Independent Pixel Lab v1 experiment

The original 0.6 RC1 physical baseline stays fixed at
67999e1b9912369ed23145c4e5673675a9d3f77c. Pixel Lab is a separate EBOOT,
not linked into that baseline.

From main in a clean checkout (after the initial RC1 smoke test):

```sh
bash tools/build_local.sh local-builds/pixel-v1 pixels
```

Copy the resulting EBOOT.PBP to a separate PSP/GAME/PSPPerfPixel/ folder.
Launch and retrieve PSPPIXEL.CSV after the saved message. Never overwrite
the baseline EBOOT. No public binary distribution is enabled.

The fixture uses deterministic unsigned 16-bit and 32-bit inputs. Each of
three sizes (64, 1024, 32768 pixels) is tested in both directions, using
reference and packed code, seven alternating paired trials per direction.
Each timed interval converts exactly 1,048,576 pixels; buffers are reused.
This is CPU conversion throughput including call/loop overhead, not VRAM
or texture upload throughput. Forward uses opaque alpha, reverse clears
mask. Both paths are warmed and validated against the exact reference
outside the timer; a fixed fixture checksum also must match. Only final
output is checked, not each repeated conversion. Observed clock changes
or any mismatch yield failed rows. Expected successful count: 84 rows,
six comparisons.

```sh
python3 -m tools.archive_session /path/to/PSPPIXEL.CSV local-builds/pixel-v1/EBOOT.PBP \
  --build-manifest local-builds/pixel-v1/build-manifest.json \
  --profile pixel-v1 --environment hardware --device-id go-01 \
  --model "PSP Go" --firmware "6.61 ARK-5 CIPL" --storage internal --power battery
```

Adapt metadata to actual conditions. No storage fixture. Repeat three
independent sessions at the same clocks, then run tools.analyze_sessions.
The profile is distinct from audio-v1; the analyzer rejects other-profile
rows. No integration into PSX-P until correctness and repeated hardware
performance are established. Further VFPU, lookup-table, GE or ME variants
should be motivated by these measurements, not presumed faster.

## Circular-buffer tap planning

`pspperf_ring_tap_span` is a header-only MIT helper for finding the
contiguous run of a normalized tap (including multi-element accesses)
before its circular buffer wraps. `pspperf_ring_span` intersects runs
for multiple taps and a requested count, producing positions only if
all inputs are valid and an initial linear run exists. This supports
DSP delay lines, video rings and other streaming algorithms without
moving data or changing sample order. Full uint32 input range is covered
without overflow; the public wrapper is part of the static library.
The host fixture uses an independent uint64 modulo oracle, multiple
simultaneous taps, extreme dimensions and no-partial-write checks.
Native speed is unmeasured; no new benchmark profile or ME dependency.
