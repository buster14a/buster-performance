#if BUSTER_CASE == 1
#pragma pack(push, outer, 2)
#pragma pack(push, inner, 1)
struct packed { char c; int i; };
#pragma pack(pop, outer)
struct restored { char c; double d; };
int main(void)
{
    return sizeof(struct packed) != 5 || sizeof(struct restored) != 16;
}
#elif BUSTER_CASE == 2
#define DO(x) _Pragma(#x)
#define ITEM 17
DO(push_macro("ITEM"))
#undef ITEM
#define ITEM 4
DO(pop_macro("ITEM"))
int main(void)
{
    return ITEM != 17;
}
#elif BUSTER_CASE == 3
int f(int x) { return x + 3; }
#pragma weak g = f
#elif BUSTER_CASE == 4
int x = 7;
#pragma weak y = x
#else
#error "define BUSTER_CASE as 1..4"
#endif
