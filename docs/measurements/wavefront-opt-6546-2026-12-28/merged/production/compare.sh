#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# This diagnostic uses four independent compiler processes, one per arm.
# It checks raw bytes and emitted objects. It measures no performance.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
if [[ $# != 3 ]]; then
    echo "usage: bash compare.sh SNAPSHOTS INPUT_ROOT NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
inputs=$(realpath -e -- "$2")
out=$(realpath -m -- "$3")
q=$(cd "$(dirname "$0")" && pwd -P)
k=$(dirname "$q")
r=$(dirname "$k")
mkdir -- "$out"
cd "$out"
(cd "$w/resolved" && BUSTER_HOST_ARCH=vector ./build.sh print-host-flags) > host.args
mapfile -d '' -t host < host.args
[[ ${#host[@]} -gt 3 ]]
flags=(-O0 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Isrc)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
sed -f "$q/live.sed" "$r/compare.c" > live.c
sed -f "$q/live-extra.sed" "$k/fixtures.sh" > extra.sh
grep -Fq 'printf("U %s-%04u\n"' live.c
grep -Fq "printf 'U %s-%s" extra.sh
grep -Fq '2> "$base.log"' extra.sh
grep -Fq 'actions, 2, log' live.c
[[ $(grep -c 'adddup2' live.c) == 0 ]]
sed '/args\[n++\] = "--wf-opt";/a\        args[n++] = "--opt-eager-decls";' live.c > two.c
grep -Fq 'opt-eager-decls' two.c
for tool in live two; do
    clang -std=gnu17 -O2 -Wall -Wextra -Werror -I"$w/resolved/src" "$tool.c" -o "$tool"
done
clang -std=c17 -O2 -Wall -Wextra -Werror "$q/live-compare.c" -o checker

for a in parent corrected resolved; do
    (
        mkdir "$a"
        cd "$a"
        cp -aL "$w/$a/src" src
        file=src/buster/compiler/opt/codegen.c
        sed -i "/const bool built = .*cg->mod.func_count == funcs + 1u;/r $q/current.inc" "$file"
        [[ $(grep -c 'static uint8_t snapshot' "$file") == 1 ]]
        clang "${host[@]}" "${flags[@]}" -fno-pie src/buster/app/opt.c -o buster-opt "${link[@]}"
    )
done

cd "$w/resolved"
for group in extra main; do
    dir=$out/$group
    mkdir "$dir"
    mkfifo "$dir"/{parent,corrected,resolved,early}.pipe
    pids=()
    pipes=()
    for a in parent corrected resolved early; do
        pipes+=("$dir/$a.pipe")
        (
            opts=()
            driver=$a
            reader=live
            if [[ $a == early ]]; then
                opts=(--opt-eager-decls)
                driver=resolved
                reader=two
            fi
            if [[ $group == main ]]; then
                QUIET=1 "$out/$reader" "$inputs" "$out/$driver" "$dir/$a" obj "${sys[@]}"
            else
                bash "$out/extra.sh" "$inputs" "$out/$driver/buster-opt" "$dir/$a" obj 2 "${opts[@]}"
                [[ ! -s $dir/$a/rejected ]]
            fi
        ) > "$dir/$a.pipe" 2>"$dir/$a.log" &
        pids+=("$!")
    done
    code=0
    "$out/checker" "$group" "${pipes[@]}" > "$dir/bytes.tsv" 2> "$dir/changed" || code=$?
    for pid in "${pids[@]}"; do wait "$pid" || code=$?; done
    if [[ $code != 0 ]]; then
        tail -n 6 "$dir/changed" "$dir"/*.log >&2
        exit 1
    fi
    cmp "$dir/bytes.tsv" "$q/current-$group.tsv"
    if [[ $group == main ]]; then
        [[ ! -s $dir/changed ]]
    else
        tail -n +2 "$q/current-different.tsv" | cmp - "$dir/changed"
    fi
    for a in parent corrected resolved early; do
        ref=objects
        n=1594
        if [[ $group == extra ]]; then
            ref=corrected-extra-O2
            n=273
            if [[ $a == parent ]]; then ref=obj-extra-O2; fi
        fi
        (
            cd "$dir/$a"
            sha256sum --quiet -c "$k/hashes/$ref.sha256"
            [[ $(find . -name '*.o' | wc -l) == "$n" ]]
        )
        echo "PASS $group $a $n objects"
    done
    awk 'NR>1{b+=$2;r+=$3;bytes+=$4}END{printf "Checked %d live bodies, %d refusals, %.0f bytes per arm\n",b,r,bytes}' "$dir/bytes.tsv"
done
