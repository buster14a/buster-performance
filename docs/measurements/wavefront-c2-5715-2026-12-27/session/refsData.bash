#!/usr/bin/env bash
set -euo pipefail
export LC_ALL=C
r=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27
a=/workspace/c2-work/initial
s=/workspace/c2-src
d=/workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/runs/26024aa7f
cd "$s"
{
    uname -sm
    head -1 /etc/os-release
    ldd --version |head -1 || true
    grep -m1 '^model name' /proc/cpuinfo
    clang --version|head -2
    llvm-objdump --version|head -2
    gcc --version|head -1
    objdump --version |head -1
    ld --version|head -1
    jq --version
    echo
    printf 'Host flags\n'
    tr '\0' ' ' < "$a/../host.flags" | sed 's/ *$//'
    echo
    printf 'Tool and input file hashes\n'
    sha256sum tools/ci/fetch-pinned.c tests/wavefront/objcheck/shapes.c
    cd /workspace/c2-inputs
    sha256sum corpus/MANIFESTS.sha256 corpus/manifests/{headers,headers-bundle,sqlite,libc,musl-generated}.sha256 lua/src/lua.c
    for repo in c-testsuite raddebugger; do
        printf '%s  %s\n' "$(git -C "$repo" rev-parse HEAD)" "$repo"
        git -C "$repo" diff --exit-code HEAD
    done
    echo
    printf 'RAD system header overlay packages\n'
    cd /workspace/c2-work/pkgs
    sha256sum *.deb
} > "$d/host.txt"
cd "$a/base/objects"
{
    for unit in addr_const case_conditional function_truth; do
        for flavor in wf clang; do
            printf '%s-%s\n' "$unit" "$flavor"
            readelf -Ws "$unit-$flavor.o"|grep -E ' (cc_places|cc_second|ac_arr|ft_own_weak)$'
            if test "$unit" = case_conditional; then readelf -WS "$unit-$flavor.o" |grep -E '\] \.text '; fi
        done
    done
    printf 'clean far link\n'
    readelf -WS "$a/references/init_addr/far-wf"|grep -E '\] \.(text|data) '
} > "$d/logs/reference-elf.txt"
wc -l "$d/host.txt"
tail -10 "$d/logs/reference-elf.txt"
