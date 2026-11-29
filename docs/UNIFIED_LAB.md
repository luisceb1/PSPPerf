# PSPPerf Unified Lab (0.7-dev)

One experimental user-mode EBOOT offers the existing baseline and Pixel Lab
suites. The independently compiled 0.6 RC1 and Pixel Lab v1 remain available
as fallback and the original RC1 commit remains the established first-test
baseline. No timing results from different executable hashes may be pooled.

## Build for personal hardware testing

From a clean checkout of the unified commit:

```sh
bash tools/build_local.sh local-builds/unified-v1 unified
```

Copy only local-builds/unified-v1/EBOOT.PBP into
PSP/GAME/PSPPerfUnified/ on internal storage. Keep its build-manifest.json
on the PC. Do not overwrite the independent applications. No PSPPERF.BIN
for the first smoke test. No new firmware, clock changes, or privileged
Media Engine work.

## Menu

- UP/DOWN select, CROSS run, CIRCLE exit.
- Baseline: the same audio-v1 suite, including optional storage.
- Pixel Lab: the same pixel-v1 conversion suite.
- Run both: sequentially executes both; does not imply correctness merely
  because both CSVs were saved. Use separate menu entries for the first smoke
  test, especially before trusting return from Graphics Engine.
- Each finished suite returns to the menu with CROSS or exits with CIRCLE.
- The menu refuses to run a suite if its output CSV is readable or the
  absence cannot be confirmed, and disallows repeating an attempted suite
  in the same launch. Copy existing CSVs to the PC and remove them yourself
  from the application directory before relaunching. A partial run may
  leave a CSV; do not delete it without retaining a copy.

Expected output counts: 301 baseline measurement rows without fixture,
357 with fixture; 84 pixel rows. No mixing of profiles; the files remain
PSPPERF.CSV and PSPPIXEL.CSV, respectively. Neither count guarantees validity.

## Archive separately

For the baseline, use --profile audio-v1; for Pixel Lab, --profile pixel-v1.
Use the same unified EBOOT and its matching manifest for both archives.
See [physical test protocol](PSP_GO_TEST_PROTOCOL.md) and
[Pixel Lab](ACCEL_LIBRARY.md) for metadata. If a suite hangs or a CSV
cannot be opened, preserve partial output and last screen; use the fixed
standalone versions to isolate the problem. If the fresh unified folder
shows CSV protected even though empty, report it rather than forcing output.

The menu shares the existing suite code rather than rewriting its timing
loops, but linking both changes the executable and memory layout. Host
logic tests and PSP compilation do not verify menu display, controller
response, GE cleanup, or hardware performance. Public binary distribution
remains on hold.
