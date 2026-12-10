# Experimental sequential atlas loading

Default: original upstream buffered P2H1 loader, unchanged. It reads a complete sheet before decoding or uploading pages. The staging allocation can improve I/O locality and separates file activity from GS operations.

Optional experiment: compile with `-DGDPS2_EXPERIMENTAL_ATLAS_STREAMING` (Linux: add to CPPFLAGS or CFLAGS with a fresh OUT; Windows: GDPS2_EXTRA_CFLAGS). It reads each CLUT and page directly into its aligned allocation, preserving palette, UV, filtering and order. The avoided allocation equals the input size, not a measured peak reduction.

Host reader test passes. This is not evidence of full atlas rendering or physical I/O performance. Before enabling by default, compare original and experimental builds on the same PS2, same USB/disc/PAK and assets: cold/warm load time, peak heap, audio interruptions, visual parity, repeat level loads and failures. Do not replace the default until these checks pass.
