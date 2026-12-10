# Level loading peak-memory lifetime

Pre-change assessment:
- RAM/VRAM: release Base64 immediately after decoding, color metadata immediately after parsing, and the original GMD after metadata extraction when it does not alias the level data. Same allocations and sizes, shorter overlapping lifetimes; no VRAM changes.
- FPS/visuals: loading only, same decode, metadata, object parser and renderer; no added frame operations. Physical timing is not measured.

The Base64 buffer is independent of decoded compressed bytes. The color parser stores scalar values. load_level_info copies names into fixed arrays and numeric fields into level_info. None retains the released pointers. Raw-level aliasing is preserved until object parsing ends, and each allocation has one owner/free.

The proposed contiguous particle arena is deliberately deferred: 28 independent malloc allocations are retained until EE alignment, cache behavior and fragmentation are measured. This change instead removes temporary level-load overlap without modifying the particle layout.
