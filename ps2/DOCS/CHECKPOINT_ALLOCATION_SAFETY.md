# Checkpoint allocation safety

Pre-change assessment:
- RAM/VRAM: reuse the original color realloc and free old trigger snapshot before allocating its replacement; no extra snapshot, persistent state, or VRAM allocation.
- FPS/visuals: allocation checks only when saving a checkpoint; no new per-frame rendering/physics work. Successful snapshots keep the same data and capacity.

A checkpoint is published only when both dynamic snapshots exist. Failure leaves the current head unchanged, frees partial data, and resets the auto-checkpoint timer. When the ring is full, its oldest entry was already overwritten by the original allocation strategy; failure must remove that entry from the logical count instead of exposing an incomplete snapshot. This is a deliberate OOM-only tradeoff to avoid doubling memory. A discarded flying pseudo-checkpoint must decrement the count along with moving the pointer; manual checkpoints and deletion clear the pseudo flag. The original code moved the pointer without decrementing, exposing stale ring slots. No reduction of MAX_CHECKPOINTS. Real PS2 timing is not measured.
