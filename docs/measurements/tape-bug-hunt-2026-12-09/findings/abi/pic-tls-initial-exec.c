// -fPIC: the tape path reaches every thread-local object through the initial-exec model (R_X86_64_GOTTPOFF);
// clang and the full pipeline use the general/local-dynamic models (R_X86_64_TLSGD/TLSLD + __tls_get_addr).
// A shared library built from the tape object is marked DF_STATIC_TLS and dlopen() refuses it once its TLS block
// doesn't fit the static TLS surplus. Build: see pic-tls-initial-exec.sh
#ifdef LIB
_Thread_local char big[1 << 20];
_Thread_local int counter = 5;
int bump(int k) { big[k] += k; counter += big[k]; return counter; }
#else
#include <stdio.h>
#include <dlfcn.h>
int main(int argc, char **argv)
{
    void *h = dlopen(argv[1], RTLD_NOW);
    if (!h) { printf("dlopen failed: %s\n", dlerror()); return 1; }
    int (*bump)(int) = (int (*)(int))dlsym(h, "bump");
    printf("%d %d\n", bump(3), bump(4));
    return 0;
}
#endif
