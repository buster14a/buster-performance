#!/usr/bin/env bash
# Local counts only. Run on a machine that has the vector driver's instruction set.
# Arguments: parent source directory, candidate source directory, inputs, new scratch directory.
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
base=$(realpath "$1")
head=$(realpath "$2")
inputs=$(realpath "$3")
mkdir "$4"
cd "$4"
export BUSTER_CAMPAIGN_DIRECTORY=$PWD
export LOCAL_INCLUDE="$(clang -print-resource-dir)/include"
unset BENCH_WAVEFRONT_ONLY
ln -s "$inputs" wavefront-inputs
inc="$base/tools/wavefront"
clang -O2 -Wall -Wextra -Werror "$src/blocks.c" -o blocks
patch -o parity.c "$src/observe.c" < "$src/parity.diff"
clang -O2 -Wall -Wextra -Werror -I"$inc" parity.c -lm -o parity
for arm in base head; do
    mkdir "$arm" "$arm/obj"
    out=$PWD/$arm
    (
        cd "${!arm}"
        mapfile -d '' -t zen < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
        test "${#zen[@]}" -ge 5
        read -r -a compile < <(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags)
        read -r -a link < <(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags)
        clang "${zen[@]}" "${compile[@]}" -Isrc -S tools/wavefront/wf_cc.c -o "$out/driver.s"
        clang "${zen[@]}" "$out/driver.s" -o "$out/driver-check" "${link[@]}"
        "$out/../blocks" "$out/driver.s" "$out/count.s" "$out/meta" wf_pp_parse_macro_body_cold
        clang -march=x86-64-v4 "$out/count.s" -o "$out/buster-wf-cc" "${link[@]}"
    )
    sha256sum "$out/driver-check"
    ./parity same "$arm" "$arm/obj" 3>"$out/rows" >"$out/output.log" 2>&1
    (cd "$arm/obj" && find . -name '*.o' -print0 | sort -z | xargs -0 sha256sum) >"$out/files.txt"
    ./blocks "$out/meta" "$out/rows" >"$arm.tsv" 2>"$out/lines"
    cat "$arm.tsv"
done
test "$(wc -l < base/files.txt)" -eq 1594
cmp base/files.txt head/files.txt
