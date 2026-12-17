#!/usr/bin/env bash
# Run after run.sh in the same private directory. The sed command loads just the prologue and run_locked.
set -euo pipefail
source <(sed '/^for variant in stock probe/,$d' run.sh)
export TZ=UTC
date -u
sha256sum "$clang"
for v in stock probe; do
    od -An -j 1929047 -N 18 -c "out-lnk-$v/lnk.o"
    (cd "$v" && run_locked "$clang" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Wl,--wrap=time -Isrc tools/wavefront/wf_cc.c ../fixed.c -o "../$v-fixed")
    name=lnk
    source workloads.sh
    (cd "$fixtures/rad/raddebugger/build" && run_locked "$root/$v-fixed" -c -w "${args[@]}" -o "$root/$v-fixed.o") 2>"$v-fixed.txt"
done
sha256sum stock-fixed probe-fixed stock-fixed.o probe-fixed.o
cmp stock-fixed.o probe-fixed.o
echo "fixed time lnk identical"
run_locked /usr/bin/ar --version | head -1
run_locked /usr/bin/llvm-ar --version
run_locked perf --version
cat /sys/devices/system/cpu/cpu2/cpufreq/scaling_governor
cat /sys/kernel/mm/transparent_hugepage/{enabled,shmem_enabled}
work=$(mktemp -d /dev/shm/wf5299-XXXXXXXX)
trap 'cd "$root"; rm -rf -- "$work"' EXIT
for name in lua33 musl1336; do
    source "$root/workloads.sh"
    args=( "${args[@]/--preamble-stats/}" )
    inputs=()
    for arg in "${args[@]}"; do
        if [[ -n $arg ]]; then inputs+=("$arg"); fi
    done
    mkdir "$work/$name"
    cd "$work/$name"
    for round in {0..7}; do
        echo "run $name $round compile"
        run_locked perf stat -x, -e duration_time,cycles:u,cycles:k,minor-faults -- "$root/stock-cc" -c -w "${inputs[@]}"
        if [[ $round == 0 ]]; then
            diff -qr . "$root/out-$name-stock"
            wc -c ./*.o | tail -1
        fi
        archivers=(llvm-ar ar)
        if ((round % 2)); then archivers=(ar llvm-ar); fi
        for arch in "${archivers[@]}"; do
            echo "run $name $round $arch"
            run_locked perf stat -x, -e duration_time,cycles:u,cycles:k,minor-faults -- "/usr/bin/$arch" rcsD "$arch.a" *.o
            if [[ $round == 0 ]]; then
                wc -c "$arch.a"
                sha256sum "$arch.a"
                run_locked "/usr/bin/$arch" t "$arch.a" | wc -l
            fi
            unlink "$arch.a"
        done
        rm -- *.o
    done
done
