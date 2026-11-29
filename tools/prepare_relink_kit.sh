#!/bin/sh
# Assemble source and original, unlinked PSPPerf objects. No EBOOT is copied.
set -eu
pthread=${1:?path to exact pthread source checkout}
kit=${2:?new output directory}
expected=$(cat build/pthread-revision.txt)
test "$(git -C "$pthread" rev-parse HEAD)" = "$expected"
test -z "$(git -C "$pthread" status --porcelain)"
test -z "$(git status --porcelain --untracked-files=no)"
mkdir "$kit"
mkdir "$kit/src" "$kit/build"
cp Makefile LICENSE build-manifest.json "$kit/"
cp build/pspdev-image.txt build/pthread-revision.txt "$kit/build/"
cp docs/RELINK.md "$kit/README.md"
cp src/*.o "$kit/src/"
git archive --format=tar.gz --prefix=PSPPerf/ HEAD > "$kit/PSPPerf-source.tar.gz"
git -C "$pthread" archive --format=tar.gz --prefix=pthread-embedded/ HEAD > "$kit/pthread-source.tar.gz"
test -s "$kit/pthread-source.tar.gz"
(cd "$kit" && sha256sum src/*.o > objects.sha256)
