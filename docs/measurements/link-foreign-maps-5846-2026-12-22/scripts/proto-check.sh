#!/bin/bash
# The prototype of a dropped CIE (patches/proto.patch) against the current pass and through exceptions (buster#5846).
# The files are compared with the build ID's 16 bytes masked: it hashes the chunks, which are cut at other places.
# usage: proto-check.sh PROTOTYPE_LD INPUTS WORKDIR    (absolute paths; the container's glibc and GCC 13)
P=$1; I=$2; W=$3; mkdir -p "$W"; cd "$W" || exit 1
G=/usr/lib/gcc/x86_64-linux-gnu/13; C=/usr/lib/x86_64-linux-gnu; D="-dynamic-linker /lib64/ld-linux-x86-64.so.2"
failures=0
check() { if [ "$2" = "$3" ]; then echo "ok    $1: $3"; else echo "WRONG $1: $3, not $2"; failures=$((failures + 1)); fi; }
hash() # a file's hash with its build ID's digest as zeros
{
    if [ -f "$1" ]; then
        local at=$((16#$(readelf -SW "$1" | sed -n 's/.*\.note\.gnu\.build-id *NOTE *[0-9a-f]* \([0-9a-f]*\).*/\1/p') + 16))
        cp "$1" masked; dd if=/dev/zero of=masked bs=1 seek=$at count=16 conv=notrunc 2> /dev/null; sha256sum masked | cut -c1-16
    else
        echo "none ($1)"
    fi
}
for d in synth_o synth_g; do
    X="--hash-style=gnu --build-id --eh-frame-hdr -m elf_x86_64 -pie $D $C/Scrt1.o $C/crti.o $G/crtbeginS.o $(ls $I/$d/*.o) -L$G -L$C -lgcc -lc $G/crtendS.o $C/crtn.o"
    rm -f old plain
    # The current pass, from the prototype's tree, which adds the .note.gnu.property that main's copy of the link loses.
    $P --dedup-unwind $X -o old; $P $X -o plain
    [ "$(hash old)" != "$(hash plain)" ] || { echo "WRONG $d: the control: the current pass changed nothing"; failures=$((failures + 1)); }
    for n in 1 4; do rm -f new; BUSTER_PROTO=1 $P --lanes $n $X -o new; check "$d on $n lanes is --dedup-unwind's output" "$(hash old)" "$(hash new)"; done
done
for i in 1 2 3; do echo "extern int thrower(int); int a$i(int x) { volatile int y = x; return thrower(y) + 1; }" > c$i.c; clang -O2 -fPIC -fexceptions -c c$i.c; done
cat > t.cpp <<'X'
#include <cstdio>
extern "C" { int a1(int); int a2(int); int a3(int); int thrower(int x) { if (x) throw x; return 0; } }
int main() { int n = 0; try { a1(1); } catch (int) { n += 1; } try { a2(2); } catch (int) { n += 2; } try { a3(3); } catch (int) { n += 4; } std::printf("caught %d of 7\n", n); return n != 7; }
X
clang++ -O2 -fPIC -c t.cpp; export LD_LIBRARY_PATH=. BUSTER_PROTO=v
rm -f pie static libc3.so shared
$P -pie --eh-frame-hdr $D $C/Scrt1.o $C/crti.o $G/crtbeginS.o c1.o c2.o c3.o t.o -L$G -L$C -lstdc++ -lm -lgcc_s -lgcc -lc $G/crtendS.o $C/crtn.o -o pie
check "a PIE's exceptions" "caught 7 of 7" "$(./pie 2>&1)"
$P -shared --eh-frame-hdr $C/crti.o $G/crtbeginS.o c1.o c2.o c3.o -L$C -lc $G/crtendS.o $C/crtn.o -o libc3.so && clang++ t.o ./libc3.so -rdynamic -o shared
check "a shared library's exceptions" "caught 7 of 7" "$(./shared 2>&1)"
check "the shared library's CIEs" 1 "$(readelf --debug-dump=frames libc3.so | grep -c ' CIE')"
$P -static --eh-frame-hdr $C/crt1.o $C/crti.o $G/crtbeginT.o c1.o c2.o c3.o t.o -L$G -L$C -lstdc++ -lm --start-group -lgcc -lgcc_eh -lc --end-group $G/crtend.o $C/crtn.o -o static
check "a static executable's exceptions" "caught 7 of 7" "$(./static 2>&1)"
echo "$failures failures"
