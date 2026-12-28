#include <string.h>

float combined(const float*, unsigned char*, const unsigned char*, int);

int main(void)
{
    const float x[3] = { 0x1p25f, -0x1p25f, 1.0f };
    const unsigned char input[] = { 7, 9, 2, 1, 33, 72 };
    for (int n = 0; n <= 3; ++n)
    {
        unsigned char out[5] = { 0 };
        unsigned char ref[5] = { 0 };
        float s = 0;
        for (int i = 0; i < n; ++i)
        {
            ref[i] = input[i * STEP];
            s += x[i];
        }
        if (WIDE && n == 3)
        {
            s = 0;
        }
        if (combined(x, out, input, n) != s || memcmp(out, ref, sizeof(out)))
        {
            return 1;
        }
    }
    return 0;
}
