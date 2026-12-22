// simcache FILE...: misses of a phrase table by entries and ways, from recorded (key, bind, ex) lookups; refusals that are not kept count apart.
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <immintrin.h>
int main(int c, char** v)
{
    static const int E[] = { 64, 128, 256, 512, 1024 };
    printf("%-8s %8s", "", "lookups"); for (int e = 0; e < 5; e++) printf("   %4dx1 %4dx2", E[e], E[e] / 2); printf("\n");
    for (int a = 1; a < c; a++)
    {
        FILE* f = fopen(v[a], "rb"); if (!f) continue; fseek(f, 0, SEEK_END); long n = ftell(f) / 24; rewind(f); uint64_t (*r)[3] = malloc(n * 24); if (fread(r, 24, n, f) != (size_t)n) return 1; fclose(f);
        const char* b = strrchr(v[a], '_') + 1; printf("%-8.*s %8ld", (int)(strlen(b) - 4), b, n);
        for (int e = 0; e < 5; e++) for (int w = 1; w <= 2; w++)
        {
            static uint64_t t[1024][3]; static uint8_t mru[1024]; memset(t, 0, sizeof t); memset(mru, 0, sizeof mru); long miss = 0; const uint32_t m = E[e] / w - 1;
            for (long i = 0; i < n; i++)
            {
                uint32_t h = (uint32_t)_mm_crc32_u64(r[i][1], r[i][0]) & m; int hit = 0;
                for (int k = 0; k < w; k++) if (!memcmp(t[h * w + k], r[i], 24)) { hit = 1; mru[h] = k; break; }
                if (!hit) { miss++; int k = w == 1 ? 0 : !mru[h]; memcpy(t[h * w + k], r[i], 24); mru[h] = k; }
            }
            printf(" %7ld", miss);
        }
        printf("\n"); free(r);
    }
}
