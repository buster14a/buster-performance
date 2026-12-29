int main(void)
{
    return !_Generic(&u8"abc", unsigned char (*)[4]: 1, default: 0);
}
