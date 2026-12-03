#include "git-compat-util.h"
#include "hash.h"
#include <inttypes.h>

int git_oid_probe(const struct object_id *, const struct object_id *);
enum { keys=4096, passes=256 };
static struct object_id left[keys], right[keys];
static unsigned inputs[keys];

int main(int argc, char **argv)
{
    if (argc!=2) return 1;
    FILE *in=fopen(argv[1],"rb");
    if (!in) return 2;
    for (unsigned i=0;i<keys;i++) {
        if (fread(left[i].hash,1,20,in)!=20) return 3;
        left[i].algo=GIT_HASH_SHA1;
    }
    if (fgetc(in)!=EOF || ferror(in) || fclose(in)) return 4;
    unsigned r=0x38a2fc17u;
    uint64_t expected=0, digest=0;
    for (unsigned i=0;i<keys;i++) {
        r ^= r<<13; r ^= r>>17; r ^= r<<5;
        right[i]=left[i];
        if (EARLY || (r&3u)==0) right[i]=left[(i+1u+r%(keys-1u))%keys];
        else if ((r&3u)==1) right[i].hash[(r>>7)%20u]^=0x80u;
        inputs[i]=i;
        int sign=0;
        for (unsigned k=0;k<sizeof(left[i].hash);k++) {
            if (left[i].hash[k]!=right[i].hash[k]) { sign=(left[i].hash[k]>right[i].hash[k])?1:-1; break; }
        }
        expected+=(unsigned)(GIT_ORDER?sign+1:sign==0);
    }
    for (unsigned i=keys-1;i>0;--i) {
        r ^= r<<13; r ^= r>>17; r ^= r<<5;
        unsigned j=r%(i+1), tmp=inputs[i]; inputs[i]=inputs[j]; inputs[j]=tmp;
    }
    for (unsigned k=0;k<passes;k++) {
        uint64_t n=0;
        for (unsigned i=0;i<keys;i++) {
            unsigned j=inputs[i];
            int v=git_oid_probe(&left[j],&right[j]);
            n+=(unsigned)(GIT_ORDER?(v>0)-(v<0)+1:v);
        }
        if (n!=expected) return 5;
        digest=digest*UINT64_C(1099511628211)+n;
    }
    printf("%016" PRIx64 "\n",digest);
    return 0;
}
