// Upper bound for a cleaning pass: C source with comments out, splices joined, blanks collapsed and empty lines dropped.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char** argv)
{
    FILE* const f = fopen(argv[1], "rb");
    const int mode = argc > 3 ? atoi(argv[3]) : 2; // 1: comments and splices only; 2: blanks and empty lines too
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    char* const s = calloc((size_t)n + 16u, 1u);
    if (fread(s, 1u, (size_t)n, f) != (size_t)n) { return 2; }
    char* const o = malloc((size_t)n + 16u);
    long k = 0;
    bool bol = true;
    bool pend = false;
    for (long i = 0; i < n;)
    {
        const char c = s[i];
        if (c == '\\' && s[i + 1] == '\n') { i += 2; pend = true; continue; }
        if (c == '/' && s[i + 1] == '*')
        {
            i += 2;
            while (i < n && !(s[i] == '*' && s[i + 1] == '/')) { i += 1; }
            i += 2;
            pend = true;
            continue;
        }
        if (c == '/' && s[i + 1] == '/') { while (i < n && s[i] != '\n') { i += 1; } continue; }
        if (c == '\n')
        {
            if (!(mode == 2 && bol)) { o[k++] = '\n'; }
            bol = true;
            pend = false;
            i += 1;
            continue;
        }
        if (mode == 2 && (c == ' ' || c == '\t' || c == '\r' || c == '\f')) { pend = true; i += 1; continue; }
        if (pend && (!bol || mode == 1)) { o[k++] = ' '; }
        pend = false;
        bol = bol && (c == ' ' || c == '\t');
        if (c == '"' || c == '\'')
        {
            o[k++] = c;
            i += 1;
            while (i < n && s[i] != c && s[i] != '\n')
            {
                if (s[i] == '\\') { o[k++] = s[i++]; }
                o[k++] = s[i++];
            }
            if (s[i] == c) { o[k++] = c; i += 1; }
            continue;
        }
        o[k++] = c;
        i += 1;
    }
    FILE* const g = fopen(argv[2], "wb");
    fwrite(o, 1u, (size_t)k, g);
    fclose(g);
    printf("%s: %ld -> %ld bytes\n", argv[1], n, k);
    return 0;
}
