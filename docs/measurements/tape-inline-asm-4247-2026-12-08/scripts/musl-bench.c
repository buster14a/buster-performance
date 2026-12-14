// A workload of musl's own C code, built by clang -O2 and linked statically with each config's libc.a: formatted
// output and input, string conversion, sorting, the allocator, string functions not written in assembly, regex.
// Prints a checksum that must agree across builds.
#include <regex.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long sum;
static unsigned seed = 1;
static unsigned rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 8; }
static int cmp(const void* a, const void* b) { int x = *(const int*)a, y = *(const int*)b; return (x > y) - (x < y); }
int main(int argc, char** argv)
{
    int scale = argc > 1 ? atoi(argv[1]) : 1;
    char buf[256];
    for (int i = 0; i < 200000 * scale; i++)
    {
        int n = snprintf(buf, sizeof buf, "%d %u %x %.6g %s %08.3f", i, rnd(), rnd(), i * 1.37, "abc", i / 7.0);
        sum += n + (unsigned char)buf[n - 1];
        sum += (unsigned long long)(strtod(buf + n - 8, NULL) * 1000) + strtoul(buf, NULL, 10);
    }
    int count = 300000 * scale;
    int* v = malloc(sizeof(int) * count);
    for (int i = 0; i < count; i++) v[i] = (int)rnd();
    qsort(v, count, sizeof(int), cmp);
    sum += (unsigned)v[count / 2];
    free(v);
    void* p[512] = { 0 };
    for (int i = 0; i < 2000000 * scale; i++)
    {
        unsigned k = rnd() & 511;
        free(p[k]);
        p[k] = malloc(16 + (rnd() & 1023));
        ((char*)p[k])[0] = (char)i;
    }
    for (int k = 0; k < 512; k++) free(p[k]);
    static char text[1 << 16];
    for (int i = 0; i < (int)sizeof text - 1; i++) text[i] = "abcdefghij klmnopqrstuvwxyz,.0123456789"[rnd() % 39];
    for (int i = 0; i < 400 * scale; i++)
    {
        text[rnd() % (sizeof text - 1)] = ' ';
        sum += strspn(text, "abcdefghij") + strcspn(text, "0") + (size_t)(strstr(text, "q7k") ? 1 : 0) + (size_t)(strpbrk(text, ".,") - text);
        char* t = strtok(strcpy(buf, "alpha beta, gamma.delta epsilon"), " ,.");
        while (t != NULL) { sum += strlen(t); t = strtok(NULL, " ,."); }
    }
    regex_t re;
    regcomp(&re, "([a-z]+)[0-9]{2,}( [a-j]*)?", REG_EXTENDED);
    for (int i = 0; i < 300 * scale; i++)
    {
        regmatch_t m[3];
        const char* s = text + (rnd() % 60000);
        int found = 0;
        while (found < 20 && regexec(&re, s, 3, m, 0) == 0 && m[0].rm_eo > 0) { sum += m[0].rm_eo - m[1].rm_so; s += m[0].rm_eo; found++; }
    }
    regfree(&re);
    printf("%llu\n", sum);
    return 0;
}
