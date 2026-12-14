import itertools, random, sys
lits_f = ["1e-3f","1e+3f","1E-3F","0x1p-3f","0x1p+3f","0X1P-3F","0x1p-120f","0x1.8p-3f","1.5e-3f",".5e-3f","1.e-3f","2e-1f","0x1p-149f"]
lits_d = ["1e-3","1e+3","0x1p-3","0x1p+3","0x1p-1022","1.5e-3","2e-10","0x1.fffffffffffffp+1023","1e-300","0x1p-1074","3e+1"]
lits_l = ["1e-3L","0x1p-3L","1.5e-3L","1e+3L"]
ctx = [
 ("ret", "return {L};"),
 ("mul", "return {L}*{L};"),
 ("mul2", "return {L}*2;"),
 ("sub", "return 2 - {L};"),
 ("cond_t", "return s ? {L} : 5;"),
 ("cond_f", "return s ? 5 : {L};"),
 ("cond_op", "return s ? 2 - {L} : {L}*{L};"),
 ("cond_x", "return s ? x*{L} : x+{L};"),
 ("call", "return id(s ? x*{L} : x+{L});"),
 ("local", "T r = s ? x - {L} : {L} + x; return r;"),
 ("paren", "return (s ? ({L}) : (x)) + {L};"),
 ("cmp", "return (x < {L}) ? {L} : -{L};"),
 ("neg", "return -{L} * -x;"),
 ("arr", "T a[2] = { {L}, -{L} }; return a[s] * {L};"),
 ("comma", "T r = (x, {L}); return r + {L};"),
 ("logic", "return (s && x > {L}) ? 1 : 0;"),
]
out=[]; calls=[]
n=0
for (tname, lits) in (("float", lits_f), ("double", lits_d), ("long double", lits_l)):
    for L in lits:
        for (cn, c) in ctx:
            fn = "f%d" % n; n += 1
            body = c.replace("{L}", L).replace("T", tname)
            out.append("static %s id_%s(%s v) { return v; }" % (tname, fn, tname))
            out.append("%s %s(int s, %s x) { %s }" % (tname, fn, tname, body.replace("id(", "id_%s(" % fn)))
            calls.append((fn, tname))
src = "\n".join(out) + "\n"
open("lits.c","w").write(src)
h = ["#include <stdio.h>", "#include <string.h>"]
for fn, t in calls: h.append("%s %s(int, %s);" % (t, fn, t))
h.append("static void pf(const char* n, float v) { unsigned u; memcpy(&u, &v, 4); printf(\"%s %08x\\n\", n, u); }")
h.append("static void pd(const char* n, double v) { unsigned long long u; memcpy(&u, &v, 8); printf(\"%s %016llx\\n\", n, u); }")
h.append("static void pl(const char* n, long double v) { unsigned char b[16] = {0}; memcpy(b, &v, 10); printf(\"%s \", n); for (int i = 9; i >= 0; i--) printf(\"%02x\", b[i]); printf(\"\\n\"); }")
h.append("int main(void) {")
for fn, t in calls:
    p = {"float":"pf","double":"pd","long double":"pl"}[t]
    for s in (0, 1):
        for x in ("3", "-0.25"):
            h.append('  %s("%s/%d/%s", %s(%d, %s)); fflush(stdout);' % (p, fn, s, x, fn, s, x))
h.append("  return 0; }")
open("main.c","w").write("\n".join(h) + "\n")
print(n)
