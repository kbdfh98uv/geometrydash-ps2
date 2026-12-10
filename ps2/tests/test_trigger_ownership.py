#!/usr/bin/env python3
"""Host fault injection for production GD 2.0 trigger loading functions."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    source = (ROOT / "source/triggers_v2.c").read_text()
    start = source.index("#define MAX_GROUP   1000")
    end = source.index("/* ---- group state", start)
    harness = (ROOT / "ps2/tests/trigger_ownership_harness.c").read_text()
    program = harness.replace("/* TRIGGER_LOADING */", source[start:end])
    with tempfile.TemporaryDirectory(prefix="gd-trigger-ownership-") as tmp:
        c = Path(tmp) / "test.c"
        exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
        c.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-Wno-unused-variable", str(c), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
