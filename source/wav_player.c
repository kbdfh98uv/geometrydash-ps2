#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wav_player.h"
#include "utils/gd_pcm_wav.h"
#include "main.h"
static ndspWaveBuf waveBufs[24];

bool load_wav(const char* path, SFX* sfx) {
    if (!path || !sfx) return false;
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    bool ok = gd_read_pcm_wav(f, sfx, linearAlloc, linearFree);
    fclose(f);
    return ok;
}

void play_sfx(SFX* sfx, int channel) {
    if (!sfx || !sfx->data || sfx->sampleRate <= 0 ||
        (sfx->channels != 1 && sfx->channels != 2) ||
        !sfx->sampleCount || sfx->sampleCount % sfx->channels ||
        channel < 0 || channel >= (int)(sizeof(waveBufs) / sizeof(waveBufs[0]))) return;
#ifdef __PS2__
    static unsigned ps2_sfx_log_count;
    if (ps2_sfx_log_count++ < 12)
        printf("GDPS2 SFX: channel=%d rate=%lu channels=%u samples=%lu valid=%d\n",
               channel, (unsigned long)sfx->sampleRate, (unsigned)sfx->channels,
               (unsigned long)sfx->sampleCount, sfx->data != NULL);
#endif
    ndspChnReset(channel);

    ndspChnSetInterp(channel, NDSP_INTERP_POLYPHASE);
    ndspChnSetRate(channel, sfx->sampleRate);
    ndspChnSetFormat(channel,
        sfx->channels == 2 ? NDSP_FORMAT_STEREO_PCM16
                           : NDSP_FORMAT_MONO_PCM16);

    memset(&waveBufs[channel], 0, sizeof(ndspWaveBuf));

    waveBufs[channel].data_vaddr = sfx->data;
    waveBufs[channel].nsamples   = sfx->sampleCount / sfx->channels;

    DSP_FlushDataCache(sfx->data,
        sfx->sampleCount * sizeof(int16_t));

    ndspChnWaveBufAdd(channel, &waveBufs[channel]);
    
    apply_volume_settings();
}
