/* Host-only legacy metadata ownership tests. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define __PS2__ 1
#define output_log(...) ((void)0)
enum { CHANNEL_BG=1000, CHANNEL_GROUND, CHANNEL_LINE, CHANNEL_OBJ, CHANNEL_3DL };
/* COLOR_TYPE */

static void *live[128];
static unsigned nlive, grows, fail_grow, allocs, fail_alloc;
static unsigned locate(void *p) {
    unsigned i=0;
    while(i<nlive && live[i]!=p) ++i;
    assert(i<nlive);
    return i;
}
static void *test_malloc(size_t n) {
    if (++allocs==fail_alloc) return NULL;
    void *p=malloc(n); assert(p && nlive<128); live[nlive++]=p; return p;
}
static void *test_realloc(void *p,size_t n) {
    if (++grows==fail_grow) return NULL;
    unsigned i=locate(p);
    void *next=realloc(p,n); assert(next); live[i]=next; return next;
}
static void test_free(void *p) {
    if (!p) return;
    unsigned i=locate(p); live[i]=live[--nlive]; free(p);
}
#define malloc test_malloc
#define realloc test_realloc
#define free test_free
#include "utils/gd_split_tokens.h"
static char **split_string(const char *s,char delimiter,int *n) { return gd_split_tokens(s,delimiter,n); }
static float gd_parse_level_float(const char *s) { return strtof(s,NULL); }
/* Return independently allocated strings as the real metadata getter does. */
static char *get_metadata_value(const char *level,const char *key) {
    size_t klen=strlen(key);
    const char *p=level;
    while (*p) {
        const char *eq=strchr(p,'=');
        if (!eq) break;
        const char *end=strchr(eq+1,';');
        if (!end) end=eq+1+strlen(eq+1);
        if ((size_t)(eq-p)==klen && !memcmp(p,key,klen)) {
            size_t n=(size_t)(end-eq-1);
            char *v=malloc(n+1); memcpy(v,eq+1,n); v[n]=0; return v;
        }
        p=*end?end+1:end;
    }
    return NULL;
}
/* PRODUCTION_COLORS */
#undef malloc
#undef realloc
#undef free

int main(void) {
    char v19[]="kS29=1_10_2_20_3_30_4_2_5_1_7_0.5_9_3_10_12a0.5a0.75a1a0;"
        "kS30=1_40_2_50_3_60;kS31=1_70;kS32=1_80;kS33=1_90;kS34=1_100;"
        "kS35=1_110;kS36=1_120;kS37=1_130;";
    char pre[]="kS1=10;kS2=20;kS3=30;kS4=40;kS5=50;kS6=60;kS7=70;kS8=80;kS9=90;"
        "kS10=100;kS11=110;kS12=120;kS13=130;kS14=140;kS15=150;"
        "kS16=1;kS17=2;kS18=3;kS19=4;kS20=5;kA5=1;";
    GDColorChannel *c=NULL;
    for (unsigned n=1;n<=7;++n) {
        grows=0; fail_grow=n;
        assert(parse_old_channels(v19,&c)==-1 && !c && !nlive);
    }
    for (unsigned n=1;n<=3;++n) {
        grows=0; fail_grow=n;
        assert(parse_old_channels(pre,&c)==-1 && !c && !nlive);
    }
    fail_grow=0; grows=0;
    assert(parse_old_channels(v19,&c)==9 && nlive==1 && grows==7);
    int ids[]={CHANNEL_BG,CHANNEL_GROUND,CHANNEL_LINE,CHANNEL_OBJ,1,2,3,4,CHANNEL_3DL};
    for (int i=0;i<9;++i) assert(c[i].channelID==ids[i]);
    assert(c[0].fromRed==10 && c[0].fromGreen==20 && c[0].fromBlue==30 && c[0].playerColor==2);
    assert(c[0].v2 && c[0].blending && c[0].opacity==0.5f && c[0].copy_id==3);
    assert(c[0].h==12.f && c[0].s==0.5f && c[0].v==0.75f && c[0].s_add && !c[0].v_add);
    assert(c[8].fromRed==130);
    test_free(c); c=NULL;
    assert(parse_old_channels(pre,&c)==5 && nlive==1);
    for(int i=0;i<5;++i) {
        assert(c[i].fromRed==10+30*i && c[i].fromGreen==20+30*i && c[i].fromBlue==30+30*i);
        assert(c[i].playerColor==i+1 && !c[i].v2 && c[i].blending==(i==4));
    }
    test_free(c); c=NULL;
    char partial[]="kS1=1;kS2=2;";
    assert(parse_old_channels(partial,&c)==-1 && !c && !nlive);
    char optional[]="kS1=1;kS2=2;kS3=3;kS4=4;kS5=5;kS6=6;kS7=7;";
    assert(parse_old_channels(optional,&c)==2 && nlive==1);
    test_free(c);
    assert(!nlive);
    c=NULL;
    allocs=0;
    assert(parse_color_channels(NULL,&c)==0 && !c && !nlive && !allocs);
    assert(parse_color_channels("",&c)==0 && !c && !nlive && !allocs);
    assert(parse_color_channels("|||",&c)==0 && !c && !nlive && !allocs);
    const char *modern="1_11_2_22_3_33_6_1|1_44_2_55_3_66_6_2";
    /* Four outer allocations, then nine for each channel's fields. */
    for(unsigned n=1;n<=22;++n) {
        allocs=0; fail_alloc=n;
        assert(parse_color_channels(modern,&c)==-1 && !c && !nlive);
    }
    fail_alloc=0;
    allocs=0;
    assert(parse_color_channels(modern,&c)==2 && nlive==1 && allocs==22);
    assert(c[0].channelID==1 && c[0].fromRed==11 && c[0].fromGreen==22 && c[0].fromBlue==33);
    assert(c[1].channelID==2 && c[1].fromRed==44 && c[1].fromGreen==55 && c[1].fromBlue==66);
    test_free(c); assert(!nlive);
    puts("PASS: legacy RGB/HSV, channel order, ten growth failures, 22 modern allocation failures and empty inputs");
    return 0;
}
