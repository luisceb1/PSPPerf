# Media Engine feasibility — 2026-11-29
Status: preliminary source/documentation audit; no native ME execution.

## Candidate backends
- https://github.com/pspdev/libpspme — MIT as advertised; library, kernel-loaded PRX and basic example. Candidate for isolated experiments; review reset/lifecycle and firmware assumptions before use.
- https://github.com/mcidclan/psp-media-engine-safe-task — advertised MIT; custom task dispatch with system service preservation as a design goal. Requires custom-core library. Prefer investigating this approach first for coexistence, not a guarantee of safety.
- https://github.com/mcidclan/psp-media-engine-custom-core — maps ME functions; uses privileged support. Review exact revision and licenses before linking.
- https://github.com/mcidclan/psp-media-engine-reload — community technical reference.
- https://www.ppsspp.org/docs/development/ppsspp-internals/media-engine/ — emulator support reference, not hardware performance evidence.

## Gates
1. Pin exact revisions, inspect source, transitive licenses, module loading/unloading, firmware support and cache protocol. No dependency is currently vendored or linked.
2. Keep native ME experiment in a separate opt-in EBOOT, not normal PSPPerf. No flash writes, permanent plugins or boot changes. Do not test alongside POPS or media playback.
3. Establish PSP Go / ARK compatibility on physical hardware; do not assume ARK-4 compatibility implies ARK-5 compatibility.
4. Use bounded jobs, explicit buffer ownership, cache writeback/invalidation and completion synchronization according to the selected backend. A timeout is not proof of cancellation; never reuse an outstanding buffer. Fail closed and document recovery.
5. Check native outputs against CPU reference before timing. Measure dispatch, execution, synchronization and cache costs end to end; retain raw samples and matched clocks.
6. Only integrate into PSX-P after differential correctness and repeated physical performance tests.

## First workload
Independent 32-bit xorshift blocks. Inputs and outputs are separate arrays, no OS calls from the worker. Compare 1, 16, 256 jobs with 64, 1024, 16384 iterations per job; then investigate PCM mixing and pixel conversion. Host reference is not an ME emulator and does not establish hardware behavior.
