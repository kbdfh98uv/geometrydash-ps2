# Allocation-light level metadata lookup

Pre-change assessment:
- RAM/VRAM: remove the metadata-prefix allocation and full-prefix copy on every lookup, retain only the returned value allocation; no persistent memory, no VRAM changes.
- FPS/visuals: load-time only; preserve first-match, exact token equality, skipped empty tokens, non-paired scanning, and first-semicolon boundary from the original strtok implementation. No change to frame paths or value ownership.

The input is immutable. No static tokenizer state, no new index or cache, and no stack copy of the metadata. A miss allocates nothing. A hit allocates exactly value length plus one byte, as the previous strdup did. The old implementation allocated metadata length plus one byte for every lookup in addition to the returned value. Physical PS2 timing and allocator overhead are not measured.
