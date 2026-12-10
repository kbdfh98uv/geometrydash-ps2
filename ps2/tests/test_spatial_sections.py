#!/usr/bin/env python3
"""Host fault injection of the production spatial-section implementation."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/level_loading.c").read_text()
    header = (ROOT / "source/level_loading.h").read_text()
    start = src.index("static inline unsigned int section_hash_func(")
    stop = src.index("char *read_file(", start)
    a = header.index("typedef struct Section")
    z = header.index("} Section;", a) + len("} Section;")
    harness = (ROOT / "ps2/tests/spatial_section_harness.c").read_text()
    program = harness.replace("/* SECTION_TYPE */", header[a:z]).replace("/* PRODUCTION_SECTIONS */", src[start:stop])
    with tempfile.TemporaryDirectory(prefix="gdps2-sections-") as tmp:
        tmp = Path(tmp)
        c = tmp / "test.c"
        exe = tmp / ("test.exe" if os.name == "nt" else "test")
        c.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(c), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
