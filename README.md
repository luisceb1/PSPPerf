# PSPPerf 0.6 RC1 — experimental candidate
Independent PSP performance toolkit for reproducible measurements. No hardware results yet. See the [changelog](CHANGELOG.md) and [PSP Go physical test protocol](docs/PSP_GO_TEST_PROTOCOL.md).

## License
PSPPerf original source is MIT; see [LICENSE](LICENSE) and the [third-party inventory](docs/THIRD_PARTY.md). CI evidence artifacts include the link map and notices from the pinned SDK installation. Binary upload is suspended pending review of the statically linked pthread-embedded runtime and other applicable notices. PSPPerf remains independent of PSX-P Revival.

## Build
Use PSPSDK (`make`) or the build workflow, which runs host correctness tests and builds and hashes EBOOT.PBP and uploads build evidence plus build-manifest.json (binary upload suspended pending third-party static-link review). The CI SDK image is pinned in `build/pspdev-image.txt` to the digest observed in successful build #139 ([run](https://github.com/luisceb1/PSPPerf/actions/runs/46265876178)). The CI uses linux/amd64. For a matching local Docker build from a clean checkout (Bash/WSL):

```sh
bash tools/build_local.sh local-builds/0.6-rc1
```

The CI manifest records the actual checked-out commit and tree (PR test merges differ from main commits), SDK image digest and image ID, compiler version, run URL/attempt, and exact EBOOT SHA-256 and size. This is unsigned build evidence, not an independent attestation or a claim of byte-for-byte reproducibility. Build locally from a clean main checkout for personal hardware experiments while binary distribution is on hold. The local script archives tracked Git source into a fresh directory and writes an explicitly local unsigned manifest; it does not claim a CI run.

## Acceleration research library
The independent [experimental acceleration library](docs/ACCEL_LIBRARY.md) includes portable reference and packed RGB555/RGBA8888 conversions. It is not linked into the 0.6 RC1 benchmark executable and no speedup is claimed. Host exhaustive tests and separate PSP cross-compilation are the initial gates. Pixel Lab v1 is a separate optional native experiment (profile `pixel-v1`) with 84 rows and six paired comparisons; see the library documentation for build and archive instructions.

## Unified Lab (0.7-dev)
The [unified experimental launcher](docs/UNIFIED_LAB.md) combines the two suites in one EBOOT with a menu and separate CSVs, without changing the pinned RC1 baseline. Native build and host menu logic are checked in CI; physical behavior remains unverified.

## Relinking
See [object-only relink kit](docs/RELINK.md). CI rebuilds the exact pthread source and links the original PSPPerf application objects against the replacement archive. The evidence artifact includes corresponding source and unlinked application objects, not EBOOT.PBP.

## Run
Copy EBOOT.PBP to PSP/GAME/PSPPerf/ on internal or external storage. Launch from XMB. Wait for all benchmark stages and the saved-CSV message; press CROSS to exit. Retrieve PSPPERF.CSV from the application working directory. Running again overwrites the previous CSV: copy it first. No clock changes, kernel patches or raw storage writes are performed.

## Method
Record model, firmware, power source, storage and SDK image digest separately. Run three sessions per configuration; retain raw samples, compare medians and dispersion, and reject comparisons across differing CPU/bus clocks. The xorshift benchmark measures a dependent integer workload, not total CPU throughput. memcpy measures effective copy throughput, not raw DRAM bandwidth; work_units counts bytes copied, not bus traffic. PPSSPP results are for functional smoke tests only. CSV timing uses microseconds. Integer checksum should be constant; memcpy checksum should be 496. No real hardware timings have been collected.

## Roadmap
1. Confirm EBOOT build and real PSP operation; improve metadata and timestamped output.
2. Add cache-size sweep and read-only storage tests.
3. Scalar vs VFPU kernels with numeric validation.
4. GPU transfers and rendering, audio latency, Media Engine feasibility.
5. Integrate only measured improvements into PSX-P Revival.

