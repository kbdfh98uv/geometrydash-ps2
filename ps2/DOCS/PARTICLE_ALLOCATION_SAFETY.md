# Particle allocation safety

Pre-change assessment:
- RAM/VRAM: preserve the 28 existing SoA allocations, order, capacity and sizes; release incomplete allocations; no extra buffers or GS allocations.
- FPS/visuals: no changes to spawn/update/draw loops, textures, emitter definitions or particle counts on successful allocation. Checks execute at emitter initialization, including dynamically created object emitters. Real-console timing remains unmeasured.

On allocation failure the data is cleared, capacity becomes zero and the emitter starts inactive. An object emitter is published only on success. Level teardown marks released object slots unoccupied, so repeated teardown cannot free them again. This deliberately does not redesign the particle allocator or suppress effects under normal operation; an unavailable emitter under OOM is preferable to a null pointer crash. Global emitter callers still use the original API, so this is local failure containment rather than full level-load OOM recovery. No changes to random number generation, physics or quality settings.
