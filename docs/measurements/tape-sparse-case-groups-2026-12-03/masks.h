#include <stdint.h>
enum { mask_count=192 };
static uint64_t origin(unsigned f)
{
    static const uint64_t starts[]={0,UINT64_C(0x7fffffe0),UINT64_C(0x8000000000000000),UINT64_C(0xffffffe0),
        UINT64_C(0x7000000000000000),UINT64_C(0xffffffffffffffe0),UINT64_C(0x80000000),128};
    return starts[f%8];
}
static uint64_t selected(unsigned f)
{
    uint64_t x=UINT64_C(0x9e3779b97f4a7c15)*(f+1u);
    x^=x>>30; x*=UINT64_C(0xbf58476d1ce4e5b9); x^=x>>27;
    if (f%5==0) return UINT64_MAX>>(f%53);
    return x | UINT64_C(0x800000000000104b);
}
