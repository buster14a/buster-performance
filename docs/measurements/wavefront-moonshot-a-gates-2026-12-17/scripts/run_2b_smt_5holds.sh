#!/usr/bin/env bash
# Lean 5-hold Sub-Gate 2B (#5259) SMT-2 hardware gate on benchpress (Ryzen 7 9700X).
# Strictly read-only sysfs inspection (ZERO sysfs changes!).
#   Hold 1 (~6 s): host SMT/CPU read-only snapshot + musl 1,336 (1t, 2smt, 7t, 14smt, 8t stock parrun, 15smt; THP on/off + wall-only controls)
#   Hold 2 (~2 s): Lua 33 (1t, 2smt, 7t, 14smt, 8t stock parrun, 15smt; THP on/off + wall-only controls)
#   Hold 3 (~4 s): sqlite3.c N-copy throughput (1c, 2c_smt, 2c_phys, 7c, 14c, 8c, 15c; THP on/off)
#   Hold 4 (~7 s): raddbg_main.c N-copy throughput (1c, 2c_smt, 2c_phys, 7c, 14c; THP on/off)
#   Hold 5 (~5 s): simultaneous PSS/RSS/Private_Dirty/AnonHugePages via FIFO barrier (musl, lua, sqlite; THP on/off)
set -euo pipefail
export LC_ALL=C
export TZ=UTC

ROOT="${ROOT:-$HOME/buster-fast-bench/moonshot-a-agy}"
HOST="$HOME/buster-fast-bench"
RES="$ROOT/results/2b"
mkdir -p "$RES"

export EXCLUSIVE_OWNER="agy-moonshot-a"
export EXCLUSIVE_TITLE="Moonshot A Sub-Gate 2B (#5259): SMT-2 parrun gate"
export EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5259"
unset BUSTER_9700X_HELD

CC="$ROOT/buster/build/buster-wf-cc"
PARRUN="$ROOT/bin/parrun"
PARRUN_LIST="$ROOT/bin/parrun_list"
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang

CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOST/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOST/wf-ceiling-agy/corpora/rad/headers"

mapfile -t LUA_FILES < "$HOST/wf-ceiling-agy/corpora/lua33.list"
mapfile -t MUSL_FILES < "$HOST/wf-ceiling-agy/corpora/musl1336.list"

MUSLF=(-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
       "-I$CORP/libc/musl/arch/x86_64" "-I$CORP/libc/musl/arch/generic"
       "-I$CORP/musl-generated/obj/src/internal" "-I$CORP/libc/musl/src/include" "-I$CORP/libc/musl/src/internal"
       "-I$CORP/musl-generated/obj/include" "-I$CORP/libc/musl/include" -c)
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c)
SQLITEF=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c")
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0
      "-I$RAD/src" "-I$HDR/clang" "-I$HDR/gui" "-I$HDR/system"
      -DBUILD_CLI=0 '-DBUILD_TITLE_STRING_LITERAL="raddbg"' "$RAD/src/raddbg/raddbg_main.c")

WORK=$(mktemp -d /dev/shm/wf_moonshot_2b_XXXXXXXX)
trap 'cd "$ROOT"; rm -rf -- "$WORK"' EXIT

: > "$RES/host_smt.txt"
: > "$RES/host_activity.txt"
: > "$RES/results.txt"
: > "$RES/parity.txt"
: > "$RES/pss_simultaneous.txt"

