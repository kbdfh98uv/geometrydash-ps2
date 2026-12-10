# Compressed level validation

Pre-change assessment (two lines):
- RAM/VRAM: retain the 4096-byte scratch buffer, two-pass exact allocation and existing zlib settings; no added heap buffers or VRAM.
- FPS/visuals: load-time only; successful decompression returns the same bytes; reject incomplete, overflowing or non-progressing streams. Physical-console timing remains unmeasured.

The size pass now requires Z_STREAM_END, handles every zlib failure including Z_NEED_DICT and Z_BUF_ERROR, checks progress and representable output sizes before allocation, and drains buffered output even when the input is exhausted. The second pass verifies the actual size. No arbitrary custom-level size cap, format/quality change, or change to the original atlas/PAK loading strategies.
