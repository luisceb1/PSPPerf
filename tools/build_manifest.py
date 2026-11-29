#!/usr/bin/env python3
"""Produce/check an unsigned build manifest for an exact EBOOT."""
import argparse
import hashlib
import json
import re
import subprocess
from pathlib import Path

SHA = r"[0-9a-f]{40}"
DIGEST = r"sha256:[0-9a-f]{64}"
IMAGE = r"pspdev/pspdev@" + DIGEST

def validate(manifest, binary):
    if not isinstance(manifest, dict) or manifest.get("schema") != 1:
        raise ValueError("unsupported build manifest")
    for key, pattern in (("commit", SHA), ("tree", SHA), ("sdk_image", IMAGE),
                         ("image_id", DIGEST)):
        if not isinstance(manifest.get(key), str) or not re.fullmatch(pattern, manifest[key]):
            raise ValueError("invalid build manifest field: " + key)
    if manifest.get("platform") != "linux/amd64":
        raise ValueError("unexpected build platform")
    if not isinstance(manifest.get("compiler"), str) or not manifest["compiler"].strip():
        raise ValueError("missing compiler version")
    if manifest.get("eboot_sha256") != hashlib.sha256(binary).hexdigest():
        raise ValueError("EBOOT hash differs from build manifest")
    if manifest.get("eboot_bytes") != len(binary):
        raise ValueError("EBOOT size differs from build manifest")
    return manifest

def git(*args):
    return subprocess.check_output(["git", *args], text=True).strip()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--eboot", required=True)
    p.add_argument("--image", required=True)
    p.add_argument("--image-id", required=True)
    p.add_argument("--compiler-file", required=True)
    p.add_argument("--run-url", required=True)
    p.add_argument("--run-attempt", required=True)
    p.add_argument("--output", required=True)
    a = p.parse_args()
    # Untracked outputs are expected, tracked source modifications are not.
    if git("status", "--porcelain", "--untracked-files=no"):
        raise ValueError("tracked source changed during build")
    binary = Path(a.eboot).read_bytes()
    manifest = dict(schema=1, commit=git("rev-parse", "HEAD"),
                    tree=git("rev-parse", "HEAD^{tree}"), sdk_image=a.image,
                    image_id=a.image_id, platform="linux/amd64",
                    compiler=Path(a.compiler_file).read_text().strip(),
                    run_url=a.run_url, run_attempt=a.run_attempt,
                    eboot_sha256=hashlib.sha256(binary).hexdigest(),
                    eboot_bytes=len(binary))
    validate(manifest, binary)
    Path(a.output).write_text(json.dumps(manifest, indent=2)+"\n", encoding="utf-8")

if __name__ == "__main__":
    main()
