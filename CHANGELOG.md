# Changelog

## 0.6 RC1 — 2026-11-29

First candidate for controlled physical testing. No measured hardware speedups
or native Media Engine execution. Not a public binary release.

- Add blocking audio output, queue drain and first-submission timing.
- Pin the PSPDEV SDK image and preserve exact build manifests.
- Validate known workloads/checksums and observed clock consistency.
- Preserve failure/skip markers and independently archive sessions.
- Aggregate compatible sessions using equal-weight session medians.
- Inventory linked libraries and collect corresponding-source relink materials.
- Verify pthread relinking from source with the original application objects.
- Add clean-source local build and deterministic storage fixture tools.
- Define the PSP Go physical test protocol.

The schema-1 benchmark profile is `audio-v1`: 301 mandatory measurements plus
56 optional storage measurements. Older schema-1 recordings are still readable,
but not interchangeable with this profile.

## 0.5

CPU, memory/cache, optional storage, native VFPU, fixed-point reference,
Graphics Engine transfer/rendering and overlap, stereo PCM reference/tiled
mixing, a single-session analyzer and session archiving. Hardware validation
remained pending.
