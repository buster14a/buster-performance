// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.

static W state = 72893740823981129UL;

static W next(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static U sample(void)
{
    const W high = next();
    return ((U)high << 64) | next();
}

int main(void)
{
    U values[128] = { 0, 1, 2, 3, (U)-1, (U)-2, (U)-3 };
    int count = 7;
    const int bits[] = { 7, 8, 15, 16, 31, 32, 63, 64, 65, 95, 96, 126, 127 };
    for (unsigned i = 0; i < sizeof(bits) / sizeof(bits[0]); i += 1)
    {
        const U v = (U)1 << bits[i];
        values[count++] = v;
        values[count++] = v - 1;
        values[count++] = v + 1;
        values[count++] = -v;
        values[count++] = -v - 1;
    }

    const unsigned variants = sizeof(ops) / sizeof(ops[0]);
    W total = 0;
    int result = 0;
    for (unsigned i = 0; i < variants && result == 0; i += 1)
    {
        for (int j = 0; j < count * count + 1024 && result == 0; j += 1)
        {
            const U x = j < count * count ? values[j / count] : sample();
            const U y = j < count * count ? values[j % count] : sample();
            U z;
            const int flag = ops[i].f(x, y, &z);
            const W row[] = { (W)flag, (W)z, (W)(z >> 64) };
            result = fwrite(row, sizeof(row), 1, stdout) == 1 ? 0 : 2;
            total += 1;
        }
    }
    fprintf(stderr, "%u variants, %lu comparisons\n", variants, total);
    return result;
}