## References
- https://github.com/pspdev/pspsdk
- https://pspdev.github.io/installation/docker.html
- https://pspdev.github.io/pspsdk/group__ThreadMan.html

## Cache sweep (0.2 experimental)
Dependent indexed loads through a deterministic single-cycle permutation, 1 KiB to 1 MiB in powers of two. Seven repetitions of 1,048,576 loads per size after a full traversal. Divide elapsed_us by work_units and multiply by 1000 for ns/load. Checksums must agree within each size. The result includes loop overhead, address calculation and cache/TLB effects; it is not a direct measurement of intrinsic cache latency. No cache invalidation or privileged operations. Compare identical clocks and builds.

## Optional read-only storage sweep
Place an existing file of at least 16 MiB named PSPPERF.BIN beside the EBOOT (use a copy, not an original game file). Without it storage tests are skipped. Four block sizes (2, 4, 32, 128 KiB), sequential and deterministic random reads, seven trials each, 1 MiB per trial. The sequential test repeatedly reads the first MiB; random reads sample the first 16 MiB with replacement. Results include stdio, seeks and cache effects; they are not cold-media bandwidth. Compare the same file on each device. The input is never written. Missing input records a skip marker; failed reads record per-trial failure markers. Use identical file contents and compare checksums across equivalent trials. The 2 KiB block approximates a logical CD sector; raw BIN sectors may be 2352 bytes.

## VFPU vector addition (experimental)
Compare scalar C with native four-lane VFPU addition using 1024 aligned floats per array and 1024 calls per trial. Seven paired trials alternate order. Exact equality is required for the bounded integer-valued float inputs before and after timing; failed comparisons are recorded as failure markers. CSV checksum 1 denotes successful comparison, not a hash. This tests a specific load/add/store workload, not peak VFPU arithmetic or general floating-point accuracy. Host tests exercise only scalar code; PSP assembly build and hardware execution are separate gates. No measured speedups yet.

## VFPU dot4 (experimental)
Compare scalar four-component dot products with vdot.q, using the same bounded integer-valued float inputs as the addition benchmark. Each trial computes 262144 dot products (work_units counts products, not individual arithmetic instructions); seven paired trials alternate order. Exact equality is appropriate for these inputs because products and intermediate sums are exactly representable. It does not establish equivalence for arbitrary floats, rounding, saturation or PS1 GTE fixed-point behavior. Host tests check scalar reference only; native correctness and speed require hardware. No speedup claims.

## VFPU matrix-vector transform (experimental)
Row-major 4x4 matrix applied to batches of 256 four-component vectors. Native version loads the four matrix rows once per batch, then uses four vdot.q operations per vertex and a packed output store. Seven paired trials of 262144 transforms each, alternating order. Exact comparison with scalar reference uses bounded integer-valued floats; non-symmetric matrix tests catch row/column mistakes in the scalar reference. Native correctness requires device execution. This is a generic homogeneous transform benchmark, not GTE emulation; it does not reproduce fixed-point saturation, flags, overflow or perspective division.

## Fixed-point reference (experimental)
Generic 3x3 Q12 transform with signed 16-bit coefficients and vertices, signed 32-bit translation, 64-bit accumulator, floor division by 4096 and signed 16-bit saturation. Seven trials of 262144 transforms. Host tests cover negative fractions, exact boundaries, extreme translations and saturation, with undefined-behavior sanitizer. This is intentionally not a GTE implementation: hardware-specific accumulator wrapping, intermediate overflow flags, limiter modes, register side effects and projection are absent. Do not substitute VFPU floating-point operations without bit-exact differential validation. The fixed-point timing is a baseline, not a comparison with the unrelated 4x4 float benchmark.

## Graphics Engine transfer (experimental)
Final benchmark compares CPU memcpy to uncached VRAM with synchronous sceGuCopyImage RAM-to-VRAM transfers, 256x256 RGBA8888, 32 copies per trial and seven alternating paired trials. Uses an off-screen region starting 1 MiB into EDRAM, checks available capacity, writes back source cache before GE access and verifies every destination word after each trial. The measurement includes command list submission and synchronization; it does not measure asynchronous overlap or peak hardware bandwidth. Repeated copies use the same source and destination; validation confirms final contents, not every intermediate copy. Failure rows have zero work and must be excluded from timing analyses. GU owns graphics state during this final test. Native hardware validation is required; no speedup claims.

