#!/usr/bin/env bash
# vmstat.sh OUT BUILD...: inside one hold, each build's musl, synth and Lua commands by 8 lanes and sqlite3.c by one, three
# times each, with /proc/vmstat's compaction, migration and huge page counters read before and after each run (they are
# the whole host's; the lock keeps the other measurements off it), and the host's free memory by order (/proc/buddyinfo).
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1; shift
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
musl=$corpus/libc/musl
mopts=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I "$musl/arch/x86_64" -I "$musl/arch/generic"
    -I "$corpus/musl-generated/obj/src/internal" -I "$musl/src/include" -I "$musl/src/internal"
    -I "$corpus/musl-generated/obj/include" -I "$musl/include")
copts=(--predefines "$corpus/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
    -isystem "$corpus/headers/usr/lib/clang/23/include" -isystem "$corpus/headers/usr/local/include" -isystem "$corpus/headers/usr/include")
lopts=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -w)
mapfile -t munits < $D/musl.txt
mapfile -t lunits < $D/lua.txt
sunits=($D/synth/*.c)
work=/dev/shm/1213-claude/vmstat
mkdir -p "$out"
keys='compact_stall|compact_fail|compact_success|compact_migrate_scanned|compact_free_scanned|pgmigrate_success|thp_fault_alloc|thp_fault_fallback|thp_split_pmd|thp_deferred_split_page|pgfault|allocstall_normal|pgscan_direct|thp_zero_page_alloc'
snap() { grep -E "^($keys) " /proc/vmstat | sort; }
{ date -u +%FT%TZ; free -m; cat /proc/buddyinfo; } > "$out/host-before.txt"
for i in 1 2 3; do
    for b in "$@"; do
        for w in musl8 synth8 lua8 sqlite1; do
            rm -rf "$work"; mkdir -p "$work"
            case $w in
                musl8) args=(--lanes 8 -c "${mopts[@]}" "${munits[@]}") cpus=0-7 ;;
                synth8) args=(--lanes 8 -c "${copts[@]}" "${sunits[@]}") cpus=0-7 ;;
                lua8) args=(--lanes 8 "${lopts[@]}" -o lua "${lunits[@]}" -lm -ldl) cpus=0-7 ;;
                sqlite1) args=(--lanes 1 -c "${copts[@]}" "$corpus/sqlite/sqlite3.c") cpus=2 ;;
            esac
            snap > "$work/a"
            (cd "$work" && taskset -c $cpus "$D/bin/$b" "${args[@]}" > /dev/null 2>&1)
            s=$?
            snap > "$work/b"
            join "$work/a" "$work/b" | awk -v b=$b -v w=$w -v i=$i -v s=$s '{ printf "%s\t%s\t%s\t%s\t%s\t%d\n", i, b, w, s, $1, $3 - $2 }' >> "$out/deltas.tsv"
        done
    done
done
{ date -u +%FT%TZ; free -m; cat /proc/buddyinfo; } > "$out/host-after.txt"
rm -rf "$work"
