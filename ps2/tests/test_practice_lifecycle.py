#!/usr/bin/env python3
"""Host test for production practice snapshot teardown and music behavior."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/practice.c").read_text()
    start = src.index("void clear_practice_mode()")
    end = src.index("void handle_auto_checkpoints(", start)
    harness = (ROOT / "ps2/tests/practice_lifecycle_harness.c").read_text()
    program = harness.replace("/* PRODUCTION_LIFECYCLE */", src[start:end])
    with tempfile.TemporaryDirectory(prefix="gdps2-practice-") as tmp:
        tmp = Path(tmp)
        test = tmp / "test.c"
        exe = tmp / ("test.exe" if os.name == "nt" else "test")
        test.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(test), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
