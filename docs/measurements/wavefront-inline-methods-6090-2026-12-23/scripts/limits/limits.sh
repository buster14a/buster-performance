#!/bin/bash
# limits.sh COMPILER...: the calls of always_inline functions that each compiler leaves at -O0 to -O3: of one with 3,000 statements and one with loops and a
# `switch` (size.c), and of _mm256_* wrappers (avx.c, beside this script).
set -eu
here=$(cd "$(dirname "$0")" && pwd); t=$(mktemp -d); trap 'rm -r "$t"' EXIT; cd "$t"
python3 -I - > size.c <<'P'
A = 'static inline __attribute__((always_inline))'
print(A, 'unsigned big(unsigned x)\n{')
for i in range(3000):
    print('    x = (x ^ (x >> %d)) * %du + %du;' % (i % 13 + 3, 2654435761 + 2 * i, i * 7919))
print('    return x;\n}')
print(A, 'int loops(int n) { int s = 0; for (int i = 0; i < n; i++) { switch (i & 7) { case 0: s += 3; break; case 1: s ^= i; break; case 2: case 5: s *= 5; break; default: s -= i; } while (s > 100000) { s /= 3; } } return s; }')
print('unsigned calls_big(unsigned x) { return big(x); }\nint calls_loops(int n) { return loops(n) + loops(n + 1); }')
P
calls() { objdump -d --no-show-raw-insn "$1" | awk -F'\t' '$2 ~ /^call/' | wc -l; }
for cc in "$@"; do
    for l in -O0 -O1 -O2 -O3; do
        "$cc" $l -w -c size.c -o s.o && "$cc" $l -w -c "$here/avx.c" -o a.o && echo "$cc $l: $(calls s.o) calls left in size.c, $(calls a.o) in avx.c"
    done
done
