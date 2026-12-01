#!/bin/sh
# SPDX-License-Identifier: MIT
# Run in a writable copy of the experiment, inside the pinned PSP SDK.
set -eu
cd "$1"
sdk="$(psp-config --pspsdk-path)"
psp-build-exports -b exports.exp > exports.c
psp-gcc -Os -G0 -Wall -Wextra -Werror -std=gnu99 -I"$sdk/include" -c kernel.c -o kernel.o
psp-gcc -Os -G0 -I"$sdk/include" -c exports.c -o exports.o
psp-gcc -nostartfiles -Wl,-q,-T"$sdk/lib/linkfile.prx",-zmax-page-size=128 \
  -L"$sdk/lib" kernel.o exports.o -lpspkernel -o mequal.elf
psp-prxgen mequal.elf mequal.prx
psp-fixup-imports mequal.prx
make
test -s EBOOT.PBP
test -s mequal.prx
psp-nm mequal.elf | grep -E ' T module_start$'
psp-nm mequal.elf | grep -E ' T module_stop$'
sha256sum EBOOT.PBP mequal.prx
