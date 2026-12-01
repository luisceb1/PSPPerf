#!/bin/sh
# SPDX-License-Identifier: MIT
# Cross-compile pinned MIST implementation and link a relocatable object.
# Build-only research: no execution, SDK install, firmware access or EBOOT.
set -eu
sdk="$(psp-config --pspsdk-path)"
test -f "$sdk/include/pspkernel.h"
test -f /source/.me-mist/LICENSE.md
test -f /source/.me-core/LICENSE.md
out="$(mktemp -d)"
trap 'rm -rf "$out"' EXIT
cd /source
# Dependency code belongs to mcidclan (MIT). Do not alter the sources.
# Treat dependency headers as system headers; vendor warnings are shown
# but only PSPPerf-owned compilation is subject to -Werror.
compile_vendor() {
    psp-gcc -std=gnu99 -Os -G0 -fno-pic -Wall -Wextra \
        -include stdbool.h -isystem "$sdk/include" -isystem /source/.me-includes \
        -DPRX_FREE=0 -c "$1" -o "$2"
}
compile_vendor .me-mist/me-mist.c "$out/mist.o"
compile_vendor .me-mist/me-mist-kcall.c "$out/kcall.o"
compile_vendor .me-mist/me-mist-utils.c "$out/utils.o"
compile_vendor .me-core/me-core-mapping.c "$out/mapping.o"
psp-gcc -std=gnu99 -O2 -G0 -fno-pic -ffreestanding -fno-builtin \
    -Wall -Wextra -Werror -isystem "$sdk/include" -isystem /source/.me-includes \
    -Isrc -c experiments/me-native/mist_adapter.c -o "$out/adapter.o"
psp-gcc -std=gnu99 -O2 -G0 -fno-pic -Wall -Wextra -Werror -Isrc \
    -c src/me_exchange.c -o "$out/exchange.o"
psp-gcc -std=gnu99 -O2 -G0 -fno-pic -Wall -Wextra -Werror -Isrc \
    -c src/me_session.c -o "$out/session.o"
psp-gcc -G0 -fno-pic -c experiments/me-native/mist_entry.S -o "$out/entry.o"
psp-gcc -nostdlib -r -o "$out/me-research.o" \
    "$out/entry.o" "$out/adapter.o" "$out/exchange.o" "$out/session.o" \
    "$out/mist.o" "$out/kcall.o" "$out/utils.o" "$out/mapping.o"
psp-nm "$out/me-research.o" > "$out/symbols.txt"
psp-nm -u "$out/me-research.o" > "$out/unresolved.txt"
cat "$out/unresolved.txt"
for symbol in pspperf_mist_worker pspperf_mist_submit pspperf_mist_collect \
              meMistInit meMistTrigger meMistFinish meMistWait meMistInjectSyscall \
              meMistCall me_prepare me_collect me_session_open me_session_close; do
    grep -E " [Tt] $symbol$" "$out/symbols.txt"
done
grep -E ' [Dd] meCoreSystemTable$' "$out/symbols.txt"
# These are deliberately unresolved: actual privileged bridge and
# generated PRX payload are not yet built or linked.
for symbol in kCall_2 kCall_3 embedded_kcall embedded_kcall_len; do
    grep -E " U $symbol$" "$out/unresolved.txt"
done
# No accidental unresolved job/transport symbols in this partial link.
if grep -E ' U (meMist|meCore|me_session_|me_worker_|pspperf_mist_|me_prepare$|me_begin$|me_collect$|me_quarantine$|me_release$)' "$out/unresolved.txt"; then
    echo "Unexpected missing research symbol" >&2
    exit 1
fi
psp-size "$out/me-research.o"
# Inspect the actual worker and finish trampoline, including calls,
# frame allocation and delay slots. Log the disassembly for review.
# This is evidence for a later ABI audit, not an automatic safety claim.
psp-objdump -dr "$out/entry.o"
psp-objdump -dr "$out/adapter.o"
psp-objdump -dr "$out/mist.o" | sed -n '/<meMistFinish>:/,/^$/p'
echo "PASS partial MIST link; privilege bridge intentionally unresolved"

# Build the original upstream kernel module and import stubs, without
# loading or executing any of them. Use the same exported declarations
# as upstream's CMake build; no local changes to the dependency.
cmake -S /source/.me-mist/kernel -B "$out/prx-build" -DUSE_PRX_COMPRESSION=OFF
cmake --build "$out/prx-build" --target kcall_prx
prx="$out/prx-build/kcall.prx"
test -s "$prx"
(cd "$out" && psp-build-exports -s /source/.me-mist/kernel/exports.exp)
test -s "$out/kcall.S"
grep -E "STUB_FUNC.*kCall_2" "$out/kcall.S"
grep -E "STUB_FUNC.*kCall_3" "$out/kcall.S"
psp-gcc -G0 -fno-pic -isystem "$sdk/include" -c "$out/kcall.S" -o "$out/imports.o"
# Reproduce upstream byte embedding with an ordinary byte array.
{
    printf 'unsigned char embedded_kcall[] = {\n'
    od -An -v -tu1 "$prx" | awk '{for(i=1;i<=NF;i++)printf "%s,",$i; print ""}'
    printf '};\nunsigned int embedded_kcall_len = sizeof(embedded_kcall);\n'
} > "$out/embedded.c"
psp-gcc -G0 -fno-pic -c "$out/embedded.c" -o "$out/embedded.o"
psp-gcc -nostdlib -r -o "$out/me-with-bridge.o" "$out/me-research.o" "$out/imports.o" "$out/embedded.o"
psp-nm "$out/me-with-bridge.o" > "$out/bridge-symbols.txt"
psp-nm -u "$out/me-with-bridge.o" > "$out/bridge-unresolved.txt"
cat "$out/bridge-unresolved.txt"
for symbol in kCall_2 kCall_3 embedded_kcall embedded_kcall_len; do
    grep -E " [TtDdRr] $symbol$" "$out/bridge-symbols.txt"
    if grep -E " U $symbol$" "$out/bridge-unresolved.txt"; then exit 1; fi
done
sha256sum "$prx"
psp-size "$out/me-with-bridge.o"
echo "PASS upstream bridge PRX built and import/embedded symbols resolved; no executable or runtime"

# Final ELF link gate, with SDK imports and the actual generated stubs.
# A deliberately inert main ensures there is no executable test path.
# Do not create a PBP, publish an executable, or run this ELF.
cp /source/experiments/me-native/link_probe.c "$out/link_probe.c"
cp /source/experiments/me-native/link_probe.mk "$out/Makefile"
make -C "$out" PSPPerfMELink.elf
test -s "$out/PSPPerfMELink.elf"
psp-nm "$out/PSPPerfMELink.elf" > "$out/final-symbols.txt"
for symbol in main pspperf_mist_worker pspperf_mist_submit pspperf_mist_collect meMistInit meMistFinish kCall_2 kCall_3 embedded_kcall; do
    grep -E " [TtDdRr] $symbol$" "$out/final-symbols.txt"
done
psp-nm -u "$out/PSPPerfMELink.elf" > "$out/final-unresolved.txt"
cat "$out/final-unresolved.txt"
if grep -E ' U (meMist|meCore|me_session_|me_worker_|pspperf_mist_|kCall_|embedded_kcall|sceKernel|sceIo|pspSdkLoadStartModule)' "$out/final-unresolved.txt"; then
    echo "Unexpected unresolved ME/SDK symbol in final ELF" >&2
    exit 1
fi
psp-size "$out/PSPPerfMELink.elf"
echo "PASS build-only ELF link with actual MIST bridge and SDK imports"
