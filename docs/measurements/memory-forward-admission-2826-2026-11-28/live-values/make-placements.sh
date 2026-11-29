#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD
work=( "$root"/work/measure-tier1-programs-* )
test "${#work[@]}" = 1
work=${work[0]}
clang=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
export EXCLUSIVE_OWNER=codex-2826 EXCLUSIVE_TITLE="Measure memory VN at four real code placements" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
lock=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p placements
cd placements
sources=(lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua)
for mode in tier1 variant1; do
    args=(--tier1 -fno-asynchronous-unwind-tables)
    if [[ $mode == variant1 ]]; then args+=(--tier1-passes=+memory); fi
    timeout 120 taskset -c 2 "$root/source/build/compiler" "${args[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" -I"$root/../2826" -c "$work/speedtest1-unity.c" -o "speedtest1-$mode.o"
    for pad in 0 16 32 48; do
        printf '.text\n.p2align 4\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" > "pad-$pad.s"
        timeout 30 "$clang" -c "pad-$pad.s" -o "pad-$pad.o"
        timeout 30 "$clang" -no-pie "pad-$pad.o" "speedtest1-$mode.o" -lm -o "sqlite-$mode-$pad"
        objects=()
        for unit in "${sources[@]}"; do objects+=("$work/size-lua-$unit-$mode.o"); done
        timeout 30 "$clang" -no-pie "pad-$pad.o" "${objects[@]}" -lm -ldl -o "lua-$mode-$pad"
        for program in sqlite lua; do
            nm -n "$program-$mode-$pad" | awk '$3=="main" {print $0}' > "$program-$mode-$pad.address"
        done
    done
done
python3 - <<'PY'
from pathlib import Path
for mode in ('tier1','variant1'):
 for app in ('sqlite','lua'):
  addrs=[int(Path(f'{app}-{mode}-{p}.address').read_text().split()[0],16) for p in (0,16,32,48)]
  assert [v-addrs[0] for v in addrs]==[0,16,32,48],(mode,app,addrs)
PY
