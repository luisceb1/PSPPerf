# PSPPerf object-only relink kit (experimental)

This kit is build evidence, not a cleared binary release. The original PSPPerf
source and unlinked project objects are MIT. The separately supplied pthread
source retains upstream notices and licensing; the upstream README says the
library as a whole is LGPLv2 or later, and COPYING.LIB contains LGPL 2.1.

## Contents

- Makefile, source object files and their SHA-256 checksums: the exact
  application objects from the original CI build; no linked EBOOT in this kit.
- PSPPerf-source.tar.gz: exact checked-out project source.
- pthread-source.tar.gz: exact corresponding upstream source at
  97fe4ce006b420894f2bcaeb530d1f1f53111fc2, including upstream makefiles and notices.
- build-manifest.json: original binary identity and SDK provenance.
- build/pspdev-image.txt and pthread-revision.txt: exact build inputs.
- relinked.map and relink-evidence.txt: CI proof of successful separate relinking.

## Relink with a user-modified library (Linux or WSL2)

Extract the kit into a fresh working directory. Keep the original documents
and check the object hashes before use. Install Docker with linux/amd64 support.

```sh
sha256sum -c objects.sha256
tar -xzf pthread-source.tar.gz
# Edit the extracted pthread-embedded source if desired.
image="$(cat build/pspdev-image.txt)"
docker run --rm --platform linux/amd64 -v "$PWD:/kit" -w /kit "$image" sh -ec '
  make -C pthread-embedded/platform/psp clean
  make -C pthread-embedded/platform/psp
  make PSPPERF_PTHREAD_DIR=/kit/pthread-embedded/platform/psp
  sha256sum -c objects.sha256
  grep -F "/kit/pthread-embedded/platform/psp/libpthread.a(" PSPPerf.map
'
```

This should produce EBOOT.PBP without recompiling the application objects. Use a
fresh kit for every attempt so a stale ELF/EBOOT cannot satisfy make. The linker
map must show the replacement archive, not the SDK's original libpthread.a.
The kit does not overwrite any installed SDK files. The replacement library
must remain ABI-compatible with the SDK headers and glue. If changing the ABI,
recompile the application and affected glue from matching sources instead.
No restriction on debugging or reverse engineering of modifications is imposed
by PSPPerf's MIT license.

CI verifies object hashes before and after relinking, the replacement archive
path in the linker map, and successful PBP generation. It does not prove
bit-identical builds, physical execution, or complete legal clearance.

## Remaining release gate

Review per-file notices of all linked SDK/runtime members and complete applicable
source and license obligations for the actual distributed combination. In
particular, preserve LGPL and applicable MIT patch notices for pthread and
supply the GCC runtime library exception/license texts if applicable. Include
corresponding source and sufficient relinking materials alongside any future
released binary. No binary upload is enabled by this kit.
