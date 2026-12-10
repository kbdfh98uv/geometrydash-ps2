/* Host-only stubs; run via test_level_ownership.py, not part of the ELF. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8;
/* OBJECTS_TYPE */
static ObjectsArray objects;
static void *live[128];
static unsigned live_count, attempts, fail_at;
static size_t last_allocation;

static void *checked_alloc(size_t n) {
    last_allocation = n;
    if (++attempts == fail_at) return NULL;
    void *p = malloc(n);
    assert(p && live_count < 128);
    live[live_count++] = p;
    return p;
}
static void checked_free(void *p) {
    if (!p) return;
    unsigned i=0;
    while (i<live_count && live[i]!=p) ++i;
    assert(i<live_count); /* catches duplicate or invalid free */
    live[i]=live[--live_count];
    free(p);
}
#define malloc checked_alloc
#define free checked_free
/* ALLOCATION_FUNCTIONS */

#define __PS2__ 1
#define ROBOT_PORTAL 100
static struct { float last_obj_x; bool initial_robot; } level_info;
static struct { struct { int texture; } children[1]; } game_objects[18];
static struct { int child_templates[1]; } sprite_templates[18];
static int spriteSheet, current_pulserod_ball_image;
static int tp_count, channelCount, mode, parse_error, cleanups;
static void *colorChannels;
static char *read_file(const char *path, size_t *n) {
    (void)path; *n=16; return malloc(16);
}
static char *decompress_level(char *input) {
    if (mode==0) return NULL;
    return mode==1 ? input : malloc(16);
}
static char *get_metadata_value(const char *s,const char *key) {
    (void)s; (void)key; return malloc(8);
}
static int parse_color_channels(const char *s,void **out) {
    (void)s; *out=malloc(16); return 1;
}
static int parse_old_channels(char *s,void **out) {
    (void)s; (void)out; return 0;
}
static bool is_live(const void *p) {
    for (unsigned i=0;i<live_count;++i) if (live[i]==p) return true;
    return false;
}
static void load_level_info(char *a,char *b) {
    assert(is_live(a) && is_live(b) && is_live(colorChannels));
    assert(live_count==(mode==1?2u:3u));
}
static int parse_string(const char *s) {
    assert(is_live(s) && is_live(colorChannels));
    assert(live_count==2); /* no original GMD or color metadata overlap */
    assert(init_arrays(3));
    objects.count=3;
    return parse_error;
}
static void trig2_free(void) {++cleanups;}
static void text_objects_clear(void) {}
static void free_sections(void) {++cleanups;}
static void init_col_channels(void) {}
static void set_color_channels(void) {}
static void v2_sheet_need(bool v) {(void)v;}
static void C2D_SpriteFromSheet(int *s,int t,int i) {(void)s;(void)t;(void)i;}
static void C2D_SpriteSetCenter(int *s,float x,float y) {(void)s;(void)x;(void)y;}
/* LOAD_FUNCTION */

/* Exercise the real staging function, with isolated codec boundaries. */
typedef unsigned long uLongf;
#define output_log(...) ((void)0)
static int decode_mode;
static char *extract_gmd_key(const char *data,const char *key,const char *type) {
    (void)data; (void)key; (void)type;
    if (decode_mode==0) return NULL;
    char *p=malloc(9);
    assert(p);
    memcpy(p,decode_mode==1?"raw;abc!":"ABCDEFGH",9);
    return p;
}
static void fix_base64_url(char *s) { assert(is_live(s)); }
static int base64_decode(const char *s,unsigned char *out) {
    assert(live_count==2 && is_live(s) && is_live(out));
    assert(last_allocation==6); /* 8 encoded characters -> at most 6 bytes */
    if(decode_mode==2) return -1;
    memset(out,0x42,6);
    return 6;
}
static char *decompress_data(unsigned char *s,int n,uLongf *out_len) {
    assert(n==6 && is_live(s) && live_count==1);
    for(int i=0;i<n;++i) assert(s[i]==0x42);
    if(decode_mode==3) return NULL;
    *out_len=3;
    char *p=malloc(4);
    assert(p);
    memcpy(p,"ok!",4);
    return p;
}
/* DECODE_FUNCTION */
#undef output_log
#undef malloc
#undef free

int main(void) {
    for (unsigned i=1;i<=31;++i) {
        attempts=0; fail_at=i;
        assert(!init_arrays(3) && live_count==0);
        free_arrays();
        assert(live_count==0);
    }
    fail_at=0;
    attempts=0;
    assert(init_arrays(3) && attempts==31 && live_count==31);
    assert(objects.id[0]==0 && objects.x[2]==0);
    free_arrays();
    assert(!live_count);
    mode=0;
    assert(load_level("test")==2 && !live_count);
    for (mode=1;mode<=2;++mode) {
        parse_error=5; cleanups=0; tp_count=7;
        assert(load_level("test")==5);
        assert(!live_count && !objects.count && !colorChannels && !channelCount && !tp_count && cleanups==2);
        parse_error=0;
        assert(load_level("test")==0);
        assert(live_count==32); /* 31 arrays + colors; input and metadata gone */
        free_arrays();
        checked_free(colorChannels); colorChannels=NULL; channelCount=0; objects.count=0;
        assert(!live_count);
    }
    char input[]="test";
    decode_mode=0;
    assert(production_decompress_level(input)==input && !live_count);
    decode_mode=1;
    char *raw=production_decompress_level(input);
    assert(raw && !strcmp(raw,"raw;abc!") && live_count==1);
    checked_free(raw);
    decode_mode=2;
    assert(!production_decompress_level(input) && !live_count);
    decode_mode=3;
    assert(!production_decompress_level(input) && !live_count);
    decode_mode=4;
    fail_at=attempts+2; /* fail the decoded-byte allocation */
    assert(!production_decompress_level(input) && !live_count);
    fail_at=0;
    char *out=production_decompress_level(input);
    assert(out && !strcmp(out,"ok!") && live_count==1);
    checked_free(out);
    assert(!live_count);
    puts("PASS: all 31 allocation failures; alias/distinct buffers; early staging release; decode and parse failure cleanup; successful ownership");
    return 0;
}
