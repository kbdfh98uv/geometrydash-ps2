#include "atlas_reader.h"
#include <assert.h>
#include <stdlib.h>

int main(void)
{
    enum { N = 512 * 512 + 1024 + 12 };
    unsigned char *src = malloc(N), *a = malloc(N), *b = malloc(N);
    assert(src && a && b);
    for (size_t i = 0; i < N; ++i) src[i] = (unsigned char)(i * 17u + 3u);
    FILE *file = tmpfile();
    assert(file && fwrite(src, 1, N, file) == N);
    rewind(file);
    Ps2AtlasReader memory = { .memory = src, .remaining = N };
    Ps2AtlasReader disk = { .file = file, .remaining = N };
    const size_t chunks[] = { 12, 1024, 512 * 512 };
    size_t pos = 0;
    for (size_t i = 0; i < sizeof(chunks)/sizeof(chunks[0]); ++i) {
        assert(PS2_AtlasRead(&memory, a + pos, chunks[i]));
        assert(PS2_AtlasRead(&disk, b + pos, chunks[i]));
        pos += chunks[i];
    }
    assert(pos == N && !memory.remaining && !disk.remaining);
    assert(!memcmp(src, a, N) && !memcmp(a, b, N));
    assert(!PS2_AtlasRead(&memory, a, 1) && !PS2_AtlasRead(&disk, b, 1));
    assert(PS2_AtlasRead(&disk, b, 0));
    rewind(file);
    disk.remaining = N + 1;
    assert(PS2_AtlasRead(&disk, b, N));
    assert(!PS2_AtlasRead(&disk, b, 1)); /* short physical file despite declared length */
    fclose(file);
    const unsigned char le[] = { 0x78, 0x56, 0x34, 0x12 };
    assert(PS2_AtlasU16(le) == 0x5678u && PS2_AtlasU32(le) == 0x12345678u);
    free(src); free(a); free(b);
    puts("PASS: atlas memory/file bytes, bounds, EOF and little endian");
    return 0;
}
