# Engine correctness: resource I/O

Do not trade hardware behavior for speculative improvements. The original buffered atlas loader is the default; sequential atlas loading remains opt-in.

- PCM16 sound effects: validate RIFF bounds, format, mono/stereo, block alignment, chunk padding, allocation and complete data reads. Publish only valid buffers, preserve the original allocator and sample bytes. Invalid/missing SFX no longer reach channel reset or division.
- MCPK: preserve the 16 KiB read-ahead, POSIX shared descriptor, locking and stdio fallback. A zero-byte read returns zero even without a cache; seek bounds are checked before signed addition.
- Regression tests include the six original SFX, synthetic malformed files, allocation failure and real glibc FILE cookies over a synthetic MCPK archive, with concurrent readers after unmount. These are host checks, not PS2 drive-speed or audio timing certification.
