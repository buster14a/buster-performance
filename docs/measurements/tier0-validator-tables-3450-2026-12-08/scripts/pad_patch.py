# pad_patch.py FILE N: a placement variant of typed_stream.c (#3450, not for merge): N unused functions ahead of the
# vector path (tier0_validate_accepts), which move its code and change nothing it runs.
import sys
p = sys.argv[1]
n = int(sys.argv[2])
s = open(p).read()
a = 'static __attribute__((noinline)) bool tier0_validate_accepts(const Tier0Function* function)\n'
assert s.count(a) == 1
pad = '// PLACEMENT (#3450, not for merge).\n'
for i in range(n):
    pad += '''__attribute__((used, noinline)) static uint64_t typed_gate_padding_%d(uint64_t x)
{
    for (uint32_t i = 0; i < 16; i += 1)
    {
        x = x * UINT64_C(0x9e3779b97f4a7c15) + (x >> (7 + %d));
    }
    return x;
}

''' % (i, i)
open(p, 'w').write(s.replace(a, pad + a))