## GE copy batching (experimental)
Compare four individually submitted and synchronized copies against four copies in one GU list with one synchronization. Four distinct 256 KiB sources and disjoint VRAM destinations occupy the upper 1 MiB of EDRAM; skip if capacity is insufficient. Eight groups per trial, 32 copies (8 MiB) total, seven alternating paired trials. All four final destinations are verified against distinct patterns. Repeated groups reuse addresses, so this validates final contents only. This measures synchronous submission amortization, not asynchronous CPU/GE overlap or primitive rendering. Exclude failed and skipped rows. Native validation and actual speedup remain unverified.

## GE sprite draw batching (experimental)
Draw 64 non-overlapping solid 32x32 sprites into a 256x256 offscreen RGBA8888 framebuffer, using either 64 individual GU_SPRITES draw calls or one call with 128 vertices. Both methods submit and synchronize one list per frame, 32 frames per trial, seven alternating paired trials. work_units counts 2048 sprites. Full final RGB framebuffer is compared against a CPU-computed tile pattern; alpha is deliberately excluded. No texture, blending, depth or display flip is included. This isolates draw-call batching for a simple workload, not actual PS1 GPU emulation. Native vertex layout, rasterization and timing remain pending physical validation.

## CPU/GE overlap (experimental)
Compare identical workloads with CPU integer work after GE synchronization (serial) or between sceGuFinish and sceGuSync (overlap). Each of 32 work units consists of one 256 KiB RAM-to-VRAM copy and 65536 dependent xorshift iterations. Seven alternating paired trials; checksum and final destination verified. The command list and transfer buffers are not modified while work is outstanding. The test measures elapsed wall time, including submission and synchronization; it does not prove that the two processors ran simultaneously. Cache/bus contention and driver behavior can limit or eliminate gains. Native execution is required before drawing conclusions.

## PCM stereo mixing (experimental)
Portable CPU reference: 1, 8 and 24 mono voices, signed Q15 left/right gains, 64-bit accumulation, floor division and final signed 16-bit saturation. Seven trials per voice count, 256 frames per block and 256 blocks per trial (65536 stereo frames). Deterministic output checksum; host tests cover polarity, rounding, silence and clipping. No actual audio playback, hardware audio latency, ADPCM, interpolation, ADSR, reverb or SPU register emulation. This is a candidate workload for later isolated ME experiments, not native ME execution. Compare against identical workloads and clocks only.

## PCM tiled mixing (experimental)
Alternate reference and tiled CPU mixer for each trial, identical inputs and output checked bit-for-bit. The tiled implementation accumulates 32 consecutive frames per voice, then quantizes once per channel. When the signs and summed magnitudes of both gain lanes prove every partial sum fits signed 32 bits for all possible int16 samples, it uses two 32-element int32 arrays (256 bytes of scratch accumulators); otherwise it retains the int64 accumulation path (512 bytes). The reference, workloads, checksums and CSV profile are unchanged; these are different build revisions, not interchangeable hardware measurements. This preserves the reference's arithmetic and improves spatial locality by construction, but does not establish a speedup. Host differential tests cover all voice counts 0–24, 10 frame lengths including partial tiles, signed gains and saturation. CSV uses pcm_mix_Nvoices_reference / tiled names; failed rows have zero work. No native ME execution.

## CSV analysis
Run `python3 tools/analyze.py PSPPERF.CSV --output report.json` on a PC. The analyzer accepts one schema-1 session, checks known test names, exact work units, deterministic expected checksums, schema and duplicate trials, reports missing/failed/skipped measurements, groups by clock and work units, and computes median, MAD and range. Paired ratios require seven matching trials, matching clocks, workload and stable equal checksums. Ratios above 1 favor the candidate. A single session is descriptive only; retain raw files and metadata, repeat three physical sessions before conclusions. Missing unrelated tests are reported separately; any malformed/failed row conservatively suppresses paired ratios. No automatic hardware provenance verification.

