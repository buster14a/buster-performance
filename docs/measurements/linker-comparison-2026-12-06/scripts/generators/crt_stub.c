/* Stands in for a C runtime in the PE lane: the synth program's libc calls and an entry. Nothing runs it. */
int main(int argc, char** argv);
int printf(const char* format, ...)
{
    (void)format;
    return 0;
}
void* memset(void* destination, int value, unsigned long long size)
{
    unsigned char* bytes = (unsigned char*)destination;
    for (unsigned long long i = 0; i < size; i += 1)
    {
        bytes[i] = (unsigned char)value;
    }
    return destination;
}
int _fltused = 0;
int mainCRTStartup(void)
{
    return main(1, 0);
}
