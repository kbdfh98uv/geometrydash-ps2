#!/usr/bin/env python3
"""Compare the production metadata reader with the original strtok reader."""
import base64
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]

def main():
    source = (ROOT / "source/level_loading.c").read_text()
    a = source.index("char *get_metadata_value(")
    b = source.index("char *decompress_level(", a)
    harness = (ROOT / "ps2/tests/metadata_lookup_harness.c").read_text()
    with tempfile.TemporaryDirectory(prefix="gdps2-metadata-") as tmp:
        tmp = Path(tmp)
        test = tmp / "test.c"
        exe = tmp / ("test.exe" if os.name == "nt" else "test")
        test.write_text(harness.replace("/* PRODUCTION_LOOKUP */", source[a:b]))
        cc = shlex.split(os.environ.get("CC", "cc"))
        subprocess.run(cc + ["-std=c11", "-O2", "-Wall", "-Wextra", "-Werror", str(test), "-o", str(exe)], check=True)
        paths = []
        for file in sorted((ROOT / "romfs/main_levels").glob("*.gmd")):
            match = re.search(r"<k>k4</k>\s*<s>(.*?)</s>", file.read_text(), re.S)
            assert match, file
            payload = match[1]
            if ";" in payload:
                raw = payload.encode()
            else:
                raw = zlib.decompress(base64.urlsafe_b64decode(payload + "=" * (-len(payload) % 4)),47)
            dest = tmp / (file.stem + ".txt")
            dest.write_bytes(raw)
            paths.append(str(dest))
        assert len(paths) >= 18
        subprocess.run([str(exe), *paths], check=True)

if __name__ == "__main__":
    main()
