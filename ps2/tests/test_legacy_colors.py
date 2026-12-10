#!/usr/bin/env python3
"""Test production legacy color parsing and owned metadata on a host."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/level_loading.c").read_text()
    hdr = (ROOT / "source/level_loading.h").read_text()
    a = hdr.index("typedef struct {\n    int fromRed;")
    b = hdr.index("} GDColorChannel;", a) + len("} GDColorChannel;")
    c = src.index("void free_string_array(")
    d = src.index("GDValueType get_value_type_for_key(", c)
    harness = (ROOT / "ps2/tests/legacy_color_harness.c").read_text()
    program = harness.replace("/* COLOR_TYPE */", hdr[a:b]).replace("/* PRODUCTION_COLORS */", src[c:d])
    with tempfile.TemporaryDirectory(prefix="gdps2-legacy-colors-") as tmp:
        tmp = Path(tmp)
        test = tmp / "test.c"
        exe = tmp / ("test.exe" if os.name == "nt" else "test")
        test.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", "-I"+str(ROOT/"source"), str(test), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
