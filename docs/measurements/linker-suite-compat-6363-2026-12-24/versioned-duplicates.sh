#!/bin/bash
# Definitions of f at versions, by .symver or plainly, with GNU ld, lld, mold and BUSTER_LD: the exports of a shared library,
# with "=UND" for a reference that is left, and what a call of f from the library itself returns ("-" where that library's
# program doesn't link, "crash" for a signal). Usage: versioned-duplicates.sh BUSTER_LD, in an empty folder.
B=$1
clean() { rm -f o.so run; }
object() { case $2 in plain) printf 'int f(void){return %s;}\n' $3;; weak) printf '__attribute__((weak)) int f(void){return %s;}\n' $3;; *) printf 'int f_%s(void){return %s;}\n__asm__(".symver f_%s,%s");\n' $1 $3 $1 "$2";; esac > $1.c; clang -fPIC -c $1.c; }
line() { what=$1; shift; printf '%-44s' "$what"; for l in ld.bfd ld.lld mold $B; do clean; if $l -shared "$@" use.o -o o.so > out 2>&1; then d=$(readelf -W --dyn-syms o.so | awk '$8 ~ /^f(@|$)/{print $7=="UND"?$8"=UND":$8}' | sort | tr '\n' ' '); r=-; if clang run.c ./o.so -o run 2> /dev/null; then ./run 2> /dev/null; r=$?; [ $r -gt 128 ] && r=crash; fi; d="$d($r)"; else d=refused; fi; n=$(basename $l); printf '| %s: %-22s' "${n%%-*}" "$d"; done; echo; }
echo 'extern int f(void); int use(void){return f();}' > use.c; clang -fPIC -c use.c; echo 'extern int use(void); int main(void){return use();}' > run.c
echo 'V1 { }; V2 { } V1;' > v.map
for m in "" --allow-multiple-definition; do echo "== two objects, the first's f returns 1 and the second's 2 $m"; while read a b; do object a "$a" 1; object b "$b" 2; line "$a + $b" $m --version-script=v.map a.o b.o; done <<'L'
f@V1 f@V1
f@@V1 f@@V1
f@@V1 f@V1
f@V1 f@@V1
f@@V1 f@@V2
plain f@@V1
f@@V1 plain
f@V1 f@V2
f@@V1 f@V2
plain f@V1
weak f@@V1
plain plain
L
done
echo 'int f(void){return 1;} __asm__(".symver f,f@@V1");' > p.c; echo 'int f(void){return 1;} __asm__(".symver f,f@V1");' > q.c
echo 'int f(void){return 1;} int old(void){return 2;} __asm__(".symver old,f@V1");' > r.c; echo 'int f(void){return 1;} int new(void){return 2;} __asm__(".symver new,f@@V1");' > t.c
echo 'int f(void){return 1;} __asm__(".symver f,f@@V1"); __asm__(".symver f,f@V2");' > u.c; clang -fPIC -c p.c q.c r.c t.c u.c
for m in 'V1 { }; V2 { } V1;' 'V1 { global: f; }; V2 { } V1;' 'V1 { }; V2 { global: f; } V1;'; do echo "$m" > s.map; echo "== one object, version script $m"
line "f, .symver f,f@@V1" --version-script=s.map p.o; line "f, .symver f,f@V1" --version-script=s.map q.o; line "f returns 1, another returns 2 as f@V1" --version-script=s.map r.o
line "f returns 1, another returns 2 as f@@V1" --version-script=s.map t.o; line "f, .symver f,f@@V1 and f@V2" --version-script=s.map u.o; done
