# align_patch.py FILE: a placement variant of typed_stream.c (#3450): the vector path (tier0_validate_accepts) starts
# at a multiple of 64 bytes, so that what precedes it doesn't move its code within its cache lines.
import sys
p = sys.argv[1]
s = open(p).read()
a = 'static __attribute__((noinline)) bool tier0_validate_accepts(const Tier0Function* function)\n'
assert s.count(a) == 1
open(p, 'w').write(s.replace(a, 'static __attribute__((noinline, aligned(64))) bool tier0_validate_accepts(const Tier0Function* function)\n'))
