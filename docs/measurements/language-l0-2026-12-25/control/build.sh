#!/bin/bash
# The official control and runner at the pinned revision. Run from a work
# directory containing buster/ and this record's control/ directory.
set -euo pipefail
export LC_ALL=C
revision=e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f
test "$(git -C buster rev-parse HEAD)" = "$revision"
git -C buster diff --quiet "$revision"
mkdir -p bin
( cd buster && BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags ) > bin/cpu.flags
mapfile -d '' -t cpu < bin/cpu.flags
if [[ ${BUSTER_TOOLCHAIN:-ci} != path ]]; then
    tool=${XDG_CACHE_HOME:-$HOME/.cache}/buster/ci-tools-2/session-toolchain
    directories=$(BUSTER_SOURCE_ROOT="$PWD/buster" "$tool" stage)
    export PATH=$directories:$PATH
    test "$(clang --version | head -1)" = "$(BUSTER_SOURCE_ROOT="$PWD/buster" "$tool" identity)"
fi
command -v clang > bin/clang.path
git -C buster rev-parse HEAD
uname -srmo
grep -m1 'model name' /proc/cpuinfo
clang --version
ld --version | head -1
sha256sum "$(command -v clang)"
read -r -a compile < <(sed -n 's/^buster-cc compile //p' buster/src/buster/app/drivers.flags)
read -r -a link < <(sed -n 's/^buster-cc link //p' buster/src/buster/app/drivers.flags)
printf 'flags'; printf ' %q' "${cpu[@]}" "${compile[@]}" "${link[@]}"; printf '\n'
dev=buster/src/buster/tools/dev
clang -O2 -Wall -Wextra -Werror "$dev/bench.c" -o bin/wf_bench -lm
pids=()
pads=(0 1056 2112 3168)
for pad in "${pads[@]}"; do
    (
        clang "${cpu[@]}" "${compile[@]}" -DBUSTER_WF_HOT_PAD_BYTES="$pad" -Ibuster/src -c buster/src/buster/app/cc.c -o "bin/driver$pad.o"
        clang -DWF_PAD_BYTES="$pad" -c "$dev/pad.c" -o "bin/pad$pad.o"
        clang "bin/pad$pad.o" "bin/driver$pad.o" -o "bin/cc$pad" "${link[@]}"
    ) &
    pids+=("$!")
done
failed=0
for pid in "${pids[@]}"; do wait "$pid" || failed=1; done
test "$failed" -eq 0
sha256sum bin/wf_bench bin/cpu.flags bin/cc{0,1056,2112,3168}
bin/wf_bench --check-placements bin/cc{0,1056,2112,3168}
