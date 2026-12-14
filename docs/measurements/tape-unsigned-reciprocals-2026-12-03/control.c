unsigned long control(unsigned long n, unsigned long divisor, long signed_value)
{
    return n / divisor + n % divisor + (n / 1024ul) + (n % 128ul)
        + (unsigned long)(signed_value / 37l) + (unsigned long)(signed_value % 17l);
}
