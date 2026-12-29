int main(void)
{
    const int seed = 0;
    typeof_unqual(seed) value = seed;
    value = 2;
    return sizeof value != sizeof(int) || value != 2;
}
