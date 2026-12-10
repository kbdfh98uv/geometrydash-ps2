#!/usr/bin/env python3
"""Fault-inject the actual loader allocation/ownership functions on a host.

Extract only the production functions under test; stub the renderer, level
parser, and I/O boundaries. This does not emulate PS2 or certify rendering.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def between(text, start, end):
    first = text.index(start)
    return text[first:text.index(end, first)]

def main():
    src = (ROOT / "source/level_loading.c").read_text()
    hdr = (ROOT / "source/level_loading.h").read_text()
    obj = between(hdr, "typedef struct {\n    int count;", "} ObjectsArray;") + "} ObjectsArray;\n"
    alloc = between(src, "void free_arrays()", "int compare_coins(")
    load = between(src, "int load_level(char *path)", "void reload_level()")
    decode = between(src, "char *decompress_level(char *data)", "char **split_string(")
    decode = decode.replace("char *decompress_level(", "char *production_decompress_level(", 1)
    harness = (ROOT / "ps2/tests/level_ownership_harness.c").read_text()
    program = harness.replace("/* OBJECTS_TYPE */", obj).replace("/* ALLOCATION_FUNCTIONS */", alloc).replace("/* LOAD_FUNCTION */", load).replace("/* DECODE_FUNCTION */", decode)
    with tempfile.TemporaryDirectory(prefix="gd-level-ownership-") as tmp:
        srcfile = Path(tmp) / "test.c"
        exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
        srcfile.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(srcfile), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
