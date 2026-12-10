/* Host only: frozen reference from commit 7c6a11a, plus production reader. */
#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *reference_metadata(const char *levelString, const char *key) {
    if (!levelString || !key) return NULL;

    // Find the first semicolon, which separates metadata from objects
    const char *end = strchr(levelString, ';');
    if (!end) return NULL;

    // We'll scan only the metadata portion
    size_t metadataLen = end - levelString;
    char *metadata = malloc(metadataLen + 1);
    if (!metadata) return NULL;

    strncpy(metadata, levelString, metadataLen);
    metadata[metadataLen] = '\0';

    // Tokenize metadata by comma
    char *token = strtok(metadata, ",");
    while (token) {
        if (strcmp(token, key) == 0) {
            char *value = strtok(NULL, ",");  // get value after key
            if (!value) break;

            // Copy and return value
            char *result = strdup(value);
            free(metadata);
            return result;
        }
        token = strtok(NULL, ",");
    }
    
    free(metadata);
    return NULL;
}


static unsigned calls, fail_at;
static size_t bytes;
static void *tracked_malloc(size_t n) {
    ++calls; bytes += n;
    if (calls == fail_at) return NULL;
    return malloc(n);
}
#define malloc tracked_malloc
/* PRODUCTION_LOOKUP */
#undef malloc

static unsigned cases;
static void compare(const char *s,const char *key) {
    char *expected=reference_metadata(s,key);
    calls=0; bytes=0; fail_at=0;
    char *actual=get_metadata_value(s,key);
    if(expected) {
        assert(actual && !strcmp(expected,actual));
        assert(calls==1 && bytes==strlen(expected)+1);
        free(actual);
        calls=0; bytes=0; fail_at=1;
        assert(!get_metadata_value(s,key) && calls==1);
    } else {
        assert(!actual && !calls && !bytes);
    }
    fail_at=0;
    free(expected);
    ++cases;
}
static unsigned rng=0x505332u;
static unsigned next_random(void) { rng=rng*1664525u+1013904223u; return rng; }
int main(int argc,char **argv) {
    const char *examples[]={"", ";", ",,,;", "a,b", "a,b;", "a,,,b;",
        "a,,,;", ",a,b,a,c;", "x,a,b;", "ab,c;a,b;", "a, b ;",
        "a,a,b;", "a,;a,b", "a,b;;a,c", "a,0,0,x;", "a,b,c,d;", ";;"};
    const char *keys[]={"", "a","b","ab","x","0"," b ","missing"};
    compare(NULL,"a"); compare("a,b;",NULL);
    for(unsigned i=0;i<sizeof(examples)/sizeof(*examples);++i)
        for(unsigned j=0;j<sizeof(keys)/sizeof(*keys);++j) compare(examples[i],keys[j]);
    const char alphabet[]="aab0, ;x";
    for(int i=0;i<10000;++i) {
        char s[96];
        unsigned n=next_random()%95;
        for(unsigned j=0;j<n;++j) s[j]=alphabet[(next_random()>>16)%(sizeof(alphabet)-1)];
        s[n]=0;
        for(unsigned j=0;j<sizeof(keys)/sizeof(*keys);++j) compare(s,keys[j]);
    }
    for(int i=1;i<argc;++i) {
        FILE *f=fopen(argv[i],"rb");
        assert(f && !fseek(f,0,SEEK_END));
        long n=ftell(f); assert(n>=0 && !fseek(f,0,SEEK_SET));
        char *s=malloc((size_t)n+1);
        assert(s && fread(s,1,(size_t)n,f)==(size_t)n);
        s[n]=0; fclose(f);
        char key[16];
        for(int k=1;k<=38;++k) { snprintf(key,sizeof(key),"kS%d",k); compare(s,key); }
        for(int k=1;k<=40;++k) { snprintf(key,sizeof(key),"kA%d",k); compare(s,key); }
        compare(s,"missing");
        free(s);
    }
    printf("PASS: %u metadata comparisons, %d original levels, one exact allocation per hit, zero on misses\n",cases,argc-1);
    return 0;
}
