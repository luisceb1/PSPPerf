#!/usr/bin/env bash
# Create a personal hardware-test build from the exact tracked Git source.
set -euo pipefail
cd "$(git rev-parse --show-toplevel)"
if [[ -n "$(git status --porcelain --untracked-files=no)" ]]; then
  echo "Commit or revert tracked changes before building." >&2
  exit 1
fi
mode="${2:-baseline}"
case "$mode" in baseline|pixels|unified) ;; *) echo "Unknown build mode: $mode" >&2; exit 1 ;; esac
commit="$(git rev-parse HEAD)"
mkdir -p local-builds
out="${1:-local-builds/$(date -u +%Y%m%dT%H%M%SZ)-${commit:0:12}}"
mkdir "$out" # refuse existing path; never overwrite a previous artifact
out="$(cd "$out" && pwd -P)"
mkdir "$out/source"
git archive "$commit" | tar -x -C "$out/source"
image="$(cat "$out/source/build/pspdev-image.txt")"
[[ "$image" =~ ^pspdev/pspdev@sha256:[0-9a-f]{64}$ ]]
docker pull --platform linux/amd64 "$image"
image_id="$(docker image inspect --format '{{.Id}}' "$image")"
docker run --rm --platform linux/amd64 "$image" psp-gcc --version > "$out/compiler.txt"
if [[ "$mode" = unified ]]; then
  docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -v "$out/source:/source" -w /source "$image" sh -ec '
    make -C accel BUILD_DIR=build-psp CC=psp-gcc AR=psp-gcc-ar CFLAGS="-O2 -G0 -Wall -Wextra -Werror -std=c99"
    make -C experiments/unified
  ' 2>&1 | tee "$out/build.log"
  artifact="$out/source/experiments/unified"
  map=PSPPerfUnified.map
elif [[ "$mode" = pixels ]]; then
  docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -v "$out/source:/source" -w /source "$image" sh -ec '
    make -C accel BUILD_DIR=build-psp CC=psp-gcc AR=psp-gcc-ar CFLAGS="-O2 -G0 -Wall -Wextra -Werror -std=c99"
    make -C experiments/pixels
  ' 2>&1 | tee "$out/build.log"
  artifact="$out/source/experiments/pixels"
  map=PSPPixel.map
else
  docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)" -v "$out/source:/source" -w /source "$image" make 2>&1 | tee "$out/build.log"
  artifact="$out/source"
  map=PSPPerf.map
fi
docker run --rm --platform linux/amd64 --user "$(id -u):$(id -g)"   -v "$out/source:/source" -w /source "$image" sh tools/collect_sdk_notices.sh
cp "$artifact/EBOOT.PBP" "$artifact/$map" "$out/"
cp -R "$out/source/sdk-notices" "$out/"
test "$(git rev-parse HEAD)" = "$commit"
python3 -m tools.build_manifest --eboot "$out/EBOOT.PBP" --image "$image"   --image-id "$image_id" --compiler-file "$out/compiler.txt" --local   --output "$out/build-manifest.json"
cat "$out/build-manifest.json"
printf '\nPersonal test build saved in %s\n' "$out"
