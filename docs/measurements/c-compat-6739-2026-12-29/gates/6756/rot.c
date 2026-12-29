_Static_assert(__builtin_rotateleft32(1u, 32u) == 1u, "l32");
_Static_assert(__builtin_rotateright32(1u, 33u) == 0x80000000u, "r32");
_Static_assert(__builtin_rotateleft64(0xf000000000000000ul, 4ul) == 15ul, "l64");
_Static_assert(__builtin_rotateright64(2ul, 66ul) == 0x8000000000000000ul, "r64");
int main(void)
{
    volatile unsigned index = 32;
    volatile unsigned x = 1u;
    volatile unsigned long y = 2ul;
    return __builtin_rotateleft32(x++, index++) != 1u ||
           __builtin_rotateright32(x++, index++) != 1u ||
           __builtin_rotateleft64(y++, 64ul) != 2ul ||
           __builtin_rotateright64(y++, 65ul) != 0x8000000000000001ul ||
           x != 3u || y != 4ul || index != 34u;
}
