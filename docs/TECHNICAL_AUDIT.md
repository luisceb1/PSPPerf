# Pre-hardware technical audit — 2026-11-29

Scope: source review and host test design, not physical validation. No native Media Engine code or external code imported.

| Area | Finding / disposition |
|---|---|
| CPU / memcpy | Fixed input and exact checksums; memcpy now also validates final destination outside timed region. Repeated copies still validate final state only. |
| Cache chase | Single-cycle permutation and power-of-two sizes; the timed iteration count is divisible by every cycle length; exact expected endpoint verified with the host kernels. Timing includes dependent load/loop overhead. |
| Storage | Record explicit skip or per-trial failure; checksum covers only first/last bytes of each block. File identity and cold/warm conditions remain operator responsibilities. |
| VFPU | Inputs and vector outputs are 16-byte aligned, scalar dot output is word aligned; vector lengths satisfy the documented contracts. C110 corresponds to the four scalar destinations S110–S113; the transform keeps matrix rows in separate registers. No external calls in the loop; register ownership, prefix state, native math and interruption behavior still need physical tests. Initial validation failures now leave a CSV marker. |
| Fixed-point / PCM | 64-bit accumulators fit the bounded inputs; floor division and saturation are deliberate. Independent host fixture checks verify exact expected output checksums. These are generic kernels, not GTE or SPU emulation. |
| GE | Source writeback and uncached VRAM reads are present; add missing sync after the first CPU poison fill and compile-time vertex layout assertions. Existing sync calls protect command-list reuse in normal operation. Driver return/status handling and abnormal GE recovery remain unresolved; no assumption that a failed sync cancels work. Verify rasterization, uncached alias and GU ownership on PSP. |
| Audio | Immutable aligned silent buffer, bounded drain polling, release failure stops sweep. A blocking SDK call has no timeout; queue observations are not acoustic latency. Hardware behavior remains unknown. |
| Timing | Record failures when observed CPU/bus clocks change between start and end of validation or duration is invalid. Cannot rule out transient changes between observations. Flush CSV before and after audio to improve partial-session recovery. |
| Analysis | Validate known names, exact workloads and deterministic fixture checksums. Detect contradictory skip markers and storage failures even if all reads fail. Paired ratios remain conservative. Schema 1 remains backward compatible with actual legacy data; legacy files lacking all audio rows cannot distinguish an older build from interruption before audio. |
| Provenance | Pinned SDK and unsigned manifest identify supplied build and binary; not signed attestation. CSV is still operator-linked to EBOOT. |

## Release gates

- Test native execution, output validity and clocks on PSP Go with the same pinned artifact. Retain failed or incomplete sessions and do not mislabel them.
- Inspect driver return values and native synchronization semantics before changing GE error recovery; never reuse a potentially outstanding GE list or buffer.
- Explicit benchmark profile and pseudonymous device identity are mandatory in the new archive CLI and multi-session analyzer. Legacy archives without these fields remain individually analyzable. Preserve original raw CSV and metadata.
- Archive CLI records optional storage file hash, model, medium and power source. Multi-session analysis groups matching builds and clocks and excludes incomplete or duplicated results. Repeat independent sessions.
- Review license and dependencies before publishing a release; no measured acceleration yet.
