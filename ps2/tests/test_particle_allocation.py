#!/usr/bin/env python3
"""Fault-inject the production particle allocation and initialization on host."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/particles/particles.c").read_text()
    hdr = (ROOT / "source/particles/particles.h").read_text()
    a = hdr.index("typedef struct {")
    z = hdr.index("} ParticleSystem;", a) + len("} ParticleSystem;")
    c = src.index("static float* alloc_array(")
    d = src.index("void drawParticleSystem(", c)
    harness = (ROOT / "ps2/tests/particle_allocation_harness.c").read_text()
    program = harness.replace("/* PARTICLE_TYPES */", hdr[a:z]).replace("/* PRODUCTION_ALLOCATOR */", src[c:d])
    with tempfile.TemporaryDirectory(prefix="gdps2-particles-") as tmp:
        test = Path(tmp) / "test.c"
        exe = Path(tmp) / ("test.exe" if os.name == "nt" else "test")
        test.write_text(program)
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(test), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

if __name__ == "__main__":
    main()
