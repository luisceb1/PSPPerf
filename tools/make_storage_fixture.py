#!/usr/bin/env python3
"""Create a deterministic 16 MiB read-only benchmark fixture on the PC."""
import argparse
import hashlib
from pathlib import Path

SIZE = 16 * 1024 * 1024
SEED = b"PSPPerf storage fixture v1"

def create(path):
    data = hashlib.shake_256(SEED).digest(SIZE)
    with Path(path).open("xb") as f:
        f.write(data)
    return hashlib.sha256(data).hexdigest()

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("path")
    a = p.parse_args()
    print(f"{create(a.path)}  {a.path}")

if __name__ == "__main__":
    main()
