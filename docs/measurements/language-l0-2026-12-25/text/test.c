#include "text.h"
#include "files.h"
#include <sys/mman.h>
#include <unistd.h>

static Tokens v, r;
static TNames nv, nr;
static unsigned trials, failures;
static uint64_t tokens, bytes;
static unsigned mismatches;
static void compare(const uint8_t* s, unsigned n, const char* what, int expect)
{
    ++trials;
    bool a = plain_scan(&nr, &r, s, n);
    bool b = t_scan(&nv, &v, s, n);
    unsigned i = 0;
    while (i < r.count && i < v.count && r.kind[i] == v.kind[i] && r.off[i] == v.off[i])
    {
        if (v.kind[i] <= T_REAL || v.kind[i] >= T_CODE)
        {
            TEntry x = nr.entry[r.id[i]], y = nv.entry[v.id[i]];
            if (r.id[i] != v.id[i] || x.length != y.length || x.value != y.value || x.kind != y.kind || memcmp(x.spelling, y.spelling, x.length))
            {
                break;
            }
        }
        ++i;
    }
    bool ok = a == b && r.count == i && v.count == i && r.error == v.error && r.fault == v.fault && (!a || nr.count == nv.count) &&
              (expect < 0 || r.error == expect) && r.kind[r.count] == T_EOF && v.kind[v.count] == T_EOF && r.off[r.count] == n && v.off[v.count] == n;
    if (!ok)
    {
        unsigned p = r.off[i] < v.off[i] ? r.off[i] : v.off[i];
        if (p > n)
        {
            p = n;
        }
        fprintf(stderr, "%s case %u length %u token %u expected %d reference %u %u@%u error %d/%u vector %u %u@%u error %d/%u\n", what, trials, n, i, expect,
                r.count, r.kind[i], r.off[i], r.error, r.fault, v.count, v.kind[i], v.off[i], v.error, v.fault);
        for (unsigned j = p > 50 ? p - 50 : 0; j < p + 60 && j < n; ++j)
        {
            fprintf(stderr, "%s%02x", j == p ? "|" : " ", s[j]);
        }
        fputc('\n', stderr);
        if (++mismatches == 6)
        {
            exit(1);
        }
    }
    tokens += r.count;
    bytes += n;
    failures += !a;
}
static void report(const char* phase)
{
    printf("%s cases %u bytes %llu tokens %llu refusals %u mismatches %u\n", phase, trials, (unsigned long long)bytes, (unsigned long long)tokens, failures,
           mismatches);
    tokens = bytes = trials = failures = 0;
}

static uint64_t state = 0x539d1dc43e97bbedull;
static uint32_t random32(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state >> 32;
}
static const char* const specimens[] = {"foo   0x1e+1.x  1.0e-3  1_000  0b110_010 0o76 1000000000 12..100\n",
                                        "a>>=b; // ; \xff \"\n  b/= c!=d \t // \xff\n",
                                        "\"a\\q \\/\\/ .. ; \xc3\xa8\" \t '\\q' ''' 'a' ';' '\\x00' '\\u{10ffff}'\n",
                                        "==!====>>>===><<=>><>=><<<<... ...(//)\n",
                                        "// a \"quote\"\n\ta#\n",
                                        " a ; ; \n",
                                        " \"abc // \"\n",
                                        "000.01e+000 x1.0 abcE+3 18446744073709551615 0xffffffffffffffff\n",
                                        "a \"ok\" '\x7f' '\"' ",
                                        "e+2 1..5 '\t' '^' '\"\"'",
                                        " \r// comment\n;\n",
                                        "m______ ;\r\n loop (flag) { x <<= 1;\n}\n",
                                        "'\\n' '\\r' '\\0' '\\t' '\\\\' '\\/' '\\u{20}' "};
