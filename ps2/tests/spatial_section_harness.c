/* Host-only test; production functions are inserted by the Python runner. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define __PS2__ 1
#define SECTION_SIZE 128
#define SECTION_HASH_SIZE 1024
/* SECTION_TYPE */
static Section empty_section;
static Section *section_hash[SECTION_HASH_SIZE];
static float xs[64], ys[64];
static struct { float *x, *y; } objects = { xs, ys };

static void *live[128];
static unsigned nlive, calls, fail_at;
static unsigned locate(void *p) {
    unsigned i=0;
    while (i<nlive && live[i]!=p) ++i;
    assert(i<nlive);
    return i;
}
static void add(void *p) { assert(p && nlive<128); live[nlive++]=p; }
static void *test_malloc(size_t n) {
    if (++calls==fail_at) return NULL;
    void *p=malloc(n); add(p); return p;
}
static void *test_realloc(void *old,size_t n) {
    if (++calls==fail_at) return NULL;
    unsigned i=locate(old);
    void *p=realloc(old,n);
    assert(p); live[i]=p; return p;
}
static void test_free(void *p) {
    if (!p) return;
    unsigned i=locate(p); live[i]=live[--nlive]; free(p);
}
#define malloc test_malloc
#define realloc test_realloc
#define free test_free
/* PRODUCTION_SECTIONS */
#undef malloc
#undef realloc
#undef free

static void position(int i,float x,float y) { xs[i]=x; ys[i]=y; }
static void clear(void) {
    free_sections();
    assert(!nlive);
    calls=fail_at=0;
    assert(get_section(0,0)==&empty_section);
}
int main(void) {
    for (unsigned f=1;f<=2;++f) {
        fail_at=f;
        assert(!assign_object_to_section(0));
        assert(!nlive && get_section(0,0)==&empty_section);
        clear();
    }
    for (int i=0;i<8;++i) assert(assign_object_to_section(i));
    Section *origin=get_section(0,0);
    int *old=origin->objects;
    fail_at=calls+1;
    assert(!assign_object_to_section(8));
    assert(origin->objects==old && origin->object_count==8 && origin->object_capacity==8);
    for (int i=0;i<8;++i) assert(origin->objects[i]==i);
    fail_at=0;
    assert(assign_object_to_section(8) && origin->object_capacity==16);
    clear();

    for (unsigned f=1;f<=2;++f) {
        for (int i=0;i<3;++i) { position(i,0,0); assert(assign_object_to_section(i)); }
        origin=get_section(0,0);
        for (int obj=0;obj<3;++obj) {
            fail_at=calls+f;
            position(obj,128,0);
            move_object_section(obj,0,0);
            assert(xs[obj]==0 && ys[obj]==0);
            assert(origin->object_count==3 && get_section(1,0)==&empty_section);
            for (int i=0;i<3;++i) assert(origin->objects[i]==i);
        }
        clear();
    }

    for (int i=0;i<3;++i) { position(i,0,0); assert(assign_object_to_section(i)); }
    for (int i=3;i<11;++i) { position(i,128,0); assert(assign_object_to_section(i)); }
    origin=get_section(0,0);
    Section *dest=get_section(1,0);
    fail_at=calls+1;
    position(1,128,0); move_object_section(1,0,0);
    assert(xs[1]==0 && origin->object_count==3 && dest->object_count==8);
    for (int i=0;i<3;++i) assert(origin->objects[i]==i);
    for (int i=0;i<8;++i) assert(dest->objects[i]==i+3);
    fail_at=0;
    position(1,128,0); move_object_section(1,0,0);
    assert(origin->object_count==2 && origin->objects[0]==0 && origin->objects[1]==2);
    assert(dest->object_count==9 && dest->object_capacity==16 && dest->objects[8]==1);
    unsigned before=calls;
    position(1,130,0); move_object_section(1,128,0);
    assert(calls==before && dest->object_count==9);
    clear();

    /* Distinct coordinates sharing a bucket must remain independent. */
    position(0,0,0); position(1,1024*128,0);
    assert(assign_object_to_section(0) && assign_object_to_section(1));
    assert(get_section(0,0)->objects[0]==0 && get_section(1024,0)->objects[0]==1);
    clear();
    puts("PASS: section creation/growth failures, exact membership rollback, successful movement/order, hash collisions and cleanup");
    return 0;
}
