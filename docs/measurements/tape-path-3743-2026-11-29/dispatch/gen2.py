# dispatch2.c: (0) one central indirect jump; (1) a jump at the end of each handler (musttail functions);
# (2) the same with two tables chosen by the previous token (operand-like or not); (3) central switch over (prev<<8|kind) hashed? no: (3) central with the previous kind folded in the table index (two-level 96x96 table).
N = 96
o = []
o.append('#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n')
o.append('static uint64_t counts[256];\nstatic uint8_t operandlike[256];\n')
o.append('typedef uint64_t (*Handler)(const uint8_t* p, const uint8_t* end, uint64_t acc);\n')
for mode in (1, 2):
    for tb in ('a', 'b') if mode == 2 else ('a',):
        o.append(f'static const Handler table{mode}{tb}[{N}];\n')
o.append('__attribute__((noinline)) static uint64_t finish(const uint8_t* p, const uint8_t* end, uint64_t acc) { (void)p; (void)end; return acc; }\n')
for mode in (1, 2):
    for tb in ('a', 'b') if mode == 2 else ('a',):
        for k in range(N):
            mul = k*7919+13 if tb == 'a' else k*104729+7
            o.append(f'static uint64_t h{mode}{tb}_{k}(const uint8_t* p, const uint8_t* end, uint64_t acc)\n{{\n    counts[{k}] += {k*2+1}; acc = (acc ^ {mul}) + (acc >> {k%13+1});\n')
            o.append('    if (p == end) { __attribute__((musttail)) return finish(p, end, acc); }\n')
            if mode == 1:
                o.append('    __attribute__((musttail)) return table1a[*p](p + 1, end, acc);\n}\n')
            else:
                o.append(f'    __attribute__((musttail)) return (operandlike[{k}] ? table2b : table2a)[*p](p + 1, end, acc);\n}}\n')
        labels = ', '.join(f'h{mode}{tb}_{k}' for k in range(N))
        o.append(f'static const Handler table{mode}{tb}[{N}] = {{ {labels} }};\n')
# mode 0: central dispatch via computed goto
o.append('__attribute__((noinline)) static uint64_t run0(const uint8_t* p, const uint8_t* end)\n{\n    uint64_t acc = 0;\n')
labels = ', '.join(f'&&h0_{k}' for k in range(N))
o.append(f'    static const void* const table0[{N}] = {{ {labels} }};\n')
o.append('dispatch0: if (p == end) goto done0; goto *table0[*p++];\n')
for k in range(N):
    o.append(f'h0_{k}: counts[{k}] += {k*2+1}; acc = (acc ^ {k*7919+13}) + (acc >> {k%13+1}); goto dispatch0;\n')
o.append('done0: return acc;\n}\n')
o.append('''
int main(int argc, char** argv)
{
    FILE* f = fopen(argv[1], "rb");
    static uint8_t kinds[2000000];
    size_t n = fread(kinds, 1, sizeof(kinds), f);
    fclose(f);
    int mode = atoi(argv[2]);
    int repeats = atoi(argv[3]);
    for (int i = 4; i < argc; i += 1) { operandlike[atoi(argv[i])] = 1; }
    uint64_t acc = 0;
    for (int r = 0; r < repeats; r += 1)
    {
        acc += mode == 0 ? run0(kinds, kinds + n) : mode == 1 ? table1a[kinds[0]](kinds + 1, kinds + n, 0) : table2a[kinds[0]](kinds + 1, kinds + n, 0);
    }
    printf("mode %d tokens %zu repeats %d acc %llu\\n", mode, n, repeats, (unsigned long long)acc);
    return 0;
}
''')
open('dispatch2.c','w').write(''.join(o))
