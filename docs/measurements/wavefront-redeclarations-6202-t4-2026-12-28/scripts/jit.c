// jit PROG ARGS...: runs up to 200,000 instructions more, a random number of them, and then PROG, so that samples at a fixed period differ from run to run
#include <unistd.h>
#include <x86intrin.h>
int main(int argc, char** argv)
{
    volatile unsigned x = 0;
    unsigned long long t = __rdtsc() * 0x9E3779B97F4A7C15ull;
    unsigned n = (unsigned)((t >> 32) % 200003u) / 6u;
    for (unsigned i = 0; i < n; i++) { x += i; }
    execv(argv[1], argv + 1);
    return 127;
}
