t(){ printf '%b' "int printf(const char *, ...);\n$1" > /tmp/r2.c; r=""; for d in clang gcc $B/buster-cc "$B/buster-opt --wf-opt -O2"; do r="$r | $($d -w -c /tmp/r2.c -o /tmp/r2.o 2>&1 | cut -c1-60 | head -1; clang /tmp/r2.o -o /tmp/r2 2>/dev/null && /tmp/r2; rm -f /tmp/r2.o)"; done; echo "$r  :: $1" | cut -c1-200; }
B=${1:-/root/t4/m4}
M='int main(void) { printf("%ld", (long)c3()); return 0; }\n'
S='struct S { short m0[2]; };\n'
for q in 'static inline ' 'static ' 'static inline __attribute__((always_inline)) '; do
t "${q}int f3(struct S *p0) { struct S { char c[9]; }; return sizeof *p0; }\nint c3(void) { return f3(0); }\n${S}$M"
t "${q}int f3(void) { struct S *q; struct S { char c[9]; }; return sizeof *q; }\nint c3(void) { return f3(); }\n${S}$M"
t "${q}int f3(void) { struct S *q = 0; { struct S { char c[9]; } *r = 0; return _Generic(q, struct S *: 1, default: 2); } }\nint c3(void) { return f3(); }\n${S}$M"
t "${q}int f3(void) { extern struct S *g(void); struct S { char c[9]; }; return sizeof *g(); }\nint c3(void) { return f3(); }\n${S}$M"
t "${q}int f3(void) { typedef struct S *P; struct S { char c[9]; }; return sizeof *(P)0; }\nint c3(void) { return f3(); }\n${S}$M"
t "${q}int f3(void) { return sizeof(struct S (*)[1]) + sizeof(struct S { char c[9]; }) + sizeof *(struct S *)0; }\nint c3(void) { return f3(); }\n${S}$M"
t "${q}int f3(struct S (*h)(struct S *)) { struct S { char c[9]; }; return sizeof h(0); }\nint c3(void) { return f3(0); }\n${S}$M"
t "struct S;\n${q}int f3(struct S *p0) { struct S { char c[9]; } x; return sizeof x; }\nint c3(void) { return f3(0); }\n${S}$M"
t "struct S;\nstruct S *k;\n${q}struct S *f3(struct S *p0) { return p0; }\n${S}int c3(void) { return sizeof *f3(k); }\n$M"
done
t "int g(struct S *p, int (*q)[sizeof(struct S { char c[9]; })], char (*r)[sizeof *p]);\n${S}int c3(void) { return sizeof(g(0, 0, 0)); }\n$M"
