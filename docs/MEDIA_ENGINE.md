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


## December 1 — native interface gate

PSX-P Revival physical checkpoint b43ed02: 38.47 guest VBlanks/s
(76.93% PAL), 1362 PCM starvation episodes in 196.43 s. Further
CPU-only microoptimizations are not the current research priority.
This does not establish a PSPPerf hardware measurement.

Source review, pinned references (original authors and MIT notices
remain with their respective repositories; no upstream code vendored):
- [libpspme](https://github.com/pspdev/libpspme/tree/a5d98ebc57032b05844d98e5479fb0a6754261e7):
  only a print example and kernel template, no native dispatcher.
- [Safe Task](https://github.com/mcidclan/psp-media-engine-safe-task/tree/c4c60104b7fbf99929da3459cda663f9c7cc7a67):
  deprecated in favor of MIST.
- [MIST](https://github.com/mcidclan/psp-media-engine-mist/tree/5274e64fa5abc5b0a9b667e712646d5f4af040ae),
  by mcidclan, MIT, and its
  [custom-core dependency](https://github.com/mcidclan/psp-media-engine-custom-core/tree/0668e9770146d66f914c38647758ed8d32f70838),
  MIT: candidate, not qualified for PSP Go/ARK-5. Its wait returns
  without distinguishing timeout; injection is void; no public restore
  API; firmware BL/SD table cases do not set a syscall-table address.
  Source advertises Slim/Phat testing only. Initialization refreshes
  the ME and uses privileged operations; a successful compile is not
  permission to run it.

Implemented a 2176-byte aligned native job mailbox with separate cache
lines for request, seeds, reply and results, monotonic nonwrapping
generation, reply complement, exact bounds (1..256 jobs, 0..16384
iterations), and SC ownership state (idle, prepared, running, ready,
quarantined). Completion requires **both** independent backend idle
proof and matching reply. Timeout or malformed completion quarantines
the slot permanently for that session; late completion cannot release
it. No reset/recovery API provided. Caller must retain storage and code
until a future verified teardown; do not reinitialize a ticket to
bypass quarantine. Worker output is flushed before the reply token.

The native MIST adapter compiles against the actual pinned headers:
ME callback with mapped cache invalidation/writeback and finish;
SC publish/trigger and collect with separate idle proof. There is no
caller, no injection/initialization code, no EBOOT and no native link
or execution. Existing benchmark EBOOTs and normal unified menu are
unchanged. Host test uses CPU-only worker, 36 paired reference cases
plus stale/absent reply, bounds and failure-state cases. New CI job
compiles native PSP objects only. It does not validate mapped cache
semantics, executable cache coherency, syscall selection or completion
on hardware. The test case seeds must not alias the mailbox.

Remaining blocking work before any native test:
1. Establish exact supported ME image on Go; reject unknown image.
   A single witness word is not comprehensive firmware identification.
2. Establish original syscall entry capture/readback/restore,
   exclusive ME service ownership and confirmed idle/cleanup, including
   timeout and suspend/resume. Do not rely on MIST's void wait or an
   output token as proof of return to the system handler.
3. Review privilege bridge and error propagation; avoid loading
   permanent modules or modifying flash. Only after lifecycle audit
   build the separate opt-in executable and test on hardware.
4. Compare actual CPU and ME results, dispatch/cache costs and overlap
   at matched clocks before considering emulator integration.


## Lifecycle contract and CI correction

4b3a66e: host and ordinary PSP jobs passed on push 46599140154 and
PR 46599149272; native object compilation failed at missing
pspkernel.h (SDK headers not in direct compiler search path).
Use psp-config --pspsdk-path and explicit SDK include; external
headers marked system, retain -Werror for our code.

Add portable me_session contract, NOT a native backend. Backend
must positively attest supported image and exclusive ownership,
independent idle, read original entry against audited expected value,
install and read back, check idle before each job, verify valid reply
and idle on completion, and restore/read back original entry before
release. Any uncertain operation permanently blocks session; no
restore writes while in flight, no retry after failure, no release on
mismatch. Mock injects failures at every callback, including writes
which changed state despite reporting failure. Unknown expected
original or changed entry, missing reply and attempted close while
running are rejected. No privileged implementation, no caller, no
linking or hardware claim. Backend proof remains unresolved, especially
exclusive ownership and independent idle/restore verification. Do
not interpret mock success as a safe PSP launch. CI pending.


## Actual MIST source compilation and partial link

7bf86ae passed all three jobs on push 46599582120 and PR
46599587843. This validates our adapter against the pinned headers,
but the implementation of the external functions was not compiled.

Add tools/build_me_partial.sh and extend the same native CI job:
compile unmodified pinned MIST dispatcher, kcall loader and utilities,
and custom-core mapping table, then combine with our adapter,
mailbox and session objects using a relocatable link. Verify
transport/job symbols resolve; print unresolved symbols and worker/
finish trampoline disassembly for ABI review. Privileged kCall_2/3
imports and embedded PRX deliberately remain unresolved. No PRX,
executable or firmware changes. Source copyright/license remain
with mcidclan (MIT); source checked out at exact commits in CI,
not copied into PSPPerf or distributed as binaries.

Additional source-level blockers identified:
- MIST injection calls cleanChannels() and waitChannels() from the
  mapper's dmacplus.h, affecting all three channels and clearing
  pending operations. The polling loops may run with interrupts
  suspended without a bound. Do not equate exclusive ME access
  with exclusive DMA ownership.
- The PRX loader stores a process-local loaded flag, does not expose
  the module ID or unload lifecycle, and writes a relative file
  without truncation. No application may invoke it in current form.
- Finish trampoline writes its sentinel in a jump delay slot;
  a sentinel is not proof of completed system-handler return.
  Inspect compiler-generated worker frame/calls before using it.
  Need confirmed system-handler idle independently.
- Mapper selection checks a single witness word, not full image
  identity; no Go/ARK-5 evidence.

A successful partial link is not a full native executable or a
hardware run. If lifecycle cannot be established through an audited
MIST extension, evaluate a separately bounded reset-based experiment
in an isolated session rather than pretending coexistence is proven.
CI pending.


## Explicit callback epilogue and upstream bridge build

01d4265 passed all three jobs on push 46600252461 and PR
46600262440. Actual disassembly in job 142479403184 shows the
worker's 24-byte stack frame, restored ra and tail jump to
meMistFinish with sp restored in its delay slot. Upstream finish
writes the sentinel in the jump delay slot, so sentinel alone
still does not prove system-handler idle.

Remove dependence on compiler tail-call optimization: the native
entry is now an explicit assembly wrapper around the ordinary C
compute/cache routine, restoring ra and the stack before the tail
jump to the original MIST finish routine. Preserve normal return
from the C routine. CI compiles and logs both objects. This verifies
the intended local frame handling, not the firmware continuation ABI.

Extend the build to construct the pinned upstream unmodified kernel
PRX using its own CMake project, generate its original import stubs
and embed its bytes, then resolve kCall_2/3 and embedded_kcall
symbols in a second relocatable link. Do not upload or run the PRX.
No EBOOT, no firmware access, no privileged calls executed. SDK
imports remain unresolved at this stage. The upstream module exposes
general kernel-call entry points; its mere compilation does not
qualify its use. Exclusive DMA ownership, safe bounded polling,
original-entry readback, module unloading, exact image identity and
independent system-handler idle remain open. No new executable is
safe to deploy on Go yet. CI pending.


## Import generation correction and final ELF link gate

5efb9eb: host and ordinary PSP passed; native CI failed on push
46600677882 and PR 46600683102. Job 142480820407 shows successful
partial link, explicit worker entry assembly and successful upstream
kcall_prx build (including PRX generation). Failure afterward:
"Error, couldn't open file kcall.S for writing".
PSPSDK psp-build-exports -s writes one .S per exported library into
the current directory (see tools/psp-build-exports.c, function
build_stubs_output_lib), not stdout. Run it within the writable
temporary build directory, verify both generated stubs; source
remains read-only.

Extend build-only CI with a final SDK-linked ELF (inert main, no PBP
packaging or deployment). Verify actual MIST, generated bridge imports,
embedded PRX bytes and PSP SDK symbols link; no claim that kernel
imports are callable by a user-mode app. The final ELF is intentionally
not a benchmark or native execution test. No executable artifacts
uploaded. CI pending.

Lifecycle gate remains unresolved: before actual execution, need a
firmware-specific bounded transport with positive ownership/idle
evidence and verified restore. Do not keep adding link layers once
this gate is green. Next task must address hardware qualification
and a real bounded isolated proof, or explicitly stop if upstream
cannot provide the required lifecycle. No change to existing PSPPerf
EBOOTs or PSX-P.


## Physical qualification diagnostic — first deployable candidate

80308e1 passed all three jobs on push 46601121890 and PR
46601128244, including final inert SDK ELF link. Stop adding link
layers. Build a separate, private opt-in PSPPerfMEQual application
with a minimal fixed-purpose diagnostic PRX (no MIST linked).
The kernel module reports sceKernelGetModel, sceKernelDevkitVersion;
only model 4 and 0x06060110 admit a single fixed read of the witness
word documented in mcidclan custom-core 0668e97 me-core-mapper.h.
Record before attempting the read, classify the returned word, and
record completion. Witness is not a full ME image identity or
evidence of safe MIST operation. Unknown values do not qualify.
The read may fault on unexpected mappings despite the model gate;
this is explicitly experimental. No arbitrary read/write or generic
kernel-call exports, no hardware register writes, no ME initialization,
no module-load bypass, no flash or permanent plugins. The launcher
uses normal module load/start/stop/unload and records actual returns.
If rejected by CFW, report failure, do not bypass restrictions.
No worker, no injected code, no DMA modifications.

After CI passes, build on PC with Bash/WSL:
`bash tools/build_me_qual_local.sh local-builds/me-qual-01`.
Copy the produced PSPPerfMEQual folder to PSP/GAME on ms0 or ef0.
Do not place it inside the emulator. Keep PROVENANCE.TXT on PC.
Cold reboot PSP, no other media homebrew, run once, confirm with CROSS,
exit with CIRCLE after results. Retrieve MEQUAL.TXT and MEQUAL-K.TXT
(if present). The app refuses to overwrite an existing report.
If hang, do not keep trying; full power-off/reboot, recover the report.
A successful probe qualifies only these observed reads and module
lifecycle, not MIST initialization, idle proof or restoration.
Both binaries generated locally, no CI distribution. CI pending.


## Windows CRLF build correction

a5efe7c passed all three jobs on push 46601754367 and PR
46601761354. Local Windows PowerShell build failed before compilation:
`set: line 4: illegal option -`. Shell tracing showed a carriage
return after -eu. The committed script contains LF, but the Windows
working tree and even the local Git archive retained CRLF. Explicit
LF attributes now cover scripts and native source/build inputs.
Use a fresh scratch export, with Git core.autocrlf=false and
core.eol=lf, and verify the actual input bytes before Docker execution.
Do not install incomplete/stale outputs. No runtime source change.
