# inline_patch.py FILE: a variant of typed_stream.c (#3450): tier0_scan_tables left to the compiler to inline into its
# one caller, as main's is.
import sys
p = sys.argv[1]
s = open(p).read()
a = 'static __attribute__((noinline)) bool tier0_scan_tables('
assert s.count(a) == 1
open(p, 'w').write(s.replace(a, 'static bool tier0_scan_tables('))
