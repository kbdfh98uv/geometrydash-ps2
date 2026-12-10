/* Host only. Production decompression code is inserted by Python. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <zlib.h>
#define output_log(...) ((void)0)
/* PRODUCTION_DECOMPRESS */

static unsigned char *read_bytes(const char *path, size_t *n) {
    FILE *f = fopen(path,"rb");
    assert(f && !fseek(f,0,SEEK_END));
    long size = ftell(f);
    assert(size>=0 && !fseek(f,0,SEEK_SET));
    *n = (size_t)size;
    unsigned char *data = malloc(*n+1);
    assert(data && fread(data,1,*n,f)==*n);
    fclose(f);
    return data;
}
int main(int argc, char **argv) {
    assert(argc==3 || argc==4);
    size_t n;
    unsigned char *input=read_bytes(argv[1],&n);
    assert(n<=INT_MAX);
    if (argc==4) {
        assert(n>=4 && !strcmp(argv[3],"base64"));
        input[n]=0;
        fix_base64_url((char *)input);
        size_t cap=(n/4)*3;
        unsigned char *decoded=malloc(cap+1);
        assert(decoded);
        decoded[cap]=0xa5;
        int written=base64_decode((const char *)input,decoded);
        assert(written>0 && (size_t)written<=cap && decoded[cap]==0xa5);
        free(input);
        input=decoded;
        n=(size_t)written;
    }
    uLongf length=123;
    char *out=decompress_data(input,(int)n,&length);
    if (!strcmp(argv[2],"-")) {
        assert(!out && length==0);
    } else {
        size_t expected_n;
        unsigned char *expected=read_bytes(argv[2],&expected_n);
        assert(out && length==expected_n && out[length]==0);
        assert(!memcmp(out,expected,expected_n));
        free(expected);
    }
    free(out);
    free(input);
    return 0;
}
