#!/usr/bin/env python3
"""Decompress the committed SingleStepTests MOO corpus into the build tree.

The upstream corpus is stored as one gzip-compressed MOO file per opcode. The
test runner links no zlib dependency, so CMake extracts the files once into the
build directory with Python's standard gzip module.
"""

from __future__ import annotations

import gzip
import sys
from pathlib import Path


def main() -> int:
    if len(sys.argv) != 3:
        print("usage: extract_moo.py <source-dir> <destination-dir>", file=sys.stderr)
        return 2

    source = Path(sys.argv[1])
    destination = Path(sys.argv[2])
    destination.mkdir(parents=True, exist_ok=True)

    archives = sorted(source.glob("*.MOO.gz"))
    if not archives:
        print(f"no .MOO.gz files in {source}", file=sys.stderr)
        return 1

    extracted = 0
    for archive in archives:
        target = destination / archive.name[: -len(".gz")]
        if target.exists() and target.stat().st_mtime >= archive.stat().st_mtime:
            continue
        with gzip.open(archive, "rb") as stream:
            target.write_bytes(stream.read())
        extracted += 1

    print(f"MOO corpus: {len(archives)} files, {extracted} extracted into {destination}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