mk_batch() {
    local name="$1" tag="$2" n="$3"; shift 3
    local -a files=("$@")
    local total=${#files[@]}
    local dir="$WORK/$name.$tag"
    rm -rf "$dir"
    for ((i = 0; i < n; i++)); do
        mkdir -p "$dir/d$i"
        {
            echo "@dir=$dir/d$i"
            echo "$CC"
            if [[ "$name" == musl ]]; then printf '%s\n' "${MUSLF[@]}"; else printf '%s\n' "${LUAF[@]}"; fi
        } > "$dir/c$i"
    done
    for ((k = 0; k < total; k++)); do
        local i=$((k * n / total))
        echo "${files[$k]}" >> "$dir/c$i"
    done
}

mk_copies() {
    local name="$1" tag="$2" n="$3"
    local dir="$WORK/$name.$tag"
    rm -rf "$dir"
    for ((i = 0; i < n; i++)); do
        mkdir -p "$dir/d$i"
        {
            echo "@dir=$dir/d$i"
            echo "$CC"
            if [[ "$name" == sqlite ]]; then printf '%s\n' "${SQLITEF[@]}"; else printf '%s\n' "${RADF[@]}"; fi
            echo "-o"
            echo "$dir/d$i/out.o"
        } > "$dir/c$i"
    done
}

for n_tag in "1:1t" "2:2smt" "7:7t" "14:14smt" "8:8t" "15:15smt"; do
    n="${n_tag%%:*}"; tag="${n_tag##*:}"
    mk_batch musl "$tag" "$n" "${MUSL_FILES[@]}"
    mk_batch lua  "$tag" "$n" "${LUA_FILES[@]}"
done
for n_tag in "1:1t" "2:2smt" "2:2phys" "7:7t" "14:14smt" "8:8t" "15:15smt"; do
    n="${n_tag%%:*}"; tag="${n_tag##*:}"
    mk_copies sqlite "$tag" "$n"
done
for n_tag in "1:1t" "2:2smt" "2:2phys" "7:7t" "14:14smt"; do
    n="${n_tag%%:*}"; tag="${n_tag##*:}"
    mk_copies raddbg "$tag" "$n"
done

cat > "$WORK/thpoff.c" <<'CEOF'
#include <sys/prctl.h>
#include <unistd.h>
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    prctl(PR_SET_THP_DISABLE, 1, 0, 0, 0);
    execv(argv[1], argv + 1);
    return 127;
}
CEOF

# Shared helper sourced inside each exclusive.sh hold
cat > "$WORK/helpers.sh" <<'HEOF'
CPUS_1="0"
CPUS_2SMT="0,8"
CPUS_2PHYS="0,1"
CPUS_7="0,1,3,4,5,6,7"
CPUS_14="0,1,3,4,5,6,7,8,9,11,12,13,14,15"
CPUS_8="0,1,2,3,4,5,6,7"
CPUS_15="0,1,2,3,4,5,6,7,8,9,11,12,13,14,15"

