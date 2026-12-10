/* Exercise the actual shared-FD and glibc cookie backend with synthetic
 * MCPK v1 bytes, no external asset pack or PS2 hardware needed. */
#define _GNU_SOURCE
#include <assert.h>
#include "../src/asset_pak.c"

FILE *__real_fopen(const char *path, const char *mode) {
    return fopen(path, mode);
}
enum { DATA_OFFSET = 2048, PAYLOAD = 40000 };
static unsigned char pattern(unsigned pos) {
    return (unsigned char)(pos ^ (pos >> 8) ^ (pos >> 12));
}
static void put32(unsigned char *p, uint32_t n) {
    p[0] = n >> 24; p[1] = n >> 16; p[2] = n >> 8; p[3] = n;
}
static void write_fixture(const char *path, int truncate) {
    FILE *f = fopen(path,"wb");
    assert(f);
    const char key[] = "gfx/test.bin";
    unsigned char h[32] = {'M','C','P','K'}, e[16] = {0};
    put32(h+4,1); put32(h+8,1); put32(h+12,32); put32(h+16,48);
    put32(h+20,sizeof(key)); put32(h+24,2048);
    put32(e,key_hash(key)); put32(e+8,DATA_OFFSET); put32(e+12,PAYLOAD);
    assert(fwrite(h,1,sizeof(h),f)==sizeof(h));
    assert(fwrite(e,1,sizeof(e),f)==sizeof(e));
    assert(fwrite(key,1,sizeof(key),f)==sizeof(key));
    assert(!fseek(f,DATA_OFFSET,SEEK_SET));
    for (unsigned i=0;i<PAYLOAD-(unsigned)truncate;++i)
        assert(fputc(pattern(i),f)!=EOF);
    assert(!fclose(f));
}
typedef struct { FILE *f; unsigned seed; } Worker;
static void *read_worker(void *arg) {
    Worker *w = arg;
    unsigned char buf[257];
    for (unsigned i=0;i<400;++i) {
        w->seed = w->seed * 1664525u + 1013904223u;
        unsigned pos = w->seed % (PAYLOAD-sizeof(buf)+1);
        assert(!fseek(w->f,(long)pos,SEEK_SET));
        assert(fread(buf,1,sizeof(buf),w->f)==sizeof(buf));
        for (unsigned j=0;j<sizeof(buf);++j) assert(buf[j]==pattern(pos+j));
    }
    assert(!fseek(w->f,-1,SEEK_END));
    assert(fgetc(w->f)==pattern(PAYLOAD-1));
    assert(fgetc(w->f)==EOF);
    return NULL;
}
int main(void) {
    char path[] = "/tmp/gdps2-pak-XXXXXX";
    int fd = mkstemp(path);
    assert(fd>=0); close(fd);
    write_fixture(path,1);
    assert(!PS2_PakMount(path) && !PS2_PakMounted());
    write_fixture(path,0);
    assert(PS2_PakMount(path) && PS2_PakMounted());
    assert(PS2_PakExists("gfx") && PS2_PakExists("GFX/TEST.BIN"));
    assert(!PS2_PakExists("gfx/missing.bin"));
    struct stat st;
    assert(!PS2_PakStat("gfx/test.bin",&st) && st.st_size==PAYLOAD);
    assert(archive_io && archive_io->fd>=0);
    /* Simulate allocation failure of the optional read-ahead cache. */
    PakStream low = { .backend=archive_io, .start=DATA_OFFSET, .size=PAYLOAD };
    char byte = 0;
    assert(pak_read(&low,&byte,0)==0 && low.position==0);
    assert(pak_read(&low,&byte,1)==1 && (unsigned char)byte==pattern(0));
    off_t off = INT64_MAX;
    assert(pak_seek(&low,&off,SEEK_CUR)==-1 && low.position==1);
    off = -1;
    assert(!pak_seek(&low,&off,SEEK_END) && low.position==PAYLOAD-1);
    assert(pak_read(&low,&byte,1)==1 && (unsigned char)byte==pattern(PAYLOAD-1));
    assert(pak_read(&low,&byte,1)==0);

    enum { COUNT=4 };
    Worker workers[COUNT]; pthread_t threads[COUNT];
    for (unsigned i=0;i<COUNT;++i) {
        workers[i]=(Worker){PS2_PakFopen("gfx/test.bin"),i+1};
        assert(workers[i].f);
    }
    PS2_PakUnmount();
    assert(!PS2_PakMounted());
    for (unsigned i=0;i<COUNT;++i) assert(!pthread_create(&threads[i],NULL,read_worker,&workers[i]));
    for (unsigned i=0;i<COUNT;++i) {
        assert(!pthread_join(threads[i],NULL));
        assert(!fclose(workers[i].f));
    }
    assert(!unlink(path));
    puts("PASS: MCPK real FILE cookies, concurrent reads after unmount, truncated archive, low-memory fallback and seek bounds");
    return 0;
}
