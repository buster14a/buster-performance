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
sqlargs=(--file "$sql/sqlite3.c" -w "-I$sql" -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
link_pads() {
    for pad in 0 512 1024; do
        printf '.text\n.balign 16\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' "$pad" |
            "$clang" -x assembler -c - -o bin/pad.o
        exe=bin/$1$pad
        "$clang" bin/pad.o "bin/$1.o" -lm -o "$exe"
        sha256sum "$exe"
        nm -nS "$exe" | grep -E ' (wf_opt_ssa_finalize|boundary|publish|stock_one|restore_rows|main|batch|dispatch|group_rows|keys)$'
    done
}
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
build-columns)
    python3 scripts/columns.py
    sha256sum scripts/{columns.py,columns.h,boundary.h,pmu.h} bin/{columns.c,buster/compiler/*.h,buster/compiler/*.c}
    "$clang" -Ibin -Iscripts "${flags[@]}" -gline-tables-only -c bin/columns.c -o bin/columns.o
    link_pads columns
    for pad in 0 512 1024; do
        for arm in 0 1 2 3 4 5; do
            echo "pad=$pad arm=$arm"
            ARM=$arm "bin/columns$pad" --dump-bin bin/check.wfir "${sqlargs[@]}"
            cmp "$dump" bin/check.wfir
        done
    done
    sha256sum "$dump" bin/check.wfir
    ;;
pair-columns)
    sha256sum bin/columns{0,512,1024} scripts/measure.py "$dump"
    python3 scripts/measure.py columns "${sqlargs[@]}"
    sha256sum out/columns.csv
    ;;
build-match)
    python3 scripts/match.py
    "$clang" "${b2flags[@]}" bin/plan.c -o bin/plan -lm
    bin/plan --dump "$dump"
    python3 scripts/bake.py
    sha256sum scripts/{match.py,bake.py,batch.h,key.h,pmu.h} bin/{plan,plan.c,count.h,trace,mult.h,oracle,match.c}
    "$clang" "${b2flags[@]}" -c bin/match.c -o bin/match.o
    link_pads match
    for pad in 0 512 1024; do
        for arm in 0 1 2 3 4 5; do
            echo "pad=$pad arm=$arm"
            ARM=$arm "bin/match$pad" --dump "$dump"
        done
    done
    ;;
pair-match)
    sha256sum bin/match{0,512,1024} scripts/measure.py "$dump" bin/oracle
    python3 scripts/measure.py match --dump "$dump"
    sha256sum out/match.csv
    ;;
build-driver)
    python3 scripts/driver.py
    sha256sum driver.tar.gz scripts/{driver.py,columns.h} bin/current/{driver.c,buster/compiler/c_wavefront_opt_b2.h}
    wf=driver/tools/wavefront
    zen=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
    read -r -a compile < <(sed -n 's/^buster-wf-opt compile //p' "$wf/drivers.flags")
    read -r -a link < <(sed -n 's/^buster-wf-opt link //p' "$wf/drivers.flags")
    "$clang" -O2 -Wall -Wextra -Werror "$wf/wf_bench.c" -lm -o bin/wf_bench
    for pad in 0 1056 2112; do
        date -u +%FT%TZ
        exe=bin/opt$pad
        "$clang" "${zen[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$pad -Ibin/current -Idriver/src "-I$wf" \
            -c bin/current/driver.c -o bin/driver.o
        "$clang" -DWF_PAD_BYTES=$pad -c "$wf/wf_pad.c" -o bin/pad.o
        "$clang" bin/pad.o bin/driver.o -o "$exe" "${link[@]}"
        sha256sum "$exe"
        nm -nS "$exe" | grep -E ' (stock_columns|fast_columns|wf_opt_ssa_finalize)$'
        for arm in 0 1 2; do
            echo "pad=$pad arm=$arm"
            extra=()
            if [ "$arm" = 2 ]; then extra=(--opt-verify); fi
            "$exe" --col=$arm -O2 -c -w -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$sql" \
                "${extra[@]}" "$sql/sqlite3.c" -o bin/trial.o
            sha256sum bin/trial.o
            if [ "$pad:$arm" = 0:0 ]; then cp bin/trial.o bin/reference.o; fi
            cmp bin/reference.o bin/trial.o
        done
    done
    sha256sum bin/wf_bench bin/reference.o
    bin/wf_bench --check-placements bin/opt{0,1056,2112}
    ;;
pair-driver)
    sha256sum bin/wf_bench bin/opt{0,1056,2112} "$sql/sqlite3.c" bin/reference.o
    cat /sys/devices/system/cpu/cpu{2/cpufreq/scaling_governor,10/online}
    args=()
    for pad in 0 1056 2112; do
        for arm in 0 1; do
            if [ "${#args[@]}" -gt 0 ]; then args+=(:::); fi
            args+=("p${pad}a$arm" "bin/opt$pad" "--col=$arm" -O2 -c -w -DSQLITE_THREADSAFE=0
                   -DSQLITE_OMIT_LOAD_EXTENSION "-I$sql" "$sql/sqlite3.c" -o "bin/p${pad}a$arm.o")
        done
    done
    bin/wf_bench --cpu 2 --reps 31 --bytes "$(stat -c%s "$sql/sqlite3.c")" --raw out/driver.raw --pair -- "${args[@]}"
    for obj in bin/p{0,1056,2112}a{0,1}.o; do cmp bin/reference.o "$obj"; done
    sha256sum out/driver.raw bin/p{0,1056,2112}a{0,1}.o
    ;;
*) exit 2 ;;
esac
