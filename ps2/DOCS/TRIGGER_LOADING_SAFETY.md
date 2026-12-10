# Trigger loading failure safety

Pre-change assessment:
- RAM/VRAM: preserve every successful allocation size, growth factor and layout; failed realloc keeps the old pointer for cleanup; no new VRAM allocations.
- FPS/visuals: checks only during level loading, no new per-frame work; valid levels retain their trigger/group behavior and visuals. Physical PS2 performance is not certified by this audit.

Allocation failures in initial trigger arrays, group-list growth, trigger-list growth and final membership/position arrays now propagate to the existing level failure cleanup. The loader no longer continues with incomplete teleport objects after an allocation or parsing failure. No trigger limits, shader/texture paths or runtime group algorithms changed.
