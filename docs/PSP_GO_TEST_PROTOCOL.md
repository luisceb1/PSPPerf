# PSPPerf 0.6 RC1 — physical test protocol

Target: PSP Go, 6.61 ARK-5 CIPL (record exact firmware actually displayed).
This is an opt-in experimental user-mode program, not a firmware modification.
No public binary release or native Media Engine work is included.

## 1. Build on Windows (Docker Desktop + WSL2)

Open Docker Desktop and a Bash/WSL terminal. Install Git and Python 3 if
needed. Work in a fresh checkout; do not reuse a previous EBOOT.

```sh
git clone https://github.com/luisceb1/PSPPerf.git
cd PSPPerf
git checkout --detach 67999e1b9912369ed23145c4e5673675a9d3f77c
bash tools/build_local.sh local-builds/0.6-rc1
```

Use the fixed RC1 commit for the first physical campaign; subsequent research-library work on main is intentionally separate. The directory must not already exist. The script builds only tracked Git
source in a fresh output directory, pins the SDK image and records the
compiler, image, commit/tree and EBOOT SHA-256. It retains build.log,
PSPPerf.map, build-manifest.json and SDK notices. Local builds are explicitly
labelled local, not CI builds. The build output is not redistributed.

## 2. First smoke test (no storage fixture)

- Use a charged PSP with stable power and no active game, music or download.
- Copy only the new EBOOT.PBP into a new PSP/GAME/PSPPerf/ folder on internal
  storage (PSP Go ef0:). Do not alter flash, firmware or existing game folders.
- Do not place PSPPERF.BIN in this first run.
- Launch from the XMB. Allow the tests to finish; the program may be quiet
  during VFPU/audio/GE tests. The audio benchmark submits silence deliberately.
- Wait for 'Saved PSPPERF.CSV' and press CROSS to exit. If it hangs or the
  device reboots, record the last screen/phase and preserve whatever CSV exists.
  Do not repeatedly force the same failing test.
- Connect USB and copy PSPPERF.CSV to a new PC directory before running again.
  The program overwrites its prior CSV. Look in the application folder first;
  if absent, locate it on the mounted storage before retrying.

The expected successful mandatory count is 301 measurement rows, plus one
storage skip marker. A full run with the optional fixture has 357 measurement
rows. The header and skip/failure markers are not valid measurements.

## 3. Archive each run immediately

Example for the first internal-storage run (adapt actual power/firmware):

```sh
python3 -m tools.archive_session /path/to/PSPPERF.CSV local-builds/0.6-rc1/EBOOT.PBP \
  --build-manifest local-builds/0.6-rc1/build-manifest.json \
  --profile audio-v1 --environment hardware --device-id go-01 \
  --model "PSP Go" --firmware "6.61 ARK-5 CIPL" --storage internal --power battery
```

Use a stable invented device ID, not a serial number. Keep the exact EBOOT and
manifest on the PC. The tool checks hashes but cannot prove hardware execution.
Preserve partial or failed sessions; if a malformed header prevents archiving,
retain the original CSV/manual notes separately. Note plugins, clock settings,
battery level, approximate ambient conditions and unexpected behavior in an
operator log, and keep them constant for like-for-like runs.

## 4. Controlled campaign

Start only after a successful smoke test. Run at least three independent
complete sessions per configuration; exit and relaunch between runs, copying
each CSV before the next. Keep power and background conditions fixed.

| Stage | Configuration | Complete sessions |
|---|---|---:|
| A | Internal, actual default CPU/bus, no storage fixture | 3 |
| B | Internal, 333/166 if supported by existing CFW settings, no fixture | 3 |
| C | Internal, same verified clocks as B, with fixture | 3 |
| D | External, same verified clocks as C, identical fixture | 3 |

Do not assume 222/111 or 333/166 from menu labels; CSV reports observed clocks.
If A already uses 333/166, do not count A and B as different configurations.
Do not change firmware or install plugins to force clocks. If the console is
not stable, stop the campaign and investigate instead of treating errors as
performance measurements.

Generate the input on the PC once:

```sh
python3 -m tools.make_storage_fixture PSPPERF.BIN
```

Copy this exact 16 MiB file beside EBOOT only for C/D. It is read-only in the
benchmark. Add `--storage-input PSPPERF.BIN` to the archive command and use
`--storage external` for D. Compare file hashes if copying between media.
Do not use a commercial game or original personal file.

## 5. Review

```sh
python3 -m tools.analyze_sessions sessions --output multi-report.json
```

Examine excluded sessions and missing/errors first. Verify the build hash,
clock consistency and all ten paired comparisons. Three sessions is a minimum
descriptive gate, not proof of statistical significance. No cross-clock,
cross-device or cross-build speedup is inferred automatically. Do not integrate
kernels into PSX-P until mathematical correctness and paired physical data are
confirmed. Share original CSVs, build manifest and operator log for review;
avoid sharing serial numbers or unrelated personal files.

## 6. Release gates

- Native execution and correctness on PSP Go not yet established.
- GE recovery on abnormal driver status remains a documented open risk.
- Binary distribution remains on hold pending complete third-party notice and
  redistribution review; source and CI diagnostic/relink evidence remain available.
