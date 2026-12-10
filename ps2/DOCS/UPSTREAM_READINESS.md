# First upstream PR readiness

Scope: native PS2 build and reproducible host tests, resource I/O correctness, allocation failure safety, level loading and practice snapshot lifecycle. The PS2 atlas loader is identical to upstream. The sequential atlas experiment is retained separately on `experimental-atlas-streaming` and excluded from main. No experimental sprite sorting, mixer cache, particle arena, render quality cuts or new hardware claims.

## Acceptance checks

- Compare upstream main and the proposed head; review the complete diff, not just passing CI.
- Require host regression suite, full EE compile/link and inherited 3DS build on the exact proposed head. PSP compile/link is now included in CI using the official PSPDEV image (record the pulled digest; pin after the first verified build). PSP runtime verification is still open.
- Exercise PCSX2 using packaged resources and repeat load/restart/exit, practice ring wrap, color transitions, teleports, audio, save/load and menus. The codec checks cover the 18 bundled GMD files, not every playable level or all visual behavior.
- Real PS2: boot on supported setup, load and replay representative dense and light levels, compare identical assets/settings to upstream, test storage paths and audio; measure peak EE heap, GS VRAM usage and frame time with equivalent diagnostics. No physical certification is implied by compilation or host fault injection.
- Preserve the original resource packaging and Windows build paths; do not bundle copyrighted third-party assets or built game resources in a PR.
- Review outstanding limitations: malformed/custom level metadata, OOM-only group movement rollback, optional legacy metadata ambiguity, particle failure containment, practice ring oldest-slot loss on OOM. Avoid broad rewrites that cannot be validated.

A first PR should be small and reviewable; consider separating build/CI and independent correctness patches from larger loader changes. Do not submit until the fork owner approves. Physical testing may be an explicit maintainer review item for a draft PR, but it is not completed here.

The PS2 color parser now propagates explicit allocation failures from both outer channel tables and inner key/value token lists, preserving empty-field semantics. The host suite injects all 22 allocation failures for a two-channel modern fixture. Optional legacy metadata lookup failures remain indistinguishable from absent keys.
