#!/usr/bin/env bash
# usage: muslrun2.sh OUT CC... : musl math units built by clang -O0 and each compiler; each function runs in its own
# process on seven inputs, so a crash shows which function it is in
set -uo pipefail
out="$1"; shift
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
units="__invtrigl __math_xflowf fmaxl fminl fdiml truncl modfl atan2l atanl asinhl atanhl erff exp10f hypotf scalbnf hypot scalbn __math_uflowf"
fns="fmaxl fminl fdiml truncl modfl atan2l atanl asinhl atanhl erff exp10f hypotf scalbnf hypot scalbn uflowf"
rm -rf "$out"; mkdir -p "$out"
cat > "$out/h.c" <<'H'
#include <stdio.h>
#include <string.h>
long double fmaxl(long double, long double); long double fminl(long double, long double); long double fdiml(long double, long double);
long double truncl(long double); long double modfl(long double, long double*); long double atan2l(long double, long double);
long double atanl(long double); long double asinhl(long double); long double atanhl(long double);
float erff(float); float exp10f(float); float hypotf(float, float); float scalbnf(float, int); double hypot(double, double);
double scalbn(double, int); float __math_uflowf(unsigned);
int main(int argc, char** argv)
{
    static const long double ld[] = { -3.75L, -0.5L, 0.0L, 0.25L, 2.5L, 1e30L, -1e-30L };
    static const float f[] = { -2.5f, -0.125f, 0.0f, 1e-7f, 0.75f, 3.0f, 38.0f };
    setvbuf(stdout, NULL, _IONBF, 0);
    const char* fn = argc > 1 ? argv[1] : "";
    for (int i = 0; i < 7; i++)
    {
        long double ip = 0;
        if (!strcmp(fn, "fmaxl")) printf("%La\n", fmaxl(ld[i], 0.5L));
        if (!strcmp(fn, "fminl")) printf("%La\n", fminl(ld[i], 0.5L));
        if (!strcmp(fn, "fdiml")) printf("%La\n", fdiml(ld[i], -1.0L));
        if (!strcmp(fn, "truncl")) printf("%La\n", truncl(ld[i]));
        if (!strcmp(fn, "modfl")) { const long double fr = modfl(ld[i], &ip); printf("%La %La\n", fr, ip); }
        if (!strcmp(fn, "atan2l")) printf("%La\n", atan2l(ld[i], 2.0L));
        if (!strcmp(fn, "atanl")) printf("%La\n", atanl(ld[i]));
        if (!strcmp(fn, "asinhl")) printf("%La\n", asinhl(ld[i]));
        if (!strcmp(fn, "atanhl")) printf("%La\n", atanhl(ld[i] / 8.0L));
        if (!strcmp(fn, "erff")) printf("%a\n", (double)erff(f[i]));
        if (!strcmp(fn, "exp10f")) printf("%a\n", (double)exp10f(f[i]));
        if (!strcmp(fn, "hypotf")) printf("%a\n", (double)hypotf(f[i], 1e-30f));
        if (!strcmp(fn, "scalbnf")) printf("%a\n", (double)scalbnf(f[i], -130));
        if (!strcmp(fn, "hypot")) printf("%a\n", hypot(f[i], 1e-300));
        if (!strcmp(fn, "scalbn")) printf("%a\n", scalbn(f[i], -1060));
        if (!strcmp(fn, "uflowf")) printf("%a\n", (double)__math_uflowf((unsigned)i & 1u));
    }
    return 0;
}
H
$CC -w -c "$out/h.c" -o "$out/h.o"
k=0
for cc in "$CC -O0" "$@"; do
  mkdir -p "$out/$k"; objs=""
  for u in $units; do
    f=$(ls $M/src/math/x86_64/$u.c $M/src/math/$u.c 2>/dev/null | head -1)
    $cc -c $MF "$f" -o "$out/$k/$u.o" || echo "compile failed: $cc $u"
    objs="$objs $out/$k/$u.o"
  done
  $CC -no-pie "$out/h.o" $objs -lm -o "$out/$k/run" || echo "link failed $k"
  for fn in $fns; do "$out/$k/run" $fn > "$out/$k/$fn.txt" 2>/dev/null || echo "CRASH $?" >> "$out/$k/$fn.txt"; done
  k=$((k+1))
done
printf "%-9s" fn; for j in $(seq 1 $((k-1))); do printf " %-14s" "compiler$j"; done; echo
for fn in $fns; do
  printf "%-9s" $fn
  for j in $(seq 1 $((k-1))); do
    if cmp -s "$out/0/$fn.txt" "$out/$j/$fn.txt"; then r=same; elif grep -q CRASH "$out/$j/$fn.txt"; then r=CRASH; else r="$(diff "$out/0/$fn.txt" "$out/$j/$fn.txt" | grep -c '^>')-differ"; fi
    printf " %-14s" "$r"
  done
  echo
done
