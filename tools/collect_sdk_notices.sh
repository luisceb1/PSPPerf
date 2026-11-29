#!/bin/sh
# Run inside the pinned PSPDEV container from the repository root.
set -eu
: "${PSPDEV:?missing SDK installation}"
mkdir -p sdk-notices/target sdk-notices/host
cp "$PSPDEV/build.txt" sdk-notices/build.txt
cp -R "$PSPDEV/psp/share/licenses/." sdk-notices/target/
if [ -d "$PSPDEV/share/licenses" ]; then
    cp -R "$PSPDEV/share/licenses/." sdk-notices/host/
fi
test -s sdk-notices/target/pspsdk/LICENSE
test -s sdk-notices/target/newlib/COPYING.NEWLIB
grep -E '^(pspsdk|gcc|newlib|pthread[^ ]*) [0-9a-f]{40} ' sdk-notices/build.txt
