// Development tool: pass A's reading of a text as a string of marks, one a byte: 'c' a comment's byte, 't' a
// literal's byte after its opening quote, '#' a directive line's first character, '.' anything else.
//   scanmarks [--c23] < file-with-one-text-per-line (C escapes: \n \r \t \\ \" \')
#define _GNU_SOURCE
#include "buster/compiler/c_direct.h"
#include "buster/compiler/c_direct_lex.c"

int main(int argc, char** argv)
{
    const bool c23 = argc > 1 && strcmp(argv[1], "--c23") == 0;
    const uint8_t raw = argc > 1 && strcmp(argv[1], "--raw") == 0 ? 1u : 0u;
    static char line[1 << 16];
    static uint8_t text[1 << 16];
    static char marks[1 << 16];
    static uint64_t masks[(2 * 256 + 2) * 2];
    static uint32_t directives[BUSTER_FSCAN_DIRECTIVES];
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        size_t n = 0;
        for (const char* p = line; *p != 0 && *p != '\n'; p += 1)
        {
            if (*p == '\\')
            {
                p += 1;
                text[n++] = *p == 'n' ? '\n' : *p == 'r' ? '\r' : *p == 't' ? '\t' : (uint8_t)*p;
            }
            else
            {
                text[n++] = (uint8_t)*p;
            }
        }
        memset(text + n, 0, 256);
        FastScan scan = { .masks = masks, .directives = directives, .step_blocks = 256 };
        fast_scan_start(&scan, 0, true);
        (void)fast_scan_step(&scan, text, n, 0, raw, c23);
        for (size_t i = 0; i < n; i += 1)
        {
            const uint64_t* const m = fast_scan_words(&scan, i >> 6);
            marks[i] = ((m[0] >> (i & 63)) & 1) != 0 ? 'c' : ((m[1] >> (i & 63)) & 1) != 0 ? 't' : '.';
        }
        for (uint32_t d = 0; d < scan.directive_count; d += 1) { marks[scan.directives[d]] = '#'; }
        marks[n] = 0;
        printf("    { \"");
        for (const char* p = line; *p != 0 && *p != '\n'; p += 1) { putchar(*p); if (*p == '"' ) {} }
        printf("\",\n      \"%s\", %u, %u },\n", marks, (unsigned)scan.leave, scan.doubt_count);
    }
    return 0;
}
