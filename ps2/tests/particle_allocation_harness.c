/* Host-only allocator test, using the actual particle data structures. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    int maxParticles;
    float duration,sourcePositionx,sourcePositiony,gravityx,gravityy;
    float particleLifespan,particleLifespanVariance;
} ParticleDefinition;
/* PARTICLE_TYPES */
static void *live[28];
static unsigned nlive,calls,fail_at;
static size_t expected;
static void *test_malloc(size_t n) {
    assert(n==expected);
    if(++calls==fail_at) return NULL;
    void *p=malloc(n); assert(p && nlive<28); live[nlive++]=p; return p;
}
static void test_free(void *p) {
    if(!p) return;
    unsigned i=0;
    while(i<nlive && live[i]!=p) ++i;
    assert(i<nlive);
    live[i]=live[--nlive]; free(p);
}
void freeParticleData(ParticleData *d);
#define malloc test_malloc
#define free test_free
/* PRODUCTION_ALLOCATOR */
#undef malloc
#undef free

int main(void) {
    ParticleDefinition def={.maxParticles=64,.duration=3.f,.sourcePositionx=10.f,
        .sourcePositiony=20.f,.gravityx=4.f,.gravityy=-6.f,.particleLifespan=2.f};
    expected=64*sizeof(float);
    for(unsigned n=1;n<=28;++n) {
        ParticleSystem ps={0};
        calls=0; fail_at=n;
        initParticleSystem(&ps,&def);
        assert(calls==28 && !nlive && !ps.active && !ps.data.count && !ps.data.capacity);
        freeParticleData(&ps.data); assert(!nlive);
    }
    fail_at=0;
    ParticleSystem ps={0};
    calls=0; initParticleSystem(&ps,&def);
    assert(calls==28 && nlive==28 && ps.active && ps.data.capacity==64 && !ps.data.count);
    assert(ps.duration==3.f && ps.emitterX==10.f && ps.emitterY==20.f);
    assert(ps.gravityX==4.f && ps.gravityY==-6.f && ps.emissionRate==32.f);
    assert(ps.cfg.maxParticles==64 && ps.scale==1.f && !ps.emitting && ps.affectedByMirror);
    freeParticleData(&ps.data); assert(!nlive);
    for(int cap=-1;cap<=0;++cap) {
        def.maxParticles=cap; calls=0;
        initParticleSystem(&ps,&def);
        assert(!calls && !nlive && !ps.active && !ps.data.capacity);
        freeParticleData(&ps.data);
    }
    puts("PASS: 28 particle allocation failures, unchanged successful capacity/configuration, invalid capacity and cleanup");
    return 0;
}
