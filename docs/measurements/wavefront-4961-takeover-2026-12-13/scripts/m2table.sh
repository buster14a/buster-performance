#!/usr/bin/env bash
# usage: m2table.sh BIN OUTDIR [REPS] : the M2 rows of buster#4961 for one production driver (one placement)
#   single units cold (wf_bench single mode, perf counters), per-process lists, one-process batches
set -uo pipefail
bin="$1"; out=$(realpath -m "$2"); reps="${3:-11}"
B=$HOME/buster-fast-bench/wf-4961-claude/bin/wf_bench
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SY=$HOME/buster-fast-bench/wf-vs-tape-agy/synth
CT=$HOME/buster-fast-bench/wf-c-testsuite/tests/single-exec
L=$HOME/buster-fast-bench/wf-m1/corpora/lua-5.4.8/src
R=$HOME/buster-fast-bench/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6
M=$C/libc/musl
MF="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/arch/x86_64 -I$M/arch/generic -I$C/musl-generated/obj/src/internal -I$M/src/include -I$M/src/internal -I$C/musl-generated/obj/include -I$M/include"
LF="-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX"
S=$(mktemp -d /dev/shm/wfm2.XXXXXX)
trap 'rm -rf "$S"' EXIT
mkdir -p "$out" "$S/o"
cp --reflink=never "$bin" "$S/cc"
sync
cc=$S/cc
# single units
$B --reps "$reps" --perf-reps 5 --bytes 9507037 --label sqlite3_c --raw "$out/sqlite.raw" -- "$cc" -c -w "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$S/o/a.o"
$B --reps "$reps" --perf-reps 3 --label syn_macros_heavy --raw "$out/macros.raw" -- "$cc" -c -w "$SY/syn_macros_heavy.c" -o "$S/o/b.o"
$B --reps "$reps" --perf-reps 5 --bytes 6330352 --label raddbg_assets --raw "$out/assets.raw" -- "$cc" -c -w "$R/raddbg-assets.c" -o "$S/o/c.o"
# per-process lists
ls "$SY"/syn_empty_500/*.c | sed "s|^|$cc -c -w -o $S/o/e.o |" > "$S/empty.lst"
ls "$CT"/*.c | sed "s|^|$cc -c -w -o $S/o/t.o |" > "$S/ctest.lst"
ls "$L"/*.c | grep -v luac.c | sed "s|^|$cc -c $LF -o $S/o/l.o |" > "$S/lua.lst"
# musl's 1,336 basename-unique units, as wf_gates picks them: src/*/x86_64 first, then src/*, first name wins
export LC_ALL=C
{ for d in $(ls -d "$M"/src/*/ | sort); do ls "${d}"x86_64/*.c 2>/dev/null | sort; done; for d in $(ls -d "$M"/src/*/ | sort); do ls "${d}"*.c 2>/dev/null | sort; done; } | awk -F/ '!seen[$NF]++' > "$S/musl.files"
echo "musl units: $(wc -l < "$S/musl.files")"
sed "s|^|$cc -c $MF -o $S/o/m.o |" "$S/musl.files" > "$S/musl.lst"
for x in empty ctest lua; do
  $B --reps "$reps" --label "perproc_$x" --raw "$out/perproc_$x.raw" --perproc-list "$S/$x.lst"
done
$B --reps 3 --label perproc_musl --raw "$out/perproc_musl.raw" --perproc-list "$S/musl.lst"
# one-process batches, objects into a scratch directory
mkdir -p "$S/b"
cd "$S/b" || exit 1
$B --reps "$reps" --label batch_ctest --raw "$out/batch_ctest.raw" -- "$cc" -c -w $(ls "$CT"/*.c)
$B --reps "$reps" --label batch_lua --raw "$out/batch_lua.raw" -- "$cc" -c $LF $(ls "$L"/*.c | grep -v luac.c)
$B --reps "$reps" --label batch_musl --raw "$out/batch_musl.raw" -- "$cc" -c $MF $(cat "$S/musl.files")
$B --reps "$reps" --label batch_headers_200 --raw "$out/batch_headers.raw" -- "$cc" -c -w "-I$SY/syn_headers_200/inc" $(ls "$SY"/syn_headers_200/*.c)
