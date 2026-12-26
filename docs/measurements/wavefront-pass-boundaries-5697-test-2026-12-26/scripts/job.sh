#!/usr/bin/env bash
set -euo pipefail
test "${BUSTER_9700X_HELD:-}" = 1
exec 2>&1
snapshot() {
    date -u +%FT%TZ
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,10p'
}
snapshot
trap snapshot EXIT
printf 'job %s\n' "$*"
clang="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
flags=(-std=c17 -O3 -march=znver5 -fno-strict-aliasing -DNDEBUG -Wall -Wextra -Wno-unused-function -Werror -Isrcroot/src -Isrcroot/tools/wavefront)
b2flags=("${flags[@]}" -DBUSTER_WF_B2_ARM=2 -gline-tables-only -Ibin -Iscripts)
sql=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
dump=bin/sqlite3.wfir
case "$1" in
input)
    uname -srm
    grep -m1 'model name' /proc/cpuinfo
    grep Cpus_allowed_list /proc/self/status
    cat /sys/devices/system/cpu/cpu{2/cpufreq/scaling_governor,10/online}
    "$clang" --version
    perf version
    sha256sum source.tar.gz "$sql/sqlite3.c"
    "$clang" "${flags[@]}" srcroot/tools/wavefront/wf_opt_b1_test.c -o bin/b1 -lm
    sha256sum bin/b1
    bin/b1 --file "$sql/sqlite3.c" --dump-bin "$dump" -w "-I$sql" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION
    sha256sum "$dump"
    echo "927570613482a702271901686b35fd6a743aedd1cf79bb71bc60840d99df9046  $dump" | sha256sum --check
    ;;
build)
    python3 scripts/prepare.py
    "$clang" "${b2flags[@]}" bin/plan.c -o bin/plan -lm
    bin/plan --dump "$dump"
    python3 scripts/windows.py
    sha256sum bin/{plan,plan.c,count.h,windows.h,timed.c,sizes,visits} scripts/{prepare.py,schedule.h,plan.h,windows.py}
    for arm in stock timed; do
        source=srcroot/tools/wavefront/wf_opt_b2_test.c
        if [ "$arm" = timed ]; then source=bin/timed.c; fi
        "$clang" "${b2flags[@]}" -c "$source" -o "bin/$arm.o"
        for pad in 0 512 1024; do
            printf '.text\n.balign 16\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" |
                "$clang" -x assembler -c - -o bin/pad.o
            exe=bin/$arm$pad
            "$clang" bin/pad.o "bin/$arm.o" -lm -o "$exe"
            sha256sum "$exe"
            nm -nS "$exe" | grep -E ' (wf_b2_soa_(match|ra|live_dce)|main|by_stage)$'
        done
    done
    ;;
verify)
    bin/stock0 --dump "$dump" --verify --dump-mop bin/verified.mop
    echo "85efbedc9bbaf4133d12bc0a9f5659c11d81bb02ee943c32b85004f70585cb56  bin/verified.mop" | sha256sum --check
    for pad in 0 512 1024; do
        for arm in stock:0 timed:0 timed:1; do
            exe=bin/${arm%:*}$pad
            echo "$exe order=${arm#*:}"
            WF_ORDER=${arm#*:} "$exe" --dump "$dump" --kernel all --iters 1 --dump-mop bin/check.mop
            sha256sum bin/check.mop
            cmp bin/verified.mop bin/check.mop
        done
    done
    ;;
pair)
    sha256sum bin/{stock,timed}{0,512,1024} "$dump"
    cat /sys/devices/system/cpu/cpu{2/cpufreq/scaling_governor,10/online}
    python3 scripts/measure.py
    sha256sum out/pmu.csv
    ;;
profile)
    sha256sum bin/stock{0,512,1024} "$dump"
    cat /proc/sys/kernel/perf_event_max_sample_rate
    # One capture of the stock match mode in the same three layouts.
    perf record -q -R -m 256 --no-buildid-cache -e ibs_op/cnt_ctl=1,swfilt=1/u -c 400003 \
        -o bin/match.data -- bash scripts/profile.sh
    sha256sum bin/match.data
    python3 scripts/ibs.py bin/match.data
    ;;
*) exit 2 ;;
esac
