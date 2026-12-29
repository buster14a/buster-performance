#!/bin/bash
# later.sh BINDIR...: a body that is read late declares a function in a block, and the file's prototype stands behind it. Refused or the value, per compiler
t(){ printf '%b' "int printf(const char *, ...);\n$1\nint main(void) { printf(\"%d\", (int)h(3)); return 0; }\n" > /tmp/la.c; r=""
for d in clang gcc $(for b in $B; do echo $b/buster-cc $b/OPT; done); do c=$d; [ "${d%/OPT}" != "$d" ] && c="${d%/OPT}/buster-opt --wf-opt -O2"; m=$($c -w -c /tmp/la.c -o /tmp/la.o 2>&1 | grep -o 'error.*' | head -1 | cut -c1-48); if [ -n "$m" ]; then r="$r|$m"; else clang /tmp/la.o /tmp/lb.o -o /tmp/la 2>/dev/null; r="$r|$(/tmp/la)"; fi; done
set -- "$1" $(echo "$r" | sed 's/error[^|]*/NO/g' | tr '|' ' '); w=""; x=$2; [ "$2" = "$3" ] && for v in "${@:4}"; do [ "$v" != "$x" ] && w="WRONG "; done; echo "$w$r  :: $1" | cut -c1-330; }
B="$*"; printf 'int g(int a) { return a * 10; } double gd(double a) { return a * 1.5; } long gs(short a) { return a + 1000; }\n' > /tmp/lb.c; clang -c /tmp/lb.c -o /tmp/lb.o
for q in 'static inline' 'static' '' 'static inline __attribute__((always_inline))' 'static __attribute__((noinline))'; do
U='int h(int a) { return f(a); }'
t "$q int f(int v) { int g(int); return g(v); }\ntypedef int T; int g(T);\n$U"
t "$q int f(int v) { int g(int); return g(v); }\ntypedef int T; typedef int T; int g(T);\n$U"
t "$q int f(int v) { int g(int); return g(v); }\ntypedef int T; extern T zz; typedef int T; int g(T b);\n$U"
t "enum { T = 5 };\n$q int f(int v) { int g(int); return g(v) + T; }\n$U"
t "$q int f(int v) { int g(int); { int T = 4; return g(v) + T; } }\ntypedef int T; int g(T);\n$U"
t "$q int f(int v) { double gd(double); return gd(v); }\ntypedef double T; typedef double T; double gd(T);\n$U"
t "$q int f(int v) { double gd(); return gd(v + 0.0); }\ntypedef double T; typedef double T; double gd(T);\n$U"
t "$q int f(int v) { long gs(short); return gs(v + 65536); }\ntypedef short T; typedef short T; long gs(T);\n$U"
t "$q int f(int v) { int g(int); return g(v); }\nstruct S { int a; }; int g(int); int g3(struct S *p);\n$U"
t "$q int f(int v) { int g(char (*)[4]); return g(0); }\nenum { N = 4 }; int g(char (*)[N]);\n$U"
t "$q int f(int v) { int g(long); return g(v); }\nint g(int);\n$U"
t "$q int f(int v) { int g(); return g(v); }\ntypedef int T; typedef int T; int g(T);\n$U"
t "$q int f(int v) { int g(); return g(v); }\nint g(short);\n$U"
t "$q int f(int v) { int g(int); return g(v); }\nint g(int a, int a);\n$U"
t "$q int f(int v) { extern int g(int); return g(v); }\nint g(T);\n$U"
t "$q int f(int g) { { int g(int); return g(3); } }\ntypedef int T; typedef int T; int g(T);\n$U"
t "$q int f(int v) { typedef long T; int g(int); return g(v) + sizeof(T); }\ntypedef int T; typedef int T; int g(T);\n$U"
t "$q int f(int v) { enum { T = 3 }; int g(int); return g(v) + T; }\ntypedef int T; typedef int T; int g(T);\n$U"
done
