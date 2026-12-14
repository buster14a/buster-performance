#!/usr/bin/env bash
# usage: place.sh OUT -- base and fix drivers at three code placements (wf_pad.c from #4982's tree), then wf_bench --pair
# on sqlite3.c and on musl's 1,336-unit batch
set -uo pipefail
D=$HOME/buster-fast-bench/4961-erff-claude; out="$1"; mkdir -p "$out"
CC=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; M=$C/libc/musl
B=$D/bin/place; mkdir -p $B
$CC -O2 -Wall -Wextra -Werror $D/pool/tools/wavefront/wf_bench.c -o $B/wf_bench -lm
for arm in base fix; do
  tree=$D/repo; [ $arm = fix ] && tree=$D/fix
  (cd $tree && $CC -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_cc.c -o $B/$arm-wf_cc.o)
  for pad in 0 1040 2096; do
    $CC -O2 -c -DWF_PAD_BYTES=$pad $D/pool/tools/wavefront/wf_pad.c -o $B/pad$pad.o
    $CC -static $B/pad$pad.o $B/$arm-wf_cc.o -o $B/$arm-p$pad
    nm $B/$arm-p$pad | grep -E " (wf_text_pad|main|wf_lower_function_body_fast|wf_lower_expr_complex|wf_lex_tile|wf_encode_flush)$" | sort > $out/nm-$arm-p$pad.txt
  done
done
S=$(mktemp -d /dev/shm/claude4961p.XXXXXX); trap 'rm -rf "$S"' EXIT
for arm in base fix; do for pad in 0 1040 2096; do cp --reflink=never $B/$arm-p$pad $S/; done; done; sync
cat /proc/loadavg > $out/loadavg.txt
args=(); first=1
for arm in base fix; do for pad in 0 1040 2096; do
  [ $first -eq 0 ] && args+=(":::"); first=0
  args+=("$arm-p$pad" "$S/$arm-p$pad" -c -w "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$S/$arm-p$pad.o")
done; done
(cd $S && $B/wf_bench --cpu 2 --reps 31 --raw $out/sqlite.raw --pair -- "${args[@]}") > $out/sqlite.txt 2>&1
mapfile -t FILES < $D/musl.files
args=(); first=1; mkdir -p $S/m
for arm in base fix; do for pad in 0 1040 2096; do
  [ $first -eq 0 ] && args+=(":::"); first=0
  args+=("$arm-p$pad" "$S/$arm-p$pad" -c -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$M/arch/x86_64" "-I$M/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$M/src/include" "-I$M/src/internal" "-I$C/musl-generated/obj/include" "-I$M/include" "${FILES[@]}")
done; done
(cd $S/m && $B/wf_bench --cpu 2 --reps 21 --raw $out/musl.raw --pair -- "${args[@]}") > $out/musl.txt 2>&1
cat /proc/loadavg >> $out/loadavg.txt
