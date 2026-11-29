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

## Next experiment

Keep the 0.6 RC1 physical baseline fixed at 67999e1b9912369ed23145c4e5673675a9d3f77c.
Develop a distinct pixel experiment with small/large aligned buffers,
forward/reverse paired timings and exact validation before and after timing;
record its own profile and provenance. Evaluate the packed candidate on
hardware before proposing VFPU, lookup table, GE or ME alternatives.
Do not integrate into PSX-P until bit-exact semantics and repeated physical
performance are established. No native Media Engine dependency or privilege
changes are included.
