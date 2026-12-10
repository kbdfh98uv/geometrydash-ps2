#!/usr/bin/env python3
"""Compare production level decompression against reference zlib on the host."""
import base64
import os
from pathlib import Path
import random
import re
import shlex
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]

def main():
    src = (ROOT / "source/level_loading.c").read_text()
    start = src.index("static bool get_uncompressed_size(")
    stop = src.index("char *get_metadata_value(", start)
    harness = (ROOT / "ps2/tests/compressed_level_harness.c").read_text()
    with tempfile.TemporaryDirectory(prefix="gdps2-zlib-") as tmp:
        tmp = Path(tmp)
        c = tmp / "test.c"
        exe = tmp / ("test.exe" if os.name == "nt" else "test")
        c.write_text(harness.replace("/* PRODUCTION_DECOMPRESS */", src[src.index("int b64_char("):stop]))
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(c), "-lz", "-o", str(exe)], check=True)
        inp, expected = tmp / "compressed", tmp / "expected"
        valid, invalid, original = 0, 0, 0
        def check(data, reference, encoded=False):
            nonlocal valid, invalid
            inp.write_bytes(data)
            if reference is None:
                arg = "-"
                invalid += 1
            else:
                expected.write_bytes(reference)
                arg = str(expected)
                valid += 1
            subprocess.run([str(exe), str(inp), arg] + (["base64"] if encoded else []), check=True, stdout=subprocess.DEVNULL, timeout=5)
        rng = random.Random(0x505332)
        for size in (0, 1, 4095, 4096, 4097, 8192, 65536, 262144):
            for raw in (b"A" * size, bytes(rng.randrange(256) for _ in range(size))):
                for window in (15, 31):
                    comp = zlib.compressobj(wbits=window)
                    data = comp.compress(raw) + comp.flush()
                    check(data, raw)
                    check(data[:-1], None)
        for bad in (b"", b"garbage", b"\x1f\x8b", b"\x78\x9c", b"\x00"*32):
            check(bad, None)
        comp = zlib.compressobj(zdict=b"custom dictionary")
        check(comp.compress(b"custom dictionary data") + comp.flush(), None)
        for path in sorted((ROOT / "romfs/main_levels").glob("*.gmd")):
            match = re.search(r"<k>k4</k>\s*<s>(.*?)</s>", path.read_text(), re.S)
            assert match, path
            payload = match[1]
            if ";" in payload:  # raw GMDs do not use this decoder
                continue
            data = base64.urlsafe_b64decode(payload + "=" * (-len(payload) % 4))
            reference = zlib.decompress(data, 47)
            # The actual C Base64 decoder now feeds the actual zlib reader,
            # with a guard byte at exactly the new maximum allocation.
            check(payload.encode(), reference, encoded=True)
            original += 1
            print(f"PASS original compressed level: {path.stem} ({len(reference)} bytes)", flush=True)
        assert original >= 18, "main level coverage regressed"
        print(f"PASS: {valid} byte-exact streams ({original} original levels), {invalid} rejected malformed streams")

if __name__ == "__main__":
    main()
