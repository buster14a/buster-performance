int main(void)
{
    int value = 7;
    int *pointer = 1;
    long integer = &value;
    return (unsigned long)pointer != 1 || integer != (long)&value;
}