static const struct
{
    const char* text;
    int error;
} planted[] = {{" \xff", TX_BYTE},
               {"\001", TX_BYTE},
               {"\177", TX_BYTE},
               {"a $", TX_BYTE},
               {"#x", TX_BYTE},
               {";\t ;", TX_SEMI},
               {"x; \" ; \" ;", TX_SEMI},
               {"a; // ;\nb;c;", TX_SEMI},
               {"\"unterminated", TX_STRING},
               {"\"xx\n\"", TX_STRING},
               {"\" // \"", TX_STRING},
               {"'\n'", TX_CHAR},
               {"'\"'", TX_CHAR},
               {"'aa'", TX_CHAR},
               {"''", TX_CHAR},
               {"'\\q", TX_CHAR},
               {"'\\b'", TX_ESCAPE},
               {"\"\\x3\"", TX_ESCAPE},
               {"'\\u{d800}'", TX_ESCAPE},
               {"'\\u{110000}'", TX_ESCAPE},
               {"'\\u{0000000}'", TX_ESCAPE},
               {"\"\\u{}\"", TX_ESCAPE},
               {"1_0_", TX_NUMBER},
               {"12__3", TX_NUMBER},
               {"0o8", TX_NUMBER},
               {"0x", TX_NUMBER},
               {"0b_1", TX_NUMBER},
               {"2.0e-", TX_NUMBER},
               {"' 4.1", TX_CHAR},
               {"3065E5.1", TX_NUMBER},
               {"2e+3.4", TX_NUMBER},
               {"0x10000000000000000", TX_OVERFLOW},
               {"18446744073709551616", TX_OVERFLOW},
               {"abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz0123456789_a", TX_NAME},
               {"abcdefghijklmnopqrstuvwxyzabcdefghijklmnopqrstuvwxyz0123456789_", TX_OK},
               {"// a; ; \xff\n\"\\q \\// \"\t '\\q' ''' '\\x41' '\\u{1F600}'", TX_OK}};

