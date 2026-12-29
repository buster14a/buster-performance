// Linux x86-64 System V public unwind types and API signatures.
#include <stddef.h>
#include <unwind.h>

typedef _Unwind_Word (*Reader)(struct _Unwind_Context *, int);
typedef void (*Writer)(struct _Unwind_Context *, int, _Unwind_Word);

_Static_assert(_Generic((_Unwind_Word)0, unsigned long: 1, default: 0), "word");
_Static_assert(_Generic((_Unwind_Sword)0, long: 1, default: 0), "sword");
_Static_assert(_Alignof(_Unwind_Word) == 8, "word alignment");
_Static_assert(_Generic(&_Unwind_GetGR, Reader: 1, default: 0), "reader");
_Static_assert(_Generic(&_Unwind_SetGR, Writer: 1, default: 0), "writer");
_Static_assert(sizeof(struct _Unwind_Exception) == 32, "exception size");
_Static_assert(_Alignof(struct _Unwind_Exception) == 16, "exception alignment");
_Static_assert(offsetof(struct _Unwind_Exception, private_1) == 16, "offset");
_Static_assert(offsetof(struct _Unwind_Exception, private_2) == 24, "offset");

struct Pair {
    _Unwind_Word value;
    _Unwind_Sword signed_value;
};
struct Pair check_pair(struct Pair, _Unwind_Word, _Unwind_Sword);
#ifdef CALLEE
struct Pair check_pair(struct Pair p, _Unwind_Word a, _Unwind_Sword b)
{
    p.value ^= a;
    p.signed_value += b;
    return p;
}
#else
int main(void)
{
    struct Pair p = {0x8000000000000002UL, -4294967297L};
    struct Pair r = check_pair(p, 0x100000001UL, 2147483648L);
    return r.value != 0x8000000100000003UL || r.signed_value != -2147483649L;
}
#endif
