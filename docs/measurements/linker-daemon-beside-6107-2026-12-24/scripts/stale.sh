#!/bin/bash
# usage: stale.sh BUSTER_LD    Each case: link by daemon, change one thing, link by daemon again, compare with a fresh link.
LD=$1; D=$(mktemp -d); cd "$D" || exit 1; S=$D/s
mkdir L1 L2 L3
clang -c -x c - -o v1.o <<< 'int v(void){return 1;}'; clang -c -x c - -o v2.o <<< 'int v(void){return 2;}'
cat > m.c <<'E'
int v(void); __attribute__((noreturn)) void _start(void){ long r=v(); __asm__ volatile("syscall"::"a"(60),"D"(r)); __builtin_unreachable(); }
E
clang -c -ffreestanding m.c
echo 'int a(void){return 1;} int b(void){return 2;}' > so.c; clang -fPIC -ffunction-sections -c so.c
"$LD" --daemon --socket "$S" 2>daemon.err & sleep 0.3
d() { BUSTER_LD_SOCKET=$S "$LD" "$@"; }
# case NAME CHANGE ARGS...
case_() { local n=$1 c=$2; shift 2; d "$@" -o "o.$n" 2>"$n.e1"; local r1=$?; sleep 0.02; eval "$c"; d "$@" -o "o.$n" 2>"$n.e2"; local r2=$?
  mkdir -p fresh; "$LD" "$@" -o "fresh/o.$n" 2>"$n.e3"; local r3=$?
  if [ $r2 = $r3 ] && { [ $r3 != 0 ] || cmp -s "o.$n" "fresh/o.$n"; }; then echo "ok    $n ($r1 $r2 $r3)"; else echo "STALE $n (first $r1, daemon $r2, fresh $r3)"; fi; [ -n "$SHOW" ] && cat "$n.e1" "$n.e2" "$n.e3"; true; }
ar rcs L2/libv.a v2.o
case_ earlier-lib 'ar rcs L1/libv.a v1.o' m.o -LL1 -LL2 -lv
echo '{ global: a; local: *; };' > l
case_ version-script "echo '{ global: a; b; local: *; };' > l" -shared so.o --version-script=l
printf 'b\na\n' > r
case_ ordering-file "printf 'a\nb\n' > r" -shared so.o --symbol-ordering-file=r
# dynamic list, in an executable
clang -fPIE -ffunction-sections -c -x c - -o dl.o <<< 'int a(void){return 1;} int b(void){return 2;} void _start(void){a();b();}'
echo '{ a; };' > dl
case_ dynamic-list "echo '{ a; b; };' > dl" -pie dl.o --dynamic-list=dl --no-undefined
echo '{ a; };' > dl2
case_ export-dynamic-symbol-list "echo '{ a; b; };' > dl2" -pie dl.o --export-dynamic-symbol-list=dl2
# libw.so appears beside the libw.a in use (dynamic link)
clang -c -fPIC -x c - -o w.o <<< 'int v(void){return 3;}'; ar rcs L3/libw.a w.o
case_ so-beside-a '"$LD" -shared w.o -soname libw.so -o L3/libw.so' -pie m.o -LL3 -lw
# default kind: a .so appears in the -L dir of a static-looking line
mkdir L4; ar rcs L4/libk.a w.o
case_ default-kind '"$LD" -shared w.o -soname libk.so -o L4/libk.so' m.o -LL4 -Bstatic -lk
# thin archive's member changes, archive bytes unchanged
clang -c -x c - -o t.o <<< 'int v(void){return 4;}'; ar rcsDT libthin.a t.o
case_ thin-member "clang -c -x c - -o t.o <<< 'int v(void){return 5;}'; ar rcsDT libthin.a t.o" m.o libthin.a
# thin member found beside archive then appears in cwd
mkdir T; clang -c -x c - -o T/u.o <<< 'int v(void){return 6;}'; (cd T && ar rcsDT libthin2.a u.o)
case_ thin-member-cwd "clang -c -x c - -o u.o <<< 'int v(void){return 7;}'" m.o T/libthin2.a
# a script's member: found in -L dir, then appears beside the script
mkdir P Q; cp v2.o Q/vv.o; echo 'INPUT(vv.o)' > P/libs.a
case_ script-member "cp v1.o P/vv.o" m.o P/libs.a -LQ
# -dT
cat > note.c <<'E'
__attribute__((section(".note.a"),used,aligned(4))) static const int na[4]={4,0,1,0x41};
__attribute__((section(".note.b"),used,aligned(4))) static const int nb[4]={4,0,1,0x42};
int v(void){return 8;}
E
clang -c note.c
echo 'SECTIONS { .note.a : { *(.note.a) } } INSERT AFTER .note.gnu.build-id;' > dt
case_ default-script "echo 'SECTIONS { .note.b : { *(.note.b) } } INSERT AFTER .note.gnu.build-id;' > dt" m.o note.o -dT dt --build-id
# INSERT script by -T
clang -ffreestanding -c -x c - -o ins.o <<'E'
__attribute__((section("mysec"),used)) int x1=1; __attribute__((section("mysed"),used)) int x2=2; int v(void){return x1+x2;}
E
echo 'SECTIONS { .mine : { *(mysec) } } INSERT AFTER .data;' > it
case_ insert-script "echo 'SECTIONS { .mine : { *(mysec) *(mysed) } } INSERT AFTER .data;' > it" m.o ins.o -T it
# DT_NEEDED off the line: libn.so needs libz9.so, whose symbol goes away
mkdir N R; clang -fPIC -c -x c - -o z9.o <<< 'int z9(void){return 1;}'; "$LD" -shared z9.o -soname libz9.so -o R/libz9.so
clang -fPIC -c -x c - -o n.o <<< 'int z9(void); int v(void){return z9();}'; "$LD" -shared n.o R/libz9.so -soname libn.so -o N/libn.so
clang -fPIC -c -x c - -o z8.o <<< 'int z8(void){return 1;}'
"$LD" -shared z9.o -soname libz9.so -o R/libz9.so; mkdir R0
case_ offline-earlier '"$LD" -shared z8.o -soname libz9.so -o R0/libz9.so' -pie m.o N/libn.so -rpath-link R0:R
# mtime restored after an in-place rewrite of the same size
clang -c -x c - -o ct.o <<< 'int v(void){return 9;}'; clang -c -x c - -o ct2.o <<< 'int v(void){return 7;}'
case_ restored-mtime 'touch -r ct.o ref; cat ct2.o > ct.o; touch -r ref ct.o' m.o ct.o
# -R's directory/file
case_ R-file 'echo x > rdir' -pie m.o v1.o -R rdir
"$LD" --stop --socket "$S"; cat daemon.err; cd /; [ -n "$KEEP" ] && echo "$D" || rm -rf "$D"
