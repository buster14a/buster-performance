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
echo "job $*"
root=$PWD
export PATH="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$HOME/.cache/buster/build-tools/cmake-4.4.3-ninja-1.13.2/bin:$PATH"
mkdir -p "$root/tmp"
export TMPDIR="$root/tmp"
case "$1" in
prepare)
    uname -srm
    grep -m1 'model name' /proc/cpuinfo
    clang --version
    cmake --version
    git -C repo rev-parse origin/main
    cd baseline
    clang -O2 tools/ci/fetch-pinned.c -o ../bin/fetch-pinned
    clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -lm -o ../bin/wf_bench
    clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o ../bin/wf_gates
    zen=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
    for name in buster-wf-cc buster-wf-opt; do
        read -r -a compile < <(sed -n "s/^$name compile //p" tools/wavefront/drivers.flags)
        read -r -a link < <(sed -n "s/^$name link //p" tools/wavefront/drivers.flags)
        unit=wf_cc
        if [ "$name" = buster-wf-opt ]; then unit=wf_opt_cc; fi
        clang "${zen[@]}" "${compile[@]}" -Isrc "tools/wavefront/$unit.c" -o "../bin/parent-$name" "${link[@]}" &
        pids+=("$!")
    done
    for pid in "${pids[@]}"; do wait "$pid"; done
    sha256sum ../bin/{parent-*,wf_gates,wf_bench,fetch-pinned}
    export BUSTER_CI_CACHE="$HOME/.cache/buster/ci" BUSTER_WAVEFRONT_CORPUS_SOURCE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
    ../bin/fetch-pinned wavefront "$root/inputs"
    ;;
sweep-build)
    cd repo
    export BUSTER_SWEEP_DRIVER=buster-wf-opt
    export BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33,musl1336,ctest220,raddbg,radbin,lnk
    "$root/bin/wf_bench" --sweep build "$root/sweep" "$root/inputs"
    sha256sum ../sweep/manifest
    sed -n 's/^model name[^:]*: //p;T;q' /proc/cpuinfo > ../sweep/machine
    ;;
gates)
    cd repo
    export PATH="$root/tools/usr/bin:$PATH"
    git rev-parse HEAD origin/main
    command -v clang llvm-objdump qemu-x86_64
    qemu-x86_64 --version
    "$root/bin/wf_gates" --arch vector --inputs "$root/inputs" --clang "$(command -v clang)" --require-qemu \
        --tmp "$root/tmp/gates" --keep-tmp --parent-cc "$root/bin/parent-buster-wf-cc" --parent-opt "$root/bin/parent-buster-wf-opt"
    ;;
msan|tsan)
    cd repo
    which="$1"
    if [ "$which" = msan ]; then list=msan,equiv; else list=tsan,number,gen; fi
    "$root/bin/wf_gates" --only "$list" --arch vector --inputs "$root/inputs" --clang "$(command -v clang)" --tmp "$root/tmp/$which"
    ;;
csmith)
    cd repo
    export PATH="$root/tools/usr/bin:$PATH"
    csmith --version
    cat "$root/tools/selected"
    g="$root/tmp/gates"
    # Same invocation as wf_gate_csmith, setting the package's private include directory.
    clang -O1 -Wall -Wextra -Werror tools/wavefront/wf_opt_diff.c -o "$root/bin/wf_opt_diff"
    "$root/bin/wf_opt_diff" csmith --seeds 1..160 --wf-cc "$g/buster-wf-cc" --wf-opt "$g/buster-wf-opt" \
        --objcheck "$g/wf_objcheck" --clang "$(command -v clang)" --known "$PWD/tests/wavefront/opt_exec/csmith_known.tsv" \
        --dir "$root/tmp/csmith" --csmith-include "$root/tools/usr/include/csmith"
    ;;
host)
    cd repo
    export PATH="$root/tools/usr/bin:$PATH"
    mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
    mapfile -d '' -t v3 < <(BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags)
    flags=(-std=c17 -O2 -Isrc -Wall -Wextra -Werror)
    clang "${flags[@]}" "${zen[@]}" -DBUSTER_ISA_TEST_REF -c tools/wavefront/wf_host_isa_test.c -o ../bin/isa_ref.o
    clang "${flags[@]}" "${v3[@]}" -DBUSTER_ISA_TEST_EMU -c tools/wavefront/wf_host_isa_test.c -o ../bin/isa_emu.o
    clang "${flags[@]}" -march=x86-64 -DBUSTER_ISA_TEST_MAIN -c tools/wavefront/wf_host_isa_test.c -o ../bin/isa_main.o
    clang ../bin/isa_{ref,emu,main}.o -o ../bin/wf_host_isa_test
    ../bin/wf_host_isa_test --repo . --require-avx512
    "$root/bin/wf_gates" --only build --arch v3 --linker clang --inputs "$root/inputs" --clang "$(command -v clang)" \
        --tmp "$root/tmp/v3" --keep-tmp --require-qemu
    clang -std=c17 -O2 -Wall -Wextra -Werror tools/wavefront/wf_host_diff.c -o ../bin/wf_host_diff
    ../bin/wf_host_diff --zen5-dir "$root/tmp/gates" --v3-dir "$root/tmp/v3" --inputs "$root/inputs" --repo .
    ;;
m0)
    cd repo
    git --git-dir="$HOME/.cache/buster/ci/sqlite.git" show ccc132c5be20ab5c755c97a08d06b1b592fef330:test/speedtest1.c > "$root/tmp/speedtest1.c"
    sha256sum "$root/tmp/speedtest1.c"
    clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_opt_bench.c -o ../bin/wf_opt_bench -lm
    ../bin/wf_opt_bench --self-test
    ../bin/wf_opt_bench --check-m0 --repo "$PWD" --clang "$(command -v clang)" --wf-cc "$root/tmp/gates/buster-wf-cc" --host-arch znver5 \
        --sqlite "$root/inputs/corpus/sqlite" --speedtest "$root/tmp/speedtest1.c" --lua "$root/inputs/lua/src" --tmp "$root/tmp/m0"
    ;;
*) exit 2 ;;
esac
