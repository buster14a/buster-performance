#include <stdint.h>

__attribute__((noinline)) int probe_frame(unsigned index)
{
    volatile uint8_t bytes[65536];
    const unsigned at = index & 65535;
    bytes[at] = (uint8_t)at;
    return bytes[at] + 1;
}

int main(int argc, char** argv)
{
    (void)argv;
    return probe_frame((unsigned)argc) != argc + 1;
}
