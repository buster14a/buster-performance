#!/usr/bin/env bash
# #5301 / PR #5336, after merging main: main (e1a78d29, the merge base) vs head (ac4317cf), wf_bench --pair (after-itself ratio), 3 wf_pad placements per arm,
# one lock grant per run. Depfile cost: the head arm with -MD and -MMD beside it.
set -u
D=/home/david/buster-fast-bench/5301-claude/perf
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
B=$HOME/buster-fast-bench/wf-ceiling-agy/corpora
W=/dev/shm/5301-bench
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: main vs head timing" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5336
X=$HOME/buster-fast-bench/exclusive.sh
rm -rf $W; mkdir -p $W $D/logs
printf '#include <stdio.h>\nint main(void) { puts("hello"); return 0; }\n' > $W/hello.c
mapfile -t MUSL < $B/musl1336.list
MF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include)
# arms NAME SPEC... -- ARGS: SPEC is label:dir:extra-flag (extra may be empty); "@O@" in ARGS is the arm's output.
arms() {
    local name=$1; shift; local specs=(); while [ "$1" != "--" ]; do specs+=("$1"); shift; done; shift
    local out=(); local sep=0
    for s in "${specs[@]}"; do IFS=: read -r label dir extra <<< "$s"; for p in 0 1040 2112; do
        [ $sep -eq 1 ] && out+=(":::"); sep=1
        local a=(); [ -n "$extra" ] && a+=("$extra")
        for x in "$@"; do a+=("${x//@O@/$W/${name}_${label}_$p.o}"); done
        out+=("${label}-p$p" "$D/$dir/buster-wf-cc-p$p" "${a[@]}")
    done; done
    printf '%s\0' "${out[@]}"
}
run() { # name reps bytes cwd specs... -- args...
    local name=$1 reps=$2 bytes=$3 cwd=$4; shift 4
    mapfile -d '' -t A < <(arms "$name" "$@")
    (cd "$cwd" && $X timeout -k 5 1500 $D/wf_bench --reps $reps --bytes $bytes --raw $D/logs/$name.raw --pair -- "${A[@]}") > $D/logs/$name.txt 2>&1
    echo "RUN $name exit $?"
}
run musl1336_6 9 0 $W main:main: pr3:pr3: -- "${MF[@]}" -c "${MUSL[@]}"
run hello6 31 0 $W main:main: pr3:pr3: pr3MD:pr3:-MD -- -c hello.c -o @O@
run sqlite3_6 15 9507037 $W main:main: pr3:pr3: -- -c -w -I$C/sqlite $C/sqlite/sqlite3.c -o @O@
mkdir -p $W/md6
run musl1336_dep6 9 0 $W/md6 pr3:pr3: pr3MD:pr3:-MD pr3MMD:pr3:-MMD -- "${MF[@]}" -c "${MUSL[@]}"
rm -rf $W
echo ALL-DONE
