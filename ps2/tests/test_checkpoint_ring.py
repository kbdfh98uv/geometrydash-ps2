#!/usr/bin/env python3
"""Exercise production checkpoint ring and snapshot failure paths on host."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/practice.c").read_text()
    a = src.index("typedef struct CheckpointData")
    z = src.index("void start_practice_mode()", a)
    h = (ROOT / "ps2/tests/checkpoint_ring_harness.c").read_text()
    program = h.replace("/* PRODUCTION_RING */", src[a:z])
    with tempfile.TemporaryDirectory(prefix="gdps2-checkpoints-") as tmp:
        test = Path(tmp) / "test.c"
        exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
        test.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(test), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
