int main(void)
{
    auto value = 3L;
    return sizeof(value) != sizeof(long);
}
