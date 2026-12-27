#!/bin/bash
# On benchpress, from a private directory containing these scripts and data/.
# One short lock per build, validation or placement. The launcher stays outside.
set -euo pipefail
export EXCLUSIVE_OWNER=codex-6247-6b3172
export EXCLUSIVE_TITLE='C++ overload prototype before X2'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6247
export PATH="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH"
unset BUSTER_PASS BUSTER_ROUND BUSTER_GROUP
units=(containers regex ranges llvm json)
stages=(all deduce rank convert)
snapshot()
{
    date -u
    cat /proc/loadavg
    ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | sed -n '1,11p'
}
case "$1" in
    run)
        mkdir -p raw
        for job in build check 0 2112 1056 3168 528 2640 1584 3696; do
            echo "lock for $job"
            "$HOME/buster-fast-bench/exclusive.sh" timeout -k 5 120 bash bench.sh "$job" >>raw/host.log 2>&1
        done
        echo complete
        exit 0 ;;
esac
test "${BUSTER_9700X_HELD:-}" != ""
grep -qm1 'AMD Ryzen 7 9700X' /proc/cpuinfo
echo "job $1"
snapshot
trap snapshot EXIT
case "$1" in
    build)
        uname -srmo
        grep -m1 'model name' /proc/cpuinfo
        clang --version
        ld.lld --version
        sha256sum "$(command -v clang)" resolve.c tape.h perf6247.h build6247.sh audit.c
        bash build6247.sh bin
        clang -std=c17 -O2 -Wall -Wextra -Werror audit.c -o bin/audit
        sha256sum bin/resolve-* >raw/images.sha256
        nm -S bin/resolve-0 | grep -E ' (deduce|convert|rank|resolve|standard|better|bind_type|deduce_one)(_all)?$' >raw/code.txt ;;
    check)
        cd data
        sha256sum -c oracle.sha256
        for unit in fixtures "${units[@]}"; do
            ../bin/resolve-0 check "$unit"
            echo -n "$unit "
            ../bin/audit "$unit.ref" "$unit.got"
        done
        sha256sum -c checked.sha256 ;;
    *)
        pad=$1
        cd data
        program=../bin/resolve-$pad
        for kind in mask multi deduction attempt warm; do
            : >"../raw/$kind-$pad.tsv"
        done
        for round in {1..9}; do
            export BUSTER_ROUND=$round
            for i in {0..4}; do
                unit=${units[(round + i + pad/528) % 5]}
                for k in {0..3}; do
                    export BUSTER_PASS=${stages[(k + round + pad/528) % 4]}
                    taskset -c 2 "$program" time "$unit" >>"../raw/mask-$pad.tsv"
                done
                for group in multi deduction attempt; do
                    BUSTER_GROUP=$group BUSTER_PASS=all taskset -c 2 "$program" time "$unit" >>"../raw/$group-$pad.tsv"
                done
            done
        done
        unset BUSTER_ROUND BUSTER_PASS
        for unit in "${units[@]}"; do
            taskset -c 2 "$program" time "$unit" >>"../raw/warm-$pad.tsv"
        done ;;
esac
