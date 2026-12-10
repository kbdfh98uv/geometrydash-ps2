#!/usr/bin/env python3
"""Run existing portable C smoke tests without PS2 hardware or PowerShell."""
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
CC = shlex.split(os.environ.get("CC", "cc"))
TESTS = {
    "atlas_reader_smoke": [],
    "pcm_wav_smoke": [],
    "sprite_sort_small_smoke": [],
    "level_split_smoke": [],
    "aspect_4_3_smoke": [],
    "ps2_fast_float_smoke": ["-D__PS2__"],
    "romfs_paths_smoke": ["ps2/src/romfs_paths.c"],
    "asset_locator_smoke": ["ps2/src/asset_locator.c"],
    "disc_names_smoke": ["ps2/src/disc_names.c"],
    "audsrv_stream_smoke": ["ps2/src/audsrv_stream.c"],
    "mp3_decode_flow_smoke": [],
    "ndsp_mixer_smoke": ["ps2/src/ndsp_mixer.c"],
    "swkbd_edit_smoke": ["ps2/src/swkbd_edit.c"],
    "json_compat_smoke": ["ps2/third_party/cjson/cJSON.c"],
}

def main():
    # glibc fopencookie integration (the portable Windows harness is separate).
    if sys.platform.startswith('linux'):
        TESTS['asset_pak_cookie_smoke'] = ['-pthread']
    with tempfile.TemporaryDirectory(prefix="gdps2-tests-") as tmp:
        for name, extra in TESTS.items():
            exe = Path(tmp) / (name + (".exe" if os.name == "nt" else ""))
            cmd = CC + ["-std=c11", "-O2", "-Wall", "-Wextra",
                        "-Ips2/src", "-Ipsp/include", "-Ips2/third_party",
                        f"ps2/tests/{name}.c", *extra, "-lm", "-o", str(exe)]
            print(f"=== {name} ===", flush=True)
            subprocess.run(cmd, cwd=ROOT, check=True)
            subprocess.run([str(exe)], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_level_ownership.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_trigger_ownership.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_compressed_levels.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_spatial_sections.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_legacy_colors.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_practice_lifecycle.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_checkpoint_ring.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_particle_allocation.py")], cwd=ROOT, check=True)
    subprocess.run([sys.executable, str(ROOT / "ps2/tests/test_metadata_lookup.py")], cwd=ROOT, check=True)
    print(f"PASS: {len(TESTS) + 9} host smoke tests")

if __name__ == "__main__":
    main()