run_one() {
    local label="$1" runner="$2" pcpu="$3" reps="$4" cpu_arg="$5" thp="$6" dir="$7" n="$8"
    local -a cmdfiles=()
    for ((i = 0; i < n; i++)); do cmdfiles+=("$dir/c$i"); done
    local vm0 vm1 out perf_line
    vm0=$(awk '/^(thp_fault_alloc|thp_fault_fallback|pgfault|pgmajfault) / {print $1"="$2}' /proc/vmstat | tr '\n' ' ')
    out=$(PARRUN_THP="$thp" taskset -c "$pcpu" perf stat -x, -e cycles:u,cycles:k,minor-faults -o "$WORK/ps.csv" -- "$runner" "$reps" "$cpu_arg" "${cmdfiles[@]}")
    vm1=$(awk '/^(thp_fault_alloc|thp_fault_fallback|pgfault|pgmajfault) / {print $1"="$2}' /proc/vmstat | tr '\n' ' ')
    perf_line=$(awk -F, -v tot=$((reps + 1)) '
        $3 ~ /cycles:u/ {u=$1; upct=$6}
        $3 ~ /cycles:k/ {k=$1; kpct=$6}
        $3 ~ /minor-faults/ {f=$1; fpct=$6}
        END {
            printf "cycles_per_rep: user=%.3fM(%.1f%%) kernel=%.3fM(%.1f%%) total=%.3fM | perf_minflt_per_rep=%.1f(%.1f%%)",
                   u/(tot*1e6), upct+0, k/(tot*1e6), kpct+0, (u+k)/(tot*1e6), f/tot, fpct+0
        }
    ' "$WORK/ps.csv")
    printf "CASE %s | thp=%s | cpus=%s | %s | %s | vm0=[%s] vm1=[%s]\n" \
        "$label" "$thp" "$cpu_arg" "$out" "$perf_line" "$vm0" "$vm1"
}

run_noperf() {
    local label="$1" runner="$2" pcpu="$3" reps="$4" cpu_arg="$5" thp="$6" dir="$7" n="$8"
    local -a cmdfiles=()
    for ((i = 0; i < n; i++)); do cmdfiles+=("$dir/c$i"); done
    local out
    out=$(PARRUN_THP="$thp" taskset -c "$pcpu" "$runner" "$reps" "$cpu_arg" "${cmdfiles[@]}")
    printf "WALL_ONLY %s | thp=%s | cpus=%s | %s\n" "$label" "$thp" "$cpu_arg" "$out"
}
HEOF

run_locked_block() {
    "$HOST/exclusive.sh" timeout -k 5 120 bash -ec '
        test "$BUSTER_9700X_HELD" = 1
        grep -q "FLOCK.*WRITE" /proc/$$/fdinfo/9
        exec "$@"
    ' -- "$@"
}

# Hold 1 (~6 s): host read-only sysfs snapshot + musl 1,336
run_locked_block bash -ec '
    WORK="$1"; RES="$2"; PARRUN="$3"; PARRUN_LIST="$4"
    source "$WORK/helpers.sh"
    {
        echo "=== READ-ONLY HOST SMT/CPU CONFIG ($(date -u +%FT%TZ)) ==="
        uname -a
        echo "cpu/online: $(cat /sys/devices/system/cpu/online)"
        echo "cpu/possible: $(cat /sys/devices/system/cpu/possible)"
        echo "cpu/offline: $(cat /sys/devices/system/cpu/offline)"
        echo "smt/active: $(cat /sys/devices/system/cpu/smt/active)"
        echo "smt/control: $(cat /sys/devices/system/cpu/smt/control)"
        echo "thp/enabled: $(cat /sys/kernel/mm/transparent_hugepage/enabled)"
        echo "thp/shmem_enabled: $(cat /sys/kernel/mm/transparent_hugepage/shmem_enabled)"
        for c in /sys/devices/system/cpu/cpu[0-9]*; do
            n=${c##*/cpu}
            on=1; [ -f "$c/online" ] && on=$(cat "$c/online")
            gov=na; [ -f "$c/cpufreq/scaling_governor" ] && gov=$(cat "$c/cpufreq/scaling_governor" 2>/dev/null || echo busy)
            epp=na; [ -f "$c/cpufreq/energy_performance_preference" ] && epp=$(cat "$c/cpufreq/energy_performance_preference" 2>/dev/null || echo busy)
            sib=na; [ -f "$c/topology/thread_siblings_list" ] && sib=$(cat "$c/topology/thread_siblings_list" 2>/dev/null || echo na)
            cid=na; [ -f "$c/topology/core_id" ] && cid=$(cat "$c/topology/core_id" 2>/dev/null || echo na)
            printf "cpu%-2s online=%s core=%-2s siblings=%-5s gov=%-12s epp=%s\n" "$n" "$on" "$cid" "$sib" "$gov" "$epp"
        done | sort -V
    } > "$RES/host_smt.txt" 2>&1
    {
        echo "=== HOST ACTIVITY 2b_musl ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    } >> "$RES/host_activity.txt" 2>&1

    for thp in on off; do
        run_one "musl_1t_cpu0"         "$PARRUN_LIST" 15 9 "$CPUS_1"    "$thp" "$WORK/musl.1t"    1
        run_one "musl_2smt_cpu0_8"     "$PARRUN_LIST" 15 9 "$CPUS_2SMT" "$thp" "$WORK/musl.2smt"  2
        run_one "musl_7t_phys"         "$PARRUN_LIST" 2  9 "$CPUS_7"    "$thp" "$WORK/musl.7t"    7
        run_one "musl_14smt_7cores"    "$PARRUN_LIST" 2  9 "$CPUS_14"   "$thp" "$WORK/musl.14smt" 14
        run_one "musl_8t_parrun_stock" "$PARRUN"      15 9 "0"          "$thp" "$WORK/musl.8t"    8
        run_one "musl_15smt_allonline" "$PARRUN_LIST" 2  9 "$CPUS_15"   "$thp" "$WORK/musl.15smt" 15
        if [[ "$thp" == off ]]; then
            run_noperf "musl_7t_phys"         "$PARRUN_LIST" 2  9 "$CPUS_7"  "$thp" "$WORK/musl.7t"    7
            run_noperf "musl_14smt_7cores"    "$PARRUN_LIST" 2  9 "$CPUS_14" "$thp" "$WORK/musl.14smt" 14
            run_noperf "musl_8t_parrun_stock" "$PARRUN"      15 9 "0"        "$thp" "$WORK/musl.8t"    8
            run_noperf "musl_15smt_allonline" "$PARRUN_LIST" 2  9 "$CPUS_15" "$thp" "$WORK/musl.15smt" 15
        fi
    done >> "$RES/results.txt" 2>&1
    {
        a=$(cd "$WORK/musl.1t/d0" && sha256sum *.o | sort -k2 | sha256sum | cut -c1-16)
        for tag_n in "7t:7" "14smt:14" "8t:8" "15smt:15"; do
            tag="${tag_n%%:*}"; n="${tag_n##*:}"
            b=$(for ((i=0;i<n;i++)); do (cd "$WORK/musl.$tag/d$i" && sha256sum *.o); done | sort -k2 | sha256sum | cut -c1-16)
            cnt=$(for ((i=0;i<n;i++)); do ls -1 "$WORK/musl.$tag/d$i"/*.o; done | wc -l)
            echo "musl parity $tag (n=$n files=$cnt): 1t=$a split=$b $( [[ "$a" == "$b" ]] && echo IDENTICAL || echo DIFFERENT )"
        done
    } >> "$RES/parity.txt" 2>&1
' -- "$WORK" "$RES" "$PARRUN" "$PARRUN_LIST"

# Hold 2 (~2 s): Lua 33
run_locked_block bash -ec '
    WORK="$1"; RES="$2"; PARRUN="$3"; PARRUN_LIST="$4"
    source "$WORK/helpers.sh"
    for thp in on off; do
        run_one "lua_1t_cpu0"         "$PARRUN_LIST" 15 9 "$CPUS_1"    "$thp" "$WORK/lua.1t"    1
        run_one "lua_2smt_cpu0_8"     "$PARRUN_LIST" 15 9 "$CPUS_2SMT" "$thp" "$WORK/lua.2smt"  2
        run_one "lua_7t_phys"         "$PARRUN_LIST" 2  9 "$CPUS_7"    "$thp" "$WORK/lua.7t"    7
        run_one "lua_14smt_7cores"    "$PARRUN_LIST" 2  9 "$CPUS_14"   "$thp" "$WORK/lua.14smt" 14
        run_one "lua_8t_parrun_stock" "$PARRUN"      15 9 "0"          "$thp" "$WORK/lua.8t"    8
        run_one "lua_15smt_allonline" "$PARRUN_LIST" 2  9 "$CPUS_15"   "$thp" "$WORK/lua.15smt" 15
        if [[ "$thp" == off ]]; then
            run_noperf "lua_7t_phys"         "$PARRUN_LIST" 2  9 "$CPUS_7"  "$thp" "$WORK/lua.7t"    7
            run_noperf "lua_14smt_7cores"    "$PARRUN_LIST" 2  9 "$CPUS_14" "$thp" "$WORK/lua.14smt" 14
        fi
    done >> "$RES/results.txt" 2>&1
    {
        a=$(cd "$WORK/lua.1t/d0" && sha256sum *.o | sort -k2 | sha256sum | cut -c1-16)
        for tag_n in "7t:7" "14smt:14" "8t:8" "15smt:15"; do
            tag="${tag_n%%:*}"; n="${tag_n##*:}"
            b=$(for ((i=0;i<n;i++)); do (cd "$WORK/lua.$tag/d$i" && sha256sum *.o); done | sort -k2 | sha256sum | cut -c1-16)
            cnt=$(for ((i=0;i<n;i++)); do ls -1 "$WORK/lua.$tag/d$i"/*.o; done | wc -l)
            echo "lua parity $tag (n=$n files=$cnt): 1t=$a split=$b $( [[ "$a" == "$b" ]] && echo IDENTICAL || echo DIFFERENT )"
        done
    } >> "$RES/parity.txt" 2>&1
' -- "$WORK" "$RES" "$PARRUN" "$PARRUN_LIST"

# Hold 3 (~4 s): sqlite3.c N-copy throughput
run_locked_block bash -ec '
    WORK="$1"; RES="$2"; PARRUN="$3"; PARRUN_LIST="$4"
    source "$WORK/helpers.sh"
    for thp in on off; do
        run_one "sqlite_1c_cpu0"       "$PARRUN_LIST" 15 9 "$CPUS_1"     "$thp" "$WORK/sqlite.1t"    1
        run_one "sqlite_2c_smt0_8"     "$PARRUN_LIST" 15 9 "$CPUS_2SMT"  "$thp" "$WORK/sqlite.2smt"  2
        run_one "sqlite_2c_phys0_1"    "$PARRUN_LIST" 15 9 "$CPUS_2PHYS" "$thp" "$WORK/sqlite.2phys" 2
        run_one "sqlite_7c_phys"       "$PARRUN_LIST" 2  9 "$CPUS_7"     "$thp" "$WORK/sqlite.7t"    7
        run_one "sqlite_14c_smt7"      "$PARRUN_LIST" 2  9 "$CPUS_14"    "$thp" "$WORK/sqlite.14smt" 14
        run_one "sqlite_8c_phys0_7"    "$PARRUN"      15 9 "0"           "$thp" "$WORK/sqlite.8t"    8
        run_one "sqlite_15c_allonline" "$PARRUN_LIST" 2  9 "$CPUS_15"    "$thp" "$WORK/sqlite.15smt" 15
    done >> "$RES/results.txt" 2>&1
' -- "$WORK" "$RES" "$PARRUN" "$PARRUN_LIST"

# Hold 4 (~7 s): raddbg_main.c N-copy throughput
run_locked_block bash -ec '
    WORK="$1"; RES="$2"; PARRUN="$3"; PARRUN_LIST="$4"
    source "$WORK/helpers.sh"
    for thp in on off; do
        run_one "raddbg_1c_cpu0"    "$PARRUN_LIST" 15 5 "$CPUS_1"     "$thp" "$WORK/raddbg.1t"    1
        run_one "raddbg_2c_smt0_8"  "$PARRUN_LIST" 15 5 "$CPUS_2SMT"  "$thp" "$WORK/raddbg.2smt"  2
        run_one "raddbg_2c_phys0_1" "$PARRUN_LIST" 15 5 "$CPUS_2PHYS" "$thp" "$WORK/raddbg.2phys" 2
        run_one "raddbg_7c_phys"    "$PARRUN_LIST" 2  5 "$CPUS_7"     "$thp" "$WORK/raddbg.7t"    7
        run_one "raddbg_14c_smt7"   "$PARRUN_LIST" 2  5 "$CPUS_14"    "$thp" "$WORK/raddbg.14smt" 14
    done >> "$RES/results.txt" 2>&1
' -- "$WORK" "$RES" "$PARRUN" "$PARRUN_LIST"

# Hold 5 (~6 s): simultaneous PSS/RSS/Private_Dirty/AnonHugePages snapshots via FIFO barrier
run_locked_block bash -ec '
    WORK="$1"; RES="$2"; CLANG="$3"
    source "$WORK/helpers.sh"
    "$CLANG" -O2 "$WORK/thpoff.c" -o "$WORK/thpoff"
    snap() {
        local label="$1" thp="$2" cpu_list="$3" mode="$4" dir="$5" n="$6"
        IFS="," read -r -a cpus <<< "$cpu_list"
        local pids=() fifos=()
        for ((i = 0; i < n; i++)); do
            local d="$dir/pss_d$i"
            rm -rf "$d"; mkdir -p "$d"
            mapfile -t lines < "$dir/c$i"
            local cmd=("${lines[@]:1}")
            local fifo
            if [[ "$mode" == batch ]]; then
                local last_src="${cmd[-1]}"
                fifo="$d/$(basename "${last_src%.c}.o")"
            else
                fifo="$d/out.o"
                cmd[-1]="$fifo"
            fi
            mkfifo "$fifo"
            fifos+=("$fifo")
            if [[ "$thp" == off ]]; then
                ( cd "$d" && exec taskset -c "${cpus[$i]}" "$WORK/thpoff" "${cmd[@]}" ) &
            else
                ( cd "$d" && exec taskset -c "${cpus[$i]}" "${cmd[@]}" ) &
            fi
            pids+=($!)
        done
        local blocked=0
        for _ in $(seq 1 40); do
            blocked=0
            for pid in "${pids[@]}"; do
                local st
                st=$(awk "{print \$3}" "/proc/$pid/stat" 2>/dev/null || echo X)
                if [[ "$st" == "S" ]]; then blocked=$((blocked + 1)); fi
            done
            if (( blocked == n )); then sleep 0.1; break; fi
            sleep 0.05
        done
        local sum_rss=0 sum_pss=0 sum_pd=0 sum_sc=0 sum_sd=0 sum_ah=0 alive=0
        for pid in "${pids[@]}"; do
            if [[ -r "/proc/$pid/smaps_rollup" ]]; then
                alive=$((alive + 1))
                read -r rss pss pd sc sd ah < <(awk '\''
                    /^Rss:/ {r=$2} /^Pss:/ {p=$2} /^Private_Dirty:/ {pd=$2}
                    /^Shared_Clean:/ {sc=$2} /^Shared_Dirty:/ {sd=$2} /^AnonHugePages:/ {ah=$2}
                    END {printf "%d %d %d %d %d %d\n", r+0, p+0, pd+0, sc+0, sd+0, ah+0}
                '\'' "/proc/$pid/smaps_rollup")
                sum_rss=$((sum_rss + rss)); sum_pss=$((sum_pss + pss)); sum_pd=$((sum_pd + pd))
                sum_sc=$((sum_sc + sc)); sum_sd=$((sum_sd + sd)); sum_ah=$((sum_ah + ah))
            fi
        done
        local dpids=()
        for fifo in "${fifos[@]}"; do ( cat "$fifo" > /dev/null 2>&1 ) & dpids+=($!); done
        local bad=0
        for pid in "${pids[@]}"; do wait "$pid" || bad=$((bad + 1)); done
        for dp in "${dpids[@]}"; do wait "$dp" || true; done
        printf "PSS %s | thp=%s | n=%d alive=%d blocked=%d bad=%d | RSS=%.2f MB | PSS=%.2f MB | Private_Dirty=%.2f MB | Shared_Clean=%.2f MB | Shared_Dirty=%.2f MB | AnonHugePages=%.2f MB\n" \
            "$label" "$thp" "$n" "$alive" "$blocked" "$bad" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_rss/1024}")" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_pss/1024}")" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_pd/1024}")" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_sc/1024}")" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_sd/1024}")" \
            "$(awk "BEGIN{printf \"%.2f\", $sum_ah/1024}")"
        for ((i = 0; i < n; i++)); do rm -rf "$dir/pss_d$i"; done
    }
    for thp in on off; do
        snap "musl_1t"    "$thp" "$CPUS_1"  batch "$WORK/musl.1t"     1
        snap "musl_7t"    "$thp" "$CPUS_7"  batch "$WORK/musl.7t"     7
        snap "musl_14smt" "$thp" "$CPUS_14" batch "$WORK/musl.14smt"  14
        snap "musl_8t"    "$thp" "$CPUS_8"  batch "$WORK/musl.8t"     8
        snap "musl_15smt" "$thp" "$CPUS_15" batch "$WORK/musl.15smt"  15
        snap "lua_1t"     "$thp" "$CPUS_1"  batch "$WORK/lua.1t"      1
        snap "lua_7t"     "$thp" "$CPUS_7"  batch "$WORK/lua.7t"      7
        snap "lua_14smt"  "$thp" "$CPUS_14" batch "$WORK/lua.14smt"   14
        snap "lua_8t"     "$thp" "$CPUS_8"  batch "$WORK/lua.8t"      8
        snap "lua_15smt"  "$thp" "$CPUS_15" batch "$WORK/lua.15smt"   15
        snap "sqlite_7c"  "$thp" "$CPUS_7"  copy  "$WORK/sqlite.7t"   7
        snap "sqlite_14c" "$thp" "$CPUS_14" copy  "$WORK/sqlite.14smt" 14
    done >> "$RES/pss_simultaneous.txt" 2>&1
    {
        echo "=== HOST ACTIVITY 2b_end ($(date -u +%FT%TZ)) ==="
        cat /proc/loadavg
        ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
    } >> "$RES/host_activity.txt" 2>&1
' -- "$WORK" "$RES" "$CLANG"

echo "SUB-GATE 2B 5-HOLD COMPLETE"
