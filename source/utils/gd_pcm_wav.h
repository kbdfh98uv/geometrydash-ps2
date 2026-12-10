#ifndef GD_PCM_WAV_H
#define GD_PCM_WAV_H

#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../wav_player.h"

static inline uint16_t gd_wav_le16(const unsigned char *p)
{
    return (uint16_t)(p[0] | ((uint16_t)p[1] << 8));
}
static inline uint32_t gd_wav_le32(const unsigned char *p)
{
    return (uint32_t)gd_wav_le16(p) | ((uint32_t)gd_wav_le16(p + 2) << 16);
}

/* PCM16 RIFF reader. Publish only a complete sound; leave output untouched on
 * failure. Preserve linear/DMA-compatible allocation via the caller. */
static inline bool gd_read_pcm_wav(FILE *f, SFX *out,
                                 void *(*allocate)(size_t), void (*release)(void *))
{
    unsigned char riff[12], chunk[8], fmt[16];
    uint32_t remaining, rate = 0;
    unsigned channels = 0;
    if (!f || !out || !allocate || !release ||
        fread(riff, 1, sizeof(riff), f) != sizeof(riff) ||
        memcmp(riff, "RIFF", 4) || memcmp(riff + 8, "WAVE", 4))
        return false;
    uint32_t riff_size = gd_wav_le32(riff + 4);
    if (riff_size < 4) return false;
    remaining = riff_size - 4;

    /* Verify physical extent before allocating a chunk from an untrusted
     * length field. All supported ROMFS/PAK inputs implement bounded seek. */
    long begin = ftell(f);
    if (begin < 0 || fseek(f, 0, SEEK_END)) return false;
    long end = ftell(f);
    if (end < begin || (uint64_t)(end - begin) < remaining ||
        fseek(f, begin, SEEK_SET)) return false;

    while (remaining >= sizeof(chunk)) {
        if (fread(chunk, 1, sizeof(chunk), f) != sizeof(chunk)) return false;
        remaining -= sizeof(chunk);
        uint32_t size = gd_wav_le32(chunk + 4);
        uint64_t padded = (uint64_t)size + (size & 1u);
        if (padded > remaining || padded > LONG_MAX) return false;

        if (!memcmp(chunk, "fmt ", 4)) {
            if (size < sizeof(fmt) || fread(fmt, 1, sizeof(fmt), f) != sizeof(fmt))
                return false;
            channels = gd_wav_le16(fmt + 2);
            rate = gd_wav_le32(fmt + 4);
            if (gd_wav_le16(fmt) != 1 || gd_wav_le16(fmt + 14) != 16 ||
                (channels != 1 && channels != 2) || !rate || rate > INT_MAX ||
                gd_wav_le16(fmt + 12) != channels * 2u)
                return false;
            if (padded > sizeof(fmt) && fseek(f, (long)(padded - sizeof(fmt)), SEEK_CUR))
                return false;
        } else if (!memcmp(chunk, "data", 4)) {
            if (!channels || !rate || !size || size % (channels * 2u)) return false;
            int16_t *samples = allocate((size_t)size);
            if (!samples) return false;
            if (fread(samples, 1, (size_t)size, f) != (size_t)size) {
                release(samples);
                return false;
            }
            SFX sound = { .data = samples, .sampleCount = size / 2u,
                          .sampleRate = (int)rate, .channels = (int)channels };
            *out = sound;
            return true;
        } else if (padded && fseek(f, (long)padded, SEEK_CUR)) {
            return false;
        }
        remaining -= (uint32_t)padded;
    }
    return false;
}
#endif
