# dispatch3.c: a jump at each handler's end (musttail functions), for a stream of 8-bit ids (WIDTH 1) or 16-bit ids
# (WIDTH 2), N handlers. AHEAD=1 passes the next handler's address in a register, computed one handler earlier.
import sys
N = int(sys.argv[1]); WIDTH = int(sys.argv[2]); AHEAD = int(sys.argv[3])
T = 'uint8_t' if WIDTH == 1 else 'uint16_t'
o = ['#include <stdint.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n', 'static uint64_t counts[4096];\n']
if AHEAD:
    o.append(f'typedef uint64_t (*Handler)(const {T}* p, const {T}* end, uint64_t acc, void* next);\n')
else:
    o.append(f'typedef uint64_t (*Handler)(const {T}* p, const {T}* end, uint64_t acc);\n')
o.append(f'static const Handler table[{N}];\n')
if AHEAD:
    o.append(f'__attribute__((noinline)) static uint64_t finish(const {T}* p, const {T}* end, uint64_t acc, void* next) {{ (void)p; (void)end; (void)next; return acc; }}\n')
else:
    o.append(f'__attribute__((noinline)) static uint64_t finish(const {T}* p, const {T}* end, uint64_t acc) {{ (void)p; (void)end; return acc; }}\n')
for k in range(N):
    if AHEAD:
        # p points at the token after this handler's; `next` is that token's handler. Load the one after it first.
        o.append(f'static uint64_t h_{k}(const {T}* p, const {T}* end, uint64_t acc, void* next)\n{{\n    void* const after = (void*)table[p[1]];\n    counts[{k}] += {k*2+1}; acc = (acc ^ {k*7919+13}) + (acc >> {k%13+1});\n')
        o.append('    if (p == end) { __attribute__((musttail)) return finish(p, end, acc, after); }\n')
        o.append('    __attribute__((musttail)) return ((Handler)next)(p + 1, end, acc, after);\n}\n')
    else:
        o.append(f'static uint64_t h_{k}(const {T}* p, const {T}* end, uint64_t acc)\n{{\n    counts[{k}] += {k*2+1}; acc = (acc ^ {k*7919+13}) + (acc >> {k%13+1});\n')
        o.append('    if (p == end) { __attribute__((musttail)) return finish(p, end, acc); }\n')
        o.append('    __attribute__((musttail)) return table[*p](p + 1, end, acc);\n}\n')
labels = ', '.join(f'h_{k}' for k in range(N))
o.append(f'static const Handler table[{N}] = {{ {labels} }};\n')
o.append(f'''
int main(int argc, char** argv)
{{
    FILE* f = fopen(argv[1], "rb");
    static {T} ids[2000000 + 64];
    size_t n = fread(ids, sizeof({T}), 2000000, f);
    fclose(f);
    (void)argc;
    uint64_t acc = {'table[ids[0]](ids + 1, ids + n, 0, (void*)table[ids[1]])' if AHEAD else 'table[ids[0]](ids + 1, ids + n, 0)'};
    printf("ids %zu acc %llu\\n", n, (unsigned long long)acc);
    return 0;
}}
''')
sys.stdout.write(''.join(o))
