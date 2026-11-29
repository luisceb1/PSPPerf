# Third-party and license inventory — 2026-11-29

Status: source-level review and pinned-build evidence collection; **not final binary distribution clearance**.

## Project license

PSPPerf's original source is MIT under [LICENSE](../LICENSE). Preserve copyright and permission notices when reusing it; do not replace third-party notices with MIT. This is intentionally a permissive license for future independent acceleration kernels.

PSX-P Revival remains a separate project. Its [README](https://github.com/luisceb1/Psx-P/blob/main/README.md) and [dependency audit](https://github.com/luisceb1/Psx-P/blob/main/docs/DEPENDENCY_AUDIT.md) identify the PCSX-derived code as GPL-2.0-or-later. The MIT/Expat license is GPL-compatible ([FSF license list](https://www.gnu.org/licenses/license-list.html#Expat)); MIT code can be reused in a GPL-covered combined work with its notices retained, subject to that work's actual license and dependency obligations. This does not relicense standalone PSPPerf under GPL and does not clear the emulator's existing binary-distribution gates.

## Normal PSPPerf build

| Component | Role and licensing evidence | Action |
|---|---|---|
| PSPPerf | MIT, project source | Include LICENSE with binaries and source |
| PSPDEV | MIT build-environment scripts ([license](https://github.com/pspdev/pspdev/blob/master/LICENSE)) | Pin container digest; scripts are build tools, not automatically linked into EBOOT |
| PSPSDK | BSD-style root license ([license](https://github.com/pspdev/pspsdk/blob/master/LICENSE)); individual exceptions/notices may apply | Preserve exact installed license; inspect linked members including startup/glue, debug, GU, power and audio |
| Newlib | Multiple per-file notices ([COPYING.NEWLIB](https://github.com/pspdev/newlib/blob/master/COPYING.NEWLIB)) | Preserve exact installed notices; trace linked libc members to corresponding source |
| GCC runtime | Runtime objects may be GPL-3.0-or-later with GCC Runtime Library Exception; confirm exact file notices and eligible compilation, not merely compiler version ([exception](https://www.gnu.org/licenses/gcc-exception-3.1.html)) | Inspect libgcc and related linked objects; retain relevant license/exception texts |
| pthread-embedded / glue | Potential transitive runtime from PSPDEV; not assumed linked merely because installed ([toolchain inventory](https://github.com/pspdev/psptoolchain-allegrex)) | Check link map before determining obligations |
| Python tools | Standard library only; host-side scripts | Python interpreter not distributed in the EBOOT |
| GitHub Actions / Docker | Build infrastructure, not embedded by default | Record pinned SDK image; do not infer target license from tool license |

The workflow now collects the SDK installation's own build.txt and license directories from the pinned container, generates PSPPerf.map, and includes these with LICENSE, this document, EBOOT and build-manifest.json in the CI artifact. Installed notices can include unrelated components: presence does not prove linkage. Link map records archive member selection; review the exact source revisions, per-file exceptions, compiler runtime terms and any required notices/source offer before publishing a stable or experimental release binary. Do not infer that the SDK digest alone resolves licensing.

## Exact pinned-image revisions observed in CI #181

The [successful CI run](https://github.com/luisceb1/PSPPerf/actions/runs/46269809486) reports:

- PSPSDK: [6ef2b21dc440ef8d4125f000301faaa2a470975e](https://github.com/pspdev/pspsdk/tree/6ef2b21dc440ef8d4125f000301faaa2a470975e)
- Newlib: [09d1adaf18bdac953fc401deb3c04e41ae9ee510](https://github.com/pspdev/newlib/tree/09d1adaf18bdac953fc401deb3c04e41ae9ee510)
- GCC: [1a33997924916ff5a6f61b64179ff9c8921f46c6](https://github.com/pspdev/gcc/tree/1a33997924916ff5a6f61b64179ff9c8921f46c6)

The complete SDK build inventory is retained in the artifact. These are recorded by the SDK installation, not independently rebuilt from source.

## Future Media Engine candidates (not linked or vendored)

- libpspme: upstream [MIT license](https://github.com/pspdev/libpspme/blob/master/LICENSE) observed; pin a revision and inspect transitive obligations before import.
- Media Engine Safe Task: upstream README states MIT-compatible contributions, but a root LICENSE could not be retrieved; upstream also marks this repository unmaintained. Do not import on these findings alone.
- Media Engine Custom Core: upstream README states MIT-compatible contributions, but a root LICENSE could not be retrieved. No import, linking or binary distribution until the actual license and per-file notices are established.
- No Sony code, BIOS, commercial game data, third-party ME implementation or game assets are intentionally bundled in PSPPerf.

## Release checklist

1. Review linker map and build.txt in a successful pinned build; identify exact source revisions and archive members.
2. Preserve all relevant copyright/permission/exception notices with the distributed artifact and satisfy any applicable additional obligations.
3. Keep source available and record exact build revision. Do not imply experimental status exempts distribution obligations.
4. Resolve any unknown license before importing an external dependency. Keep experimental ME work distinct from the normal user-mode executable.
5. Hardware testing and performance validation remain separate gates. No measured acceleration claimed.
