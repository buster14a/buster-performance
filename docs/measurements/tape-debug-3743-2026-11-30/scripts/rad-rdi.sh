#!/bin/bash
# rad-rdi.sh RAD COMPILER OUT [UNIT...]: the RAD Debugger's own converter on the tape path's debug information.
# RAD: a raddebugger checkout at 5b0d5f67a46af5fffa52322e95a116dabf393103 (its generated sources are in the checkout;
# metagen is not run). COMPILER: buster's. OUT: where the comparisons go.
#
# The converter is `radbin`, built here by clang with build.sh's debug options (radbin-clang). Each UNIT (radbin,
# raddbg_server, radlink, metagen; all four by default) is then built twice with those options: by clang -g, and by
# the tape path with -g (its object linked by clang, with the same libraries). `radbin-clang --rdi` converts both
# programs, `--dump` prints both RDI files, and rdi-compare.py compares what the converter read of each
# (OUT/UNIT-compare.txt; every difference, not the first few of a kind, in OUT/UNIT-compare-all.txt). The output is a
# line a unit: what llvm-dwarfdump --verify says of the path's object, and what the converter did with each program.
set -u
R=$(cd "$1" && pwd); B=$(realpath "$2"); O=$(mkdir -p "$3" && cd "$3" && pwd); S=$(dirname "$(realpath "$0")")
shift 3
UNITS=("$@"); [ ${#UNITS[@]} -ne 0 ] || UNITS=(radbin raddbg_server radlink metagen)
mkdir -p "$R/build" "$R/local"; cd "$R/build"
F=(-O0 -DBUILD_DEBUG=1 -mcx16 -I../src/ -I../local/ -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -w)
G=("-DBUILD_GIT_HASH=\"$(git -C "$R" describe --always --dirty)\"" "-DBUILD_GIT_HASH_FULL=$(git -C "$R" rev-parse HEAD)")
L=(-lpthread -lm -lrt -ldl)
if [ ! -f blake3.a ]; then
    for k in sse2 sse41 avx2 avx512; do clang -c -g -o blake3_${k}_x86-64_unix.o ../src/third_party/blake3/blake3_${k}_x86-64_unix.S; done
    ar rs blake3.a blake3_*_unix.o 2>/dev/null
fi
source_of() { case $1 in radbin) echo radbin/radbin_main;; raddbg_server) echo raddbg_server/raddbg_server_main;; radlink) echo linker/lnk;; metagen) echo metagen/metagen_main;; esac; }
# (metagen links without blake3, as build.sh links it.)
link() { if [ "$1" = metagen ]; then clang "${@:2}" "${L[@]}"; else clang -Wl,--start-group "${@:2}" blake3.a -latomic -Wl,--end-group "${L[@]}"; fi; }
[ -x radbin-clang ] || link radbin -g "${F[@]}" "${G[@]}" ../src/radbin/radbin_main.c -o radbin-clang
for out in "${UNITS[@]}"; do
    src=$(source_of $out)
    [ -x $out-clang ] || link $out -g "${F[@]}" "${G[@]}" ../src/$src.c -o $out-clang
    rm -f $out-g.o $out-tape-g $out.bails
    BUSTER_TEST_TAPE_BAILS=$PWD/$out.bails "$B" -c -g --tape "${F[@]}" "${G[@]}" ../src/$src.c -o $out-g.o
    if [ -s $out.bails ]; then echo "$out: the unit left the tape path with -g: $(cut -f1 $out.bails)"; continue; fi
    link $out $out-g.o -o $out-tape-g
    said=()
    for w in clang tape-g; do
        # (What the converter prints of a program: nothing where it reads all of it.)
        text=$(./radbin-clang --rdi --deterministic $out-$w --out:$out-$w.rdi 2>&1); status=$?
        said+=("exit $status, $(stat -c %s $out-$w.rdi) bytes, $([ -z "$text" ] && echo "nothing printed" || echo "printed: $(echo "$text" | head -3 | tr '\n' ' ')")")
        ./radbin-clang --dump $out-$w.rdi > $out-$w.dump 2> /dev/null
    done
    python3 -I "$S/rdi-compare.py" $out-tape-g.dump $out-clang.dump > "$O/$out-compare.txt" 2>&1
    python3 -I "$S/rdi-compare.py" $out-tape-g.dump $out-clang.dump --all > "$O/$out-compare-all.txt" 2>&1
    v=$(llvm-dwarfdump --verify $out-g.o 2>&1)
    echo "$out: llvm-dwarfdump --verify of the tape path's object: $(echo "$v" | tail -1) $(echo "$v" | grep -c '^error:') errors, $(echo "$v" | grep -c '^warning:') warnings;" \
         "radbin --rdi of clang's program: ${said[0]}; of the tape path's: ${said[1]}"
done
