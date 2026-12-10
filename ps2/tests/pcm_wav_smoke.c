#include "../../source/utils/gd_pcm_wav.h"
#include <assert.h>
#include <stdlib.h>

static unsigned allocs, frees;
static int fail_alloc;
static void *test_alloc(size_t n) {
    ++allocs;
    return fail_alloc ? NULL : malloc(n);
}
static void test_free(void *p) { ++frees; free(p); }

/* Valid mono PCM16 with odd-sized JUNK chunk and correct RIFF padding. */
static const unsigned char valid[] = {
    'R','I','F','F', 50,0,0,0, 'W','A','V','E',
    'J','U','N','K', 1,0,0,0, 42,0,
    'f','m','t',' ', 16,0,0,0, 1,0,1,0, 0x44,0xac,0,0,
    0x88,0x58,1,0, 2,0,16,0,
    'd','a','t','a', 4,0,0,0, 0x34,0x12,0xfe,0xff
};

static bool read_fixture(const unsigned char *bytes, size_t size, SFX *out) {
    FILE *f = tmpfile();
    assert(f && fwrite(bytes, 1, size, f) == size);
    rewind(f);
    bool ok = gd_read_pcm_wav(f, out, test_alloc, test_free);
    fclose(f);
    return ok;
}
static void rejected(const unsigned char *bytes, size_t size) {
    SFX out = { .data = NULL, .sampleCount = 77, .sampleRate = 123, .channels = 1 };
    assert(!read_fixture(bytes, size, &out));
    assert(!out.data && out.sampleCount == 77 && out.sampleRate == 123 && out.channels == 1);
}
int main(void) {
    SFX out = {0};
    assert(read_fixture(valid, sizeof(valid), &out));
    assert(out.channels == 1 && out.sampleRate == 44100 && out.sampleCount == 2);
    assert(out.data[0] == 0x1234 && out.data[1] == -2);
    test_free(out.data);
    for (size_t n = 0; n < sizeof(valid); ++n) rejected(valid, n);
    unsigned char bad[sizeof(valid)];
    /* Individual targeted mutations. */
    memcpy(bad, valid, sizeof(bad)); bad[0] = 'X'; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[16] = 255; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[26] = 15; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[30] = 3; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[32] = 0; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); memset(bad+34, 0, 4); rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[42] = 0; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[44] = 8; rejected(bad,sizeof(bad));
    memcpy(bad, valid, sizeof(bad)); bad[50] = 3; rejected(bad,sizeof(bad));
    fail_alloc = 1; rejected(valid,sizeof(valid)); fail_alloc = 0;
    assert(allocs == 2 && frees == 1);
    const char *assets[] = {
        "endStart_02.wav", "explode_11.wav", "highscoreGet02.wav",
        "honk.wav", "playSound_01.wav", "quitSound_01.wav"
    };
    for (size_t i=0; i<sizeof(assets)/sizeof(assets[0]); ++i) {
        char path[128];
        snprintf(path,sizeof(path),"romfs/sfx/%s",assets[i]);
        FILE *f = fopen(path,"rb");
        assert(f && gd_read_pcm_wav(f,&out,test_alloc,test_free));
        assert(out.data && out.sampleCount && out.sampleRate > 0);
        fclose(f);
        test_free(out.data);
        printf("PASS original SFX: %s\n",assets[i]);
    }
    puts("PASS: PCM16 SFX bounds, truncation, allocation failure, original assets");
    return 0;
}
