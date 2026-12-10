# Practice snapshot lifecycle

Pre-change assessment:
- RAM/VRAM: release existing checkpoint snapshots on practice/level exit before next level load; no allocations, no VRAM changes.
- FPS/visuals: teardown only, not the gameplay frame loop; preserve capacity, snapshot format, checkpoint creation/restoration and all rendering.

Practice exit and gameplay teardown now call the existing clear_practice_mode routine. Its reset also clears the pseudo-checkpoint flag. Save progress before clearing state on level teardown. Keep existing initialization cleanup as an idempotent safeguard. No new allocator activity during gameplay from this change. Physical-console timing remains unmeasured.
