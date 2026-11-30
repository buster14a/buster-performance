/* glibc's __SOCKADDR_ARG: a parameter of the typedef's type takes a pointer of any member's type, in the
   register a pointer takes. */
struct in4 { int family; int address; };
struct in6 { int family; long address[2]; };
typedef union { struct in4* restrict v4; struct in6* restrict v6; const void* any; } Address __attribute__((__transparent_union__));
typedef long (*TakeAddress)(Address, int);
static long family_of(void* p, int k) { return *(int*)p * 100 + k; }
extern long elsewhere(Address a, int k);
long run(long x)
{
    TakeAddress volatile take = (TakeAddress)family_of;
    struct in4 a = { (int)x, 7 };
    struct in6 b = { (int)x + 2, { 1, 2 } };
    return take(&a, 1) + take(&b, 20) * 3 + take((const void*)&b, 300) * 5 + elsewhere(&b, 4000) * 7 + (long)sizeof(Address);
}
long elsewhere(Address a, int k) { TakeAddress volatile take = (TakeAddress)family_of; return take(a, k + 1); }
