# Base64 staging allocation

Pre-change assessment:
- RAM/VRAM: replace the encoded-length allocation with the maximum decoded length, 3 * floor(length / 4). No new buffers or VRAM; the same independent storage avoids aliasing.
- FPS/visuals: no change to the decoder loop or zlib, valid output bytes are unchanged; load-time only, not measured on real PS2.

Every complete input quartet produces at most three output bytes, including noncanonical padding accepted by the old decoder. The original decoder ignores a trailing incomplete quartet; this remains unchanged. Inputs shorter than a quartet already fail decoding. The signed int index cannot represent inputs beyond INT_MAX; reject them before entering the decoder (not reachable with a 32 MB EE heap). We deliberately do not replace the Base64 decoder, force new padding rules or use in-place aliasing.
