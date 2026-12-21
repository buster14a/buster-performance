#define S(x) #x
#define XS(x) S(x)
#define BIG 0x80000000
#define NEG -0x7FFFFFFF
#define M8 0xFFFFFFFF
#if 0x7fffffff + 0 == 2147483647 && 0x80000000 > 0 && '\377' < 0 && 'a' == 97
int pp_ok = 1;
#endif
unsigned long long u[] = {0x80000000, 0xFFFFFFFF, 0x8000000F, 0xfffffffe, 0x100000000, 0x123456789, 0xFFFFFFFFFFFFFFFF,
    0x7FFFFFFFFFFFFFFF, 0x0000000080000000, 0x00000007fffffff, 0x0001, 0x7fffffffu, 0x7fffffffU, 0x1L, 0xffUL, 0xffULL, 0x10ll,
    BIG, M8, 0X8, 0Xa, 0XF, 0x0, 00, 07, 077, 0777, 01777777, 0b0, 0b1, 0B1010, 0x7ffffff, 0x8000000, 0x10000000};
int s[] = {sizeof(0x7fffffff), sizeof(0x80000000), sizeof(0x100000000), sizeof(0xFFFFFFFFFFFFFFFF), sizeof('a'), sizeof(L'a'),
    sizeof(017777777777), sizeof(020000000000)};
int c[] = {'a', '\'', '\\', '\0', '\n', '\t', '\x7f', '\x41', '\377', '\177', '\200', '\1', '\12', '\123', '\?', '\"',
    'ab', 'abcd', L'a', L'\377', L'\x80', '0', '9', 'x', 'X', '_', ' ', '~', NEG, -0x80000000 == 0x80000000};
const char* t[] = {XS(0x80000000), XS(0xFFFFFFFF), XS(0x123456789), XS(0x7fffffffu), XS('\377'), XS('ab'), XS(L'a'), XS(BIG),
    XS(0x0000000080000000), XS(00), XS(0b101)};
int sw(unsigned x)
{
    switch (x)
    {
    case 0x80000000: return 1;
    case 0xFFFFFFFF: return 2;
    case 0x7fffffff: return 3;
    case '\377': return 4;
    case 0x8: return 5;
    }
    return 0x0;
}
int arr[0x10];
long long tail = 0xFFFFFFFF
;
int last = 0x7fffffff;