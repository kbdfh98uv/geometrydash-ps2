/* Host only: extract production loader; stub unrelated engine boundaries. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef struct { float r,g,b,a; } Color;
enum { BG_TRIGGER=29, GROUND_TRIGGER=30, LINE_TRIGGER=104,
       V2_0_LINE_TRIGGER=105, OBJ_TRIGGER=106, OBJ_2_TRIGGER=107,
       COL2_TRIGGER=108, COL3_TRIGGER=109, COL4_TRIGGER=110,
       THREEDL_TRIGGER=111, COL_TRIGGER=899 };
#define MAX_GROUPS_PER_OBJECT 20
static struct { int count; int *id; float *x,*y,*width,*height; } objects;
static float gd_parse_level_float(const char *s) { return strtof(s,NULL); }
static void col_note_used(int c) { (void)c; }
void trig2_free(void);
static unsigned resets;
void trig2_reset(void) { ++resets; }

static void *live[32];
static unsigned nlive, attempts, fail_at;
static unsigned locate(void *p) {
    unsigned i=0;
    while (i<nlive && live[i]!=p) ++i;
    assert(i<nlive);
    return i;
}
static void add(void *p) { assert(p && nlive<32); live[nlive++]=p; }
static void *test_malloc(size_t n) {
    if (++attempts==fail_at) return NULL;
    void *p=malloc(n); add(p); return p;
}
static void *test_calloc(size_t n,size_t sz) {
    if (++attempts==fail_at) return NULL;
    void *p=calloc(n,sz); add(p); return p;
}
static void *test_realloc(void *old,size_t n) {
    if (++attempts==fail_at) return NULL;
    if (!old) { void *p=malloc(n); add(p); return p; }
    unsigned i=locate(old);
    void *p=realloc(old,n);
    assert(p); live[i]=p; return p;
}
static void test_free(void *p) {
    if (!p) return;
    unsigned i=locate(p); live[i]=live[--nlive]; free(p);
}
#define malloc test_malloc
#define calloc test_calloc
#define realloc test_realloc
#define free test_free
/* TRIGGER_LOADING */
#undef malloc
#undef calloc
#undef realloc
#undef free

int main(void) {
    enum { COUNT=260 };
    int ids[COUNT];
    float x[COUNT],y[COUNT],w[COUNT],h[COUNT];
    for (int i=0;i<COUNT;++i) { ids[i]=TRIG_MOVE; x[i]=(float)i; y[i]=2; w[i]=h[i]=30; }
    objects.count=COUNT; objects.id=ids; objects.x=x; objects.y=y; objects.width=w; objects.height=h;
    char *tokens[]={"57","1.2","51","1","28","42","62","1"};
    for (unsigned i=1;i<=9;++i) {
        attempts=0; fail_at=i; resets=0;
        bool parsed=trig2_parse_object(0,tokens,8);
        if (parsed) assert(!trig2_level_loaded());
        assert(attempts>=i && resets==0);
        trig2_free(); assert(!nlive);
    }
    fail_at=0; attempts=0; resets=0;
    assert(trig2_parse_object(0,tokens,8) && trig2_level_loaded());
    assert(attempts==9 && resets==1 && ntrigs==1 && trigs[0].dx==42);
    assert(trigs[0].target==1 && trigs[0].spawn_only);
    assert(og_count[0]==2 && og_data[0]==1 && og_data[1]==2);
    assert(gm_start[2]==1 && gm_start[3]==2 && gm_data[0]==0 && gm_data[1]==0);
    assert(orig_x[12]==12 && orig_y[12]==2);
    trig2_free(); assert(!nlive);

    /* Trigger-list growth must retain the old allocation on failure. */
    assert(ensure_arrays());
    for (int i=0;i<256;++i) assert(new_trig(i));
    Trig *saved=trigs;
    fail_at=attempts+1;
    assert(!new_trig(256) && trigs==saved && trigs_cap==256 && ntrigs==256);
    fail_at=0;
    assert(new_trig(256) && ntrigs==257 && trigs_cap==512);
    trig2_free(); assert(!nlive);

    /* Fill 4096 group entries without any trigger allocations. */
    for (int i=0;i<COUNT;++i) ids[i]=1;
    char *groups[]={"57","1.2.3.4.5.6.7.8.9.10.11.12.13.14.15.16.17.18.19.20"};
    for (int i=0;i<204;++i) assert(trig2_parse_object(i,groups,2));
    char *last[]={"57","1.2.3.4.5.6.7.8.9.10.11.12.13.14.15.16"};
    assert(trig2_parse_object(204,last,2) && og_len==4096);
    u16 *old_groups=og_data;
    fail_at=attempts+1;
    assert(!trig2_parse_object(205,groups,2));
    assert(og_data==old_groups && og_cap==4096 && og_len==4096);
    fail_at=0;
    assert(trig2_parse_object(205,groups,2) && og_cap==8192 && og_len==4116);
    trig2_free(); assert(!nlive);
    puts("PASS: nine trigger allocation failures, both realloc growth failures, group/trigger values and cleanup");
    return 0;
}
