#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* Bounded sequential P2H1 reader shared by embedded and disk/PAK atlases.
 * File mode reads directly to the caller's destination, without a full-file
 * staging allocation. On failure the caller discards the partially built sheet. */
typedef struct {
    const unsigned char *memory;
    FILE *file;
    size_t remaining;
} Ps2AtlasReader;

static inline int PS2_AtlasRead(Ps2AtlasReader *reader, void *dst, size_t bytes)
{
    if (bytes > reader->remaining) return 0;
    if (bytes == 0) return 1;
    if (reader->file) {
        if (fread(dst, 1, bytes, reader->file) != bytes) return 0;
    } else {
        if (!reader->memory) return 0;
        memcpy(dst, reader->memory, bytes);
        reader->memory += bytes;
    }
    reader->remaining -= bytes;
    return 1;
}

static inline uint16_t PS2_AtlasU16(const unsigned char *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t PS2_AtlasU32(const unsigned char *p)
{
    return (uint32_t)PS2_AtlasU16(p) | ((uint32_t)PS2_AtlasU16(p + 2) << 16);
}