static unsigned* initialv;
static void fresh(void)
{
    memcpy(nv.slots, initialv, 65536 * sizeof(unsigned));
    memset(nv.keys, 0, T_HOT * 32);
    t_release(&nr);
    check(plain_init(&nr), "plain restart");
    nv.count = T_LIMIT;
}
// Keep both inputs alive. Exercise growth, identical long prefixes and
// ID stability on the same names in a different order in the next file.
static void resize_test(void)
{
    char* files[2];
    check(t_init(&nv) && plain_init(&nr), "resize init");
    enum
    {
        NAMES = 120000
    };
    for (unsigned i = 0; i < 2; ++i)
    {
        files[i] = malloc(NAMES * 64);
        check(files[i] != NULL, "resize");
        unsigned n = 0;
        for (unsigned j = 0; j < NAMES; ++j)
        {
            unsigned k = i ? NAMES - 1 - j : j;
            int length = snprintf(files[i] + n, 64, (k % 3) ? "n_%u " : "common_prefix_for_long_names_abcdefgh_%u\n", k);
            check(length > 0 && length < 64, "name");
            n += length;
        }
        compare((const uint8_t*)files[i], n, "grow", TX_OK);
        check(nv.count == T_LIMIT + NAMES, "reordered");
    }
    report("resize");
    t_release(&nv);
    t_release(&nr);
    free(files[0]);
    free(files[1]);
}
static void synthetic(unsigned rounds)
{
    check(t_init(&nv) && plain_init(&nr), "tables");
    initialv = malloc(65536 * sizeof(unsigned));
    check(initialv != NULL, "initial tables");
    memcpy(initialv, nv.slots, 65536 * sizeof(unsigned));
    unsigned page = sysconf(_SC_PAGESIZE);
    unsigned cap = 32 * page;
    uint8_t* region = mmap(NULL, cap + 2 * page, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    check(region != MAP_FAILED && !mprotect(region + page, cap, PROT_READ | PROT_WRITE), "mapping");
    uint8_t* bound = region + page + cap;
    for (unsigned k = 0; k < sizeof(planted) / sizeof(*planted); ++k)
    {
        for (unsigned i = 0; i < 64; ++i)
        {
            unsigned n = i + strlen(planted[k].text);
            memset(bound - n, ' ', i);
            memcpy(bound - n + i, planted[k].text, n - i);
            fresh();
            compare(bound - n, n, "planted", planted[k].error);
        }
    }
    report("faults-and-controls");
    for (unsigned i = T_OPEN; i < T_CODE; ++i)
    {
        for (unsigned j = T_OPEN; j < T_CODE; ++j)
        {
            unsigned n = strlen(t_label[i]) + strlen(t_label[j]) + 64;
            uint8_t* p = bound - n;
            memset(p, ' ', 63);
            memcpy(p + 63, t_label[i], strlen(t_label[i]));
            memcpy(p + 63 + strlen(t_label[i]), t_label[j], strlen(t_label[j]));
            p[n - 1] = '\n';
            fresh();
            compare(p, n, "adjacent", -1);
        }
    }
    report("punctuation");
    for (unsigned n = 0; n <= page + 128; ++n)
    {
        uint8_t* p = bound - n;
        memset(p, 'a', n);
        for (unsigned i = 63; i < n; i += 64)
        {
            p[i] = ' ';
        }
        fresh();
        compare(p, n, "page/name", TX_OK);
        for (unsigned i = 0; i < n; ++i)
        {
            p[i] = (uint8_t)"<<=r >>= 1..5 === ....\n"[i % 23];
        }
        fresh();
        compare(p, n, "page/symbol", -1);
        for (unsigned i = 0; i < n; ++i)
        {
            p[i] = (uint8_t)random32();
        }
        fresh();
        compare(p, n, "page/raw", -1);
    }
    for (unsigned b = 1; b <= 15; ++b)
    {
        for (int extra = -65; extra <= 65; ++extra)
        {
            unsigned n = b * 8192 + extra;
            uint8_t* p = bound - n;
            memset(p, '0', n);
            p[n - 1] = '1';
            fresh();
            compare(p, n, "tile/long integer", TX_OK);
            memset(p, 'a', n);
            fresh();
            compare(p, n, "tile/name", TX_NAME);
            p[0] = '"';
            p[n - 1] = '"';
            fresh();
            compare(p, n, "tile/quotes", TX_OK);
            // Fill the destination stream at a higher density than one in
            // two and end with strings, numbers and comments at every lane.
            static const char pattern[] = "x\"\"x\"\"x\"\"; 0x123 'a' 0.3e+2 1..5 // ';\"\n";
            for (unsigned offset = 0; offset < n; offset += sizeof(pattern) - 1)
            {
                unsigned length = n - offset;
                memcpy(p + offset, pattern, length < sizeof(pattern) - 1 ? length : sizeof(pattern) - 1);
            }
            fresh();
            compare(p, n, "tile/sequence", -1);
        }
    }
    report("closed-page");
    static const char alphabet[] = "0123456789abE_xou012345 +-*=>.<&/(){}[];!%:|^~@ \r\n\t\"'\\\n  ";
    for (unsigned k = 0; k < rounds; ++k)
    {
        unsigned n = random32() % 1025;
        uint8_t* p = (k & 1) ? bound - n : region + page;
        if (k % 3 == 0)
        {
            memset(p, ' ', n);
            unsigned i = random32() % 65;
            while (i < n)
            {
                const char* a = specimens[random32() % (sizeof(specimens) / sizeof(*specimens))];
                unsigned length = strlen(a);
                memcpy(p + i, a, length > n - i ? n - i : length);
                i += length;
            }
        }
        else
        {
            for (unsigned i = 0; i < n; ++i)
            {
                unsigned v0 = random32();
                p[i] = k % 3 == 1 ? alphabet[v0 % (sizeof(alphabet) - 1)] : (v0 % 13 == 0 ? (uint8_t)v0 : (uint8_t)"ab123; \n/ \t/>==.<0"[v0 % 18]);
            }
        }
        fresh();
        compare(p, n, "random", -1);
    }
    report("random");
    check(!munmap(region, cap + 2 * page), "unmap");
    free(initialv);
    t_release(&nv);
    t_release(&nr);
}

int main(int argc, char** argv)
{
    if (argc == 3 && !strcmp(argv[1], "--two"))
    {
        Source src = load(argv[2]);
        check(t_init(&nv) && plain_init(&nr), "init");
        compare(src.bytes, src.length, argv[2], TX_SEMI);
        report("rejected");
        t_release(&nv);
        t_release(&nr);
        free(src.bytes);
    }
    else if (argc == 1 || (argc == 2 && !strcmp(argv[1], "--extra")))
    {
        if (argc == 2)
        {
            state = 0x8cf321902343dea3ull;
        }
        synthetic(argc == 2 ? 600000 : 60000);
        resize_test();
    }
    else
    {
        Source* input = calloc(argc, sizeof(*input));
        check(input && t_init(&nv) && plain_init(&nr), "init");
        for (int i = 1; i < argc; ++i)
        {
            input[i] = load(argv[i]);
            compare(input[i].bytes, input[i].length, argv[i], TX_OK);
        }
        printf("distinct %u\n", nv.count - T_LIMIT);
        report("corpus");
        t_release(&nv);
        t_release(&nr);
        for (int i = 1; i < argc; ++i)
        {
            free(input[i].bytes);
        }
        free(input);
    }
    t_free(&v);
    t_free(&r);
    return mismatches != 0;
}
