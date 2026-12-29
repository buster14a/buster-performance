#!/bin/bash
# Run from the compiler root with the parent and candidate wf_gates build directories
# and a traced buster-cc built from controlcert. Use only its trace for the mutant.
set -euo pipefail
export LC_ALL=C
parent=$(realpath "$1")
candidate=$(realpath "$2")
trace=$(realpath "$3")
src=$PWD/src
v=$src/samples/compiler/values
work=$(mktemp -d "${TMPDIR:-/tmp}/6506-reviews.XXXXXX")
cd "$work"
trap 'echo "Failed case in $work" >&2' ERR
# Use precisely the fixture generator that ran in the gate.
cat >write.c <<'EOF'
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#define wf_dr_at(fx,fmt,name) (name)
#define wf_fx_fail(...) exit(1)
int main(void)
{
    const uint32_t counts[] = {63,64,65};
EOF
sed -n '/^static void wf_vl_deferred_worklist(/,/^}/p' "$src/tests/compiler/gates_values.c" |
    sed -n '/^    for (uint32_t ci = 0u; ci < 3u;/,/^                fclose(fp);/p' >>write.c
echo '}}} return 0;}' >>write.c
clang -std=c17 -Wall -Werror write.c -o write
./write
for letter in a b c; do echo "/* unity part $letter */" >"du_$letter.c"; done
test "$(find . -name 'dw_*.c' |wc -l)" = 18
for f in dw_*block.c; do
    echo "$f"
    "$trace" -w -c "$f" -o base.o 2>base.trace
    DROP_REFRESH=1 "$trace" -w -c "$f" -o mutant.o 2>mutant.trace
    nm base.o >base.syms
    nm mutant.o >mutant.syms
    grep -Eq ' U dw_ext_lbl$' base.syms
    test "$(grep -Ec ' t dw_[bg]$' base.syms)" = 2
    if [[ $f == dw_63* ]]; then
        ! grep -q '^refresh ' base.trace || exit 1
        cmp base.o mutant.o
    else
        grep -E '^refresh (64|65) (asc|desc) di=(0|63|64) appended=3 after=2$' base.trace
        test "$(grep -Ec ' U dw_[bg]$' mutant.syms)" = 2
    fi
    grep -E ' (t|U) dw_([bg]|ext_lbl)$' mutant.syms
done
"$trace" -w -c "$v/decl_phrase.c" -o phrase.o 2>phrase.trace
for t in i d; do
    grep -E "^learn dp_${t}_evict evict=1 " phrase.trace
    grep -E "^learn dp_${t}_again evict=1 " phrase.trace
    grep -E "^hit dp_${t}_zero np=1 " phrase.trace
    for n in 16 17 31; do grep -E "^hit dp_$t$n np=$n " phrase.trace; done
    ! grep -q "^hit dp_${t}32 " phrase.trace || exit 1
done
for mode in cc opt; do
    level=-O0
    if [[ $mode == opt ]]; then level=-O2; fi
    for f in dw_*.c "$v/decl_phrase.c"; do
        for who in parent candidate; do
            bin=${!who}/buster-$mode
            "$bin" -std=c17 -c -w "$level" "$f" -o "$who.o"
            "$bin" -std=c17 -c -w "$level" --tile-target 256 "$f" -o "$who-tile.o"
            cmp "$who.o" "$who-tile.o"
        done
        cmp parent.o candidate.o
        echo "$level ${f##*/} $(sha256sum candidate.o |cut -d' ' -f1)"
    done
done
trap - ERR
cd /
rm -rf -- "$work"
