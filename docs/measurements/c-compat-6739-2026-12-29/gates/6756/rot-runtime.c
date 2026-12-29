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
