// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Hash radlink objects built at different times. lnk_config.c prints __TIME__
// next to __DATE__. Require one adjacent pair of NUL-terminated strings,
// allowing either compiler order. Report the offsets and preserve the original.
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char bytes[16 << 20];

static bool digit(unsigned char ch)
{
    return ch >= '0' && ch <= '9';
}

static bool clock_text(const unsigned char* p)
{
    return p[2] == ':' && p[5] == ':' && p[8] == 0 &&
           digit(p[0]) && digit(p[1]) && digit(p[3]) && digit(p[4]) && digit(p[6]) && digit(p[7]) &&
           (p[0] - '0') * 10 + p[1] - '0' < 24 && p[3] < '6' && p[6] < '6';
}

static bool date_text(const unsigned char* p)
{
    static const char months[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
    bool month = false;
    for (int i = 0; i < 36; i += 3)
    {
        month |= memcmp(p, months + i, 3) == 0;
    }
    const int day = (p[4] == ' ' ? 0 : (p[4] - '0') * 10) + p[5] - '0';
    return month && p[3] == ' ' && p[6] == ' ' && p[11] == 0 &&
           (p[4] == ' ' || digit(p[4])) && digit(p[5]) && day > 0 && day <= 31 &&
           digit(p[7]) && digit(p[8]) && digit(p[9]) && digit(p[10]);
}

int main(int argc, char** argv)
{
    int status = 1;
    FILE* const file = argc == 2 ? fopen(argv[1], "rb") : NULL;
    if (file != NULL)
    {
        const size_t n = fread(bytes, 1, sizeof(bytes), file);
        const bool ok = feof(file) && !ferror(file);
        size_t hits = 0;
        for (size_t i = 1; i + 21 <= n; ++i)
        {
            unsigned char* const p = bytes + i;
            if (p[-1] == 0 && ((clock_text(p) && date_text(p + 9)) || (date_text(p) && clock_text(p + 12))))
            {
                fprintf(stderr, "%s\t%zu\t%s\t%s\n", argv[1], i, p, p + strlen((const char*)p) + 1);
                ++hits;
                memset(p, 0, 21);
            }
        }
        if (fclose(file) == 0 && ok && hits == 1 && fwrite(bytes, 1, n, stdout) == n && fflush(stdout) == 0)
        {
            status = 0;
        }
    }
    return status;
}
