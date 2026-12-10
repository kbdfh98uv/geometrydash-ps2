# Level loading ownership audit

Pre-change assessment (two lines):
- RAM/VRAM: failure cleanup removes leaked buffers, adds no heap/VRAM allocation, and keeps the same successful allocations.
- FPS/visuals: no changes to frame processing, renderer, physics, object layout or valid-level decoding; cleanup executes on loading failure, not during gameplay. Hardware certification is separate.

Changes:
- Raw levels can alias the original input: free each owned buffer once, including parse/decompression failure.
- Check allocation before Base64 decode.
- All 31 object array allocations share a failure cleanup path; release token strings when allocation fails.
- When parsing fails, release partial object arrays, section lists, color channels and trigger/text resources. The caller returns to the menu without calling unload_level; do not change the active music or graphics state in that path.

No changes to the original buffered atlas loader, PAK read-ahead, resolution, quality, physics or rendering. CI compilation and host regression tests are necessary but not proof of physical-console performance.