#!/bin/sh
# SPDX-License-Identifier: MIT
# Cross-compile pinned MIST implementation and link a relocatable object.
# No execution, PRX construction, SDK install, firmware access or EBOOT.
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
psp-gcc -nostdlib -r -o "$out/me-research.o" \
    "$out/adapter.o" "$out/exchange.o" "$out/session.o" \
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
psp-objdump -dr "$out/adapter.o"
psp-objdump -dr "$out/mist.o" | sed -n '/<meMistFinish>:/,/^$/p'
echo "PASS partial MIST link; privilege bridge intentionally unresolved"
