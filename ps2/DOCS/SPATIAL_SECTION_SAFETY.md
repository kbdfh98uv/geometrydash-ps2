# Spatial section allocation safety

Pre-change assessment (two lines):
- RAM/VRAM: keep the original hash table, section layout, initial capacity 8 and doubling strategy; no added buffers or VRAM. Failed growth retains the original allocation.
- FPS/visuals: lookups, hashing, successful insertion order and rendering/physics are unchanged. Only section transitions check allocation success; failure restores membership and position. Hardware frame timing is not measured.

The loader now rejects incomplete section allocation via its existing cleanup path. In gameplay, a failed destination allocation restores the old section's exact order and object position instead of crashing or losing membership. This is a local recovery on out-of-memory, not a guarantee that a group animation can fully recover from resource exhaustion; group offsets still advance. No new periodic maintenance, resizing policy, or per-object state.
