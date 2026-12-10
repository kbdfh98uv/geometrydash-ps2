# Sequential atlas loading

The PS2 file loader now uses the same P2H1 decoder as embedded atlases, with a bounded sequential reader. File/ROMFS/PAK input reads each CLUT and texture directly into its final 64-byte-aligned allocation. It no longer allocates and copies the whole sheet first.

Preserves T8 data, palette, UVs, page order, filtering, texture manager, and embedded loading. The avoided temporary allocation equals the input sheet size; this is a code-level memory reduction, not measured RAM/frametime on hardware. Truncated reads fail and use existing cleanup. Host tests check reader byte parity, bounds, short physical files and little endian. Full EE build, PCSX2 visual equivalence and PS2 USB/disc/PAK validation are still required.