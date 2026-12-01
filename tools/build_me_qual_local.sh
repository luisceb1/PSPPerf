#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Local private diagnostic build; no binary distribution.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
[[ -z "$(git status --porcelain --untracked-files=no)" ]]
commit="$(git rev-parse HEAD)"
mkdir -p local-builds
out="${1:-local-builds/me-qual-$(date -u +%Y%m%dT%H%M%SZ)}"
mkdir "$out"
out="$(cd "$out" && pwd -P)"
mkdir "$out/source"
git archive "$commit" | tar -x -C "$out/source"
image="$(cat "$out/source/build/pspdev-image.txt")"
[[ "$image" =~ ^pspdev/pspdev@sha256:[0-9a-f]{64}$ ]]
docker pull --platform linux/amd64 "$image"
printf 'commit=%s\nimage=%s\n' "$commit" "$image" > "$out/PROVENANCE.TXT"
docker image inspect --format 'image_id={{.Id}}' "$image" >> "$out/PROVENANCE.TXT"
docker run --rm --platform linux/amd64 "$image" psp-gcc --version >> "$out/PROVENANCE.TXT"
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -v "$out/source:/source" -w /source "$image" sh tools/build_me_qual_native.sh /source/experiments/me-qual 2>&1 | tee "$out/build.log"
mkdir "$out/PSPPerfMEQual"
cp "$out/source/experiments/me-qual/EBOOT.PBP" "$out/source/experiments/me-qual/mequal.prx" "$out/PSPPerfMEQual/"
(cd "$out/PSPPerfMEQual" && sha256sum EBOOT.PBP mequal.prx) >> "$out/PROVENANCE.TXT"
cat "$out/PROVENANCE.TXT"
