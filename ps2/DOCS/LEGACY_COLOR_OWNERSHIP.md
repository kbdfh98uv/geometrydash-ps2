# Legacy color metadata ownership

Pre-change assessment:
- RAM/VRAM: release each owned metadata string immediately and retain exact channel table growth; no added dynamic buffers or GS allocations.
- FPS/visuals: loading only, no runtime color/transition changes; retain the original valid legacy channel order, integer conversion, RGB, player color, blending and 1.9 color parser.

The pre-1.9 and 1.9 paths no longer leak metadata strings or overwrite the only pointer on failed realloc. Missing required pre-1.9 RGB or failed explicit table allocation rejects the load through the existing cleanup path. Optional metadata still uses the existing absent-value semantics; get_metadata_value cannot distinguish allocation failure from missing data. The modern 2.0 color parser and frame-time color channel processing are unchanged. Physical-console performance has not been measured.
