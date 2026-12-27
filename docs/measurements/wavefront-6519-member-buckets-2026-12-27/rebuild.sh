#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a clean buster checkout at pin, the pinned toolchain and a disposable RUN.
set -euo pipefail
export ROOT=${ROOT:?absolute buster path} RUN=${RUN:?absolute scratch path}
export REC=$(cd "$(dirname "$0")" && pwd)
export LAB=$REC/../wavefront-4961-strict-10x-2026-12-26
test "$(git -C "$ROOT" rev-parse HEAD)" = "$(cat "$REC/pin")"
mkdir -p "$RUN"/{bin,pads,asm,data,src,temp,tests,raw}
export TMPDIR="$RUN"/temp
cd "$RUN"
case $1 in
    prepare)
        cp "$REC/pin" pin
        (cd "$ROOT"; BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags) >zen5
        for arm in od of cd cf; do
            mkdir -p "src/$arm"
            (cd "$ROOT"; cp --parents src/buster/compiler/{c_wavefront.c,c_wavefront_base.h,c_wavefront_lower.c} tools/wavefront/wf_cc.c "$RUN/src/$arm/")
            if [[ $arm != od ]]; then patch --fuzz=0 -p1 -d "src/$arm" <"$REC/$arm.diff"; fi
            cp -r "src/$arm" "src/i$arm"
            patch --fuzz=0 -p1 -d "src/i$arm" <"$LAB/patches/strict.diff"
        done
        ;;
    tools)
        wf=$ROOT/tools/wavefront
        clang -O2 "$ROOT/tools/ci/fetch-pinned.c" -o bin/fetch-pinned
        clang -O2 "$wf/wf_gates.c" -o bin/wf_gates
        clang -O2 "$wf/wf_bench.c" -o bin/wf_bench -lm
        clang -O2 -Wall -Wextra -Werror -Wno-unused-function "$LAB/lab/align.c" -lm -o bin/align
        clang -O2 -I"$wf" "$LAB/lab/sample.c" -lm -o bin/sample
        for name in quad dense; do
            option=()
            if [[ $name = dense ]]; then option=(-DBUSTER_DENSE); fi
            clang -O2 -Wall -Wextra -Werror -I"$LAB/lab" -I"$wf" "${option[@]}" "$REC/quad.c" -lm -o "bin/$name"
        done
        sha256sum bin/{wf_gates,wf_bench,align,sample,quad,dense}
        ;;
    inputs)
        (cd "$ROOT"; "$RUN/bin/fetch-pinned" wavefront "$RUN/wavefront-inputs")
        mkdir -p wavefront-inputs/raddebugger/build
        git -C "$ROOT" archive HEAD src tools/wavefront tests/wavefront >fixtures.tar
        ;;
    drivers)
        for arm in od of cd cf iod iof icd icf; do
            printf "$arm %s\n" 0 528 1584 3232 | xargs -P2 -n2 bash "$REC/build-one.sh"
        done
        cat data/*.shifts >data/shifts.tsv
        ;;
    census)
        for arm in od of cd cf; do bash "$REC/count.sh" "$arm"; done
        bash "$REC/tokens.sh"
        ;;
    check)
        bash "$REC/check-members.sh" >tests/members.log
        bash "$REC/include.sh" >tests/include.log
        bash "$REC/io.sh" >tests/io.tsv
        ;;
    inspect)
        mapfile -d '' -t zen <zen5
        for arm in od of cd cf; do
            clang "${zen[@]}" -Wno-undefined-internal -Isrc/"$arm"/src -I"$ROOT/src" "$REC/sizes.c" -o bin/sizes
            echo "$arm"
            bin/sizes
            nm -S "pads/$arm-0" | grep -E ' (eng|unit_image)$'
            objdump -d --no-show-raw-insn --disassemble=wf_member_lookup_l2 "pads/$arm-0"
        done >data/lookup.log
        ;;
    *) exit 2 ;;
esac
