# PS2 engineering validation

Goals: preserve rendering quality, 240 Hz physics, audio, gameplay and shared PSP/3DS behavior. Never claim hardware performance from an emulator or successful link alone.

## Build and test
- Existing Windows BAT/PowerShell and demo targets remain unchanged.
- Full offline EE build on Linux with PS2DEV, PS2SDK, GSKIT and the EE compiler in PATH: `make -f Makefile.ps2-engine -j2`. Requires SDK audsrv.irx and mpg123/zlib ports.
- `python3 ps2/tools/run_host_tests.py` runs portable regression tests; not a hardware test.
- PS2 workflow compiles and links the engine in the official PS2DEV image, records its digest and exports an uncertified ELF, not a release. Image digest is pinned to the image pulled by the initial CI run (GCC 15.2.0); full EE link is checked on every run. Host tests require mpg123 and zlib development headers.
- Keep existing resource packaging scripts and real-console boot diagnostics.

## Acceptance gates
1. Host regression tests pass; full EE engine links.
2. PCSX2 manual play, audio/graphics, loading and saving with same resources.
3. Real PS2 Fat/Slim boot, manual gameplay, audio, storage, repeated level loads, frame timing. Measure with and without diagnostics.
4. No quality reductions or experimental fast paths enabled without equivalent behavior and hardware evidence.

Baseline 4b6c22f: native EE compile/link, 24 host suites and inherited 3DS build passed, including the experimental atlas reader test. The experimental atlas path and its reader test are retained on `experimental-atlas-streaming`, not part of the upstream candidate. The main branch retains the upstream atlas loader exactly. Physical certification pending. Subsequent changes require fresh CI.