## Session archive
Run from repository root (Python 3):

```sh
python3 -m tools.archive_session PSPPERF.CSV EBOOT.PBP --environment hardware --profile audio-v1 --device-id go-01 --model "PSP Go" --firmware "6.61 ARK-5" --storage internal --power battery --commit FULL_GIT_SHA --sdk-digest sha256:IMAGE_DIGEST
```
For CI builds, replace the two commit/digest options with `--build-manifest build-manifest.json` to derive them automatically from the accompanying unsigned manifest. The archive checks EBOOT hash and size and rejects contradictory declared commit/digest values; it preserves the original build manifest and its hash. For other builds, replace placeholders with actual build provenance. Use `--profile audio-v1` for builds with audio output or `legacy-0.5` for earlier builds. Use a stable pseudonym (not a serial number) for each device. If running storage tests, pass `--storage-input PSPPERF.BIN` with the exact original input file; its SHA-256 is recorded, not independently verified on the device. Archive immediately after each run; the device CSV is overwritten on subsequent launches. Each archive has a unique ID and preserves raw CSV, exact supplied EBOOT, JSON analysis and SHA-256 manifest. Hardware and emulator archives are separated. Metadata is operator-declared; hashes identify files but do not prove execution on hardware or build origin. Do not invent a digest if unavailable. The archive timestamp records collection on the PC, not execution on PSP. Keep archives outside version control unless deliberately publishing reviewed results.


## Audio output timing (experimental)
Before the final GU test, reserve a stereo hardware audio channel for 256, 1024 or 2048 frames (seven trials per size). Submit immutable, aligned, cache-written-back silence at normal channel gain; no audible test tone. Measure first blocking submission, 16 subsequent blocking submissions as one interval, then queue drain via remaining-sample polling at nominal 1 ms intervals. Reserve/release costs are excluded. Work units are stereo frames for first/steady and one drain operation for drain. Zero elapsed time is allowed only for these audio metrics (timer resolution); checksum 0 is a placeholder, not playback validation. Failed submissions, drain timeout (1 s), release errors or changed clocks invalidate the entire trial. Blocking SDK calls themselves have no timeout. A release failure ends the audio sweep. The static silence buffer is never rewritten. Timing describes API calls and observed queue state, not acoustic/DAC latency, jitter per buffer, underrun detection or measured CPU utilization. No audio speed ratio is inferred. The additive schema-1 metrics add 63 rows (357 total including optional storage); legacy sessions without audio rows remain analyzable. Real hardware validation is pending.


## Pre-hardware audit
See [technical audit](docs/TECHNICAL_AUDIT.md) for source findings, corrective changes and remaining hardware validation gates. Observed clock drift or invalid timing yields a failure marker. No hardware measurements yet.


## Multi-session analysis
```sh
python3 -m tools.analyze_sessions sessions --output multi-report.json
```
The scanner reanalyzes raw CSV and checks archived EBOOT/CSV hashes, the optional unsigned build manifest, explicit profile, device identity, storage input identity and complete seven-trial coverage. Old archives lacking those metadata fields remain readable individually but are excluded from aggregation. Failed/incomplete sessions remain on disk and appear in the excluded list. Identical raw CSV or repeated session IDs are excluded conservatively. Configurations are separated by exact EBOOT hash, commit, SDK, device, environment, model, firmware, storage, power, input-file hash, benchmark profile and observed CPU/bus clocks; unsigned build manifest presence also partitions groups. Storage checksums must agree within each group. Statistics use equally weighted session medians and session-level paired ratios, not pooled trials. One or two physical sessions are insufficient for repeated-hardware status; three is a descriptive minimum, not proof of significance. Emulator sessions are never hardware evidence. Compare configurations manually; no automatic cross-configuration speedup claims.
