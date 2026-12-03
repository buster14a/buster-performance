#ifndef BLOCK_BYTES
#define BLOCK_BYTES 8388608u
#endif
#if STYLE == 0
unsigned char storage[BLOCK_BYTES] = {0};
#elif STYLE == 1
unsigned char storage[BLOCK_BYTES] = { [BLOCK_BYTES - 1] = 7 };
#elif STYLE == 2
unsigned char storage[BLOCK_BYTES];
#else
unsigned char storage[BLOCK_BYTES] = { [BLOCK_BYTES / 2] = 5 };
#endif

unsigned long fill_and_fold(void)
{
    unsigned long hash = 0;
    for (unsigned i = 0; i < BLOCK_BYTES; ++i) {
        hash = hash * 1099511628211ul + storage[i];
        storage[i] = (unsigned char)(i * 17u + 41u);
    }
    return hash;
}
