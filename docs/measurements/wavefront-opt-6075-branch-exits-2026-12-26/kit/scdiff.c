// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Generate initialized, terminating expressions with sequenced observable operations.
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    const unsigned seed = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 1;
    const unsigned n = 160;
    srand(seed);
    puts("#include <stdio.h>\n"
         "volatile unsigned h;\n"
         "static unsigned bit(unsigned v,unsigned x){ h=h*33+v; return x&v; }\n"
         "static unsigned live(unsigned v){ h=h*17+v; return v; }");
    for (unsigned i = 0; i < n; ++i)
    {
        const unsigned m = 2 + rand()%10;
        char buf[5000], t[5200];
        size_t used = 0;
        const unsigned group = 2 + rand()%(m-1);
        for (unsigned j = 0; j < m; ++j)
        {
            const char *atom[] = {
                "bit(%u,x)", "bit(%u,x)", "bit(%u,x)", "!bit(%u,x)", "x & %u",
                "!!(x&%u)", "1", "0", "live(0)", "live(1)", "(h ^= %u)",
                "(x ^= %u)", "(x & %u ? live(0) : live(x))", "(double)(x & %u)",
                "(x++, bit(%u,x))", "(bit(%u,x) && live(x))", "(x & %u) != 0", "x < %u"
            };
            const char *fmt = atom[rand()%(sizeof(atom)/sizeof(*atom))];
            if (j != 0)
            {
                used += (size_t)sprintf(buf+used, "%s", i%3==0 ? " && " : i%3==1 ? " || " : rand()%2 ? " && " : " || ");
            }
            if (i%2 && j == 0)
            {
                buf[used++] = '(';
            }
            used += (size_t)sprintf(buf+used, fmt, 1u << (rand()%5));
            if (i%2 && j+1 == group)
            {
                buf[used++] = ')';
            }
        }
        buf[used] = 0;
        const char *pattern[] = {
            "if (%s) r += 991; else r -= 179;",
            "r += (%s);",
            "if (!(%s)) r += 17; else if (x==4) r+=8; else r+=13;",
            "if (%s) { r=7; if (x&1) r+=19; }",
            "r = (%s) ? live(2) : live(3);",
            "for (; %s; ) { if (++r >= 4) break; x ^= r; }",
            "do { if (++r >= 4) break; x ^= r; } while (%s);",
            "while (%s) { if (++r >= 4) break; x ^= r; }",
            "if (%s) { r = live(5); } else { r = live(6); }",
            "r ^= ((%s) || (x & 2)) + 11;",
            "if (x & 1) { if (%s) r=12; else r=13; } else r=18;",
            "if (%s) goto take; r+=25; take: r+=7;",
        };
        sprintf(t, pattern[rand()%(sizeof(pattern)/sizeof(*pattern))], buf);
        printf("unsigned f%u(unsigned x){ unsigned r=0; %s return r*53+x; }\n", i, t);
    }
    puts("int main(void){for (unsigned x=0;x<32;++x){unsigned y;");
    for (unsigned i = 0; i < n; ++i)
    {
        printf("h=7; y=f%u(x); printf(\"%u %%u %%u %%u\\n\",x,y,h);\n", i, i);
    }
    puts("} return 0;}");
    return 0;
}
