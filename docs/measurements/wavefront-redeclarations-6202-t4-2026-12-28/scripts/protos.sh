#!/bin/bash
# protos.sh BINDIR: lists with one name twice, in each order and form; what each driver says
i=0; while IFS= read -r l; do i=$((i+1)); printf "$l\n" > /tmp/pr$i.c; r=""; for d in "clang" "gcc" "$1/buster-cc" "$1/buster-opt --wf-opt -O2"; do o=$($d -w -c /tmp/pr$i.c -o /tmp/pr.o 2>&1); c=$?; r="$r $c"; m="$o"; [ "$d" = "$1/buster-cc" ] && mc="$o"; done; echo "$r | $l | $(echo $mc | cut -c1-90) | $(echo $m | cut -c1-90)"; rm /tmp/pr$i.c; done <<'E'
int g(int a, int a);
int h;\nint g(int a, int a);\nint k;
int g(int a, int b);\nint g(int a, int a);
int g(int a, int a);\nint g(int a, int b);
int g(int, int);\nint g(int a, int a);
int g(int a, int a);\nint g(int, int);
int g(int a, int b);\nint g(int a, int a) { return a; }
int g(int a, int a);\nint g(int a, int b) { return a; }
int g();\nint g(int a, int a);
int g(int a, int a);\nint g();
int g(int a, int a), k(void);
int k(void), g(int a, int a);
static inline int g(int a, int a) { return 1; }
int g(int, int);\nstatic inline int g2(int a, int a) { return 1; }
static int g(int, int);\nstatic inline int g(int a, int a) { return 1; }
int g(int a, int a);\nint f(void) { return g(1, 2); }
int f(void) { int g(int a, int a); return 0; }
int g(int a, int (*f)(int a, int b), char c[sizeof(a)], int a);
int g(int a, int (*f)(int a, int b), char c[sizeof(a)]);
int g(int x, int (*f)(int a, int a));
int g(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8, int a9, int b1, int b2, int b3, int a1);
typedef int T; int g(T, T, T a, const T, T b);
typedef int T; int g(T a, T, T a);
int g(struct s *a, struct s *b, enum e *c, const struct s *a);
extern int g(int a, int a);
int (g)(int a, int a);
int *g(int a, int a);
int g(int a, int a) __attribute__((pure));
void g(char *restrict a, const char *restrict a);
E
