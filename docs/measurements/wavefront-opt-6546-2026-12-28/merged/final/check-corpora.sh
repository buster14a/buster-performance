#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Verify the merge, final implementation and early-projection control.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path
unset CORPUS QUIET
if [[ $# != 3 ]]; then
    echo "usage: bash ${0##*/} REPLAY_DIRECTORY INPUT_ROOT NEW_DIRECTORY" >&2
    exit 2
fi
w=$(realpath -e -- "$1")
inputs=$(realpath -e -- "$2")
l=$(cd "$(dirname "$0")" && pwd -P)
k=$(dirname "$l")
r=$(dirname "$k")
mkdir -- "$3"
cd -- "$3"
out=$PWD
case "$(cat "$w/refs")" in
    "86a243a033ab9f80aabc2591283a4cf428e7ec7b refs/heads/codex/6546-resolved-types") ;;
    "e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41 refs/heads/codex/6546-frontend") l="$r/frontend" ;;
    *) echo "Unexpected prototype revision" >&2; exit 2 ;;
esac
cmp "$w/parent/buster-cc" "$w/resolved/buster-cc"
sys=($(pkg-config --cflags freetype2) -isystem "$(clang -print-resource-dir)/include"
     -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include)
build=(-std=gnu17 -O2 -Wall -Wextra -Werror -I"$w/resolved/src")

mapfile -d '' -t host < "$w/host.args"
flags=(-std=c17 -O0 -fno-strict-aliasing -fsigned-char -ffp-contract=off
       -Wall -Wextra -Werror -Wno-unused-function -Isrc -Isrc/tests/compiler/opt)
for level in 0 1 2 3; do
    # Use the project's corpus loader. Change only the level and the optional early switch.
    sed "s/\"-O2\"/\"-O$level\"/g" "$r/compare.c" > "obj$level.c"
    if [[ $level == 0 ]]; then
        sed -i '/args\[n++\] = "--wf-opt";/d; s/buster-opt/buster-cc/g' obj0.c
        ! grep -Eq 'wf-opt|buster-opt' obj0.c
    else
        sed '/args\[n++\] = "--wf-opt";/a\        args[n++] = "--opt-eager-decls";' \
            "obj$level.c" > "early$level.c"
        grep -q -- '--opt-eager-decls' "early$level.c"
        clang "${build[@]}" "early$level.c" -o "early$level"
    fi
    clang "${build[@]}" "obj$level.c" -o "obj$level"
done
for arm in parent resolved early; do
    source=$arm
    opts=()
    if [[ $arm == early ]]; then
        source=resolved
        opts=(--opt-eager-decls)
    fi
    for level in 1 2; do
        d="$out/$arm-ir-O$level"
        mkdir "$d"
        if [[ $level == 2 ]]; then
            bin=b1
            if [[ $arm == early ]]; then bin=eager; fi
            ln -s "$w/$source/$bin" "$d/wf_opt_b1_test"
        else
            (
                cd "$w/$source"
                file=src/tests/compiler/opt/b1.c
                if [[ $arm == early ]]; then
                    sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O1; cfg.eager_decls = true;/' \
                        "$file" > "$d/b1.c"
                    grep -Fq 'cfg.eager_decls = true;' "$d/b1.c"
                    file="$d/b1.c"
                fi
                clang "${host[@]}" "${flags[@]}" "$file" -lm -o "$d/wf_opt_b1_test"
            )
        fi
        ./obj2 "$inputs" "$d" "$d/main" ir "${sys[@]}" > "$d/inputs" 2> "$d/build.log"
        (cd "$d/main" && sha256sum *.ir | cmp - "$k/hashes/b1-O$level.sha256")
        (cd "$w/resolved" && bash "$k/fixtures.sh" "$inputs" "$d/wf_opt_b1_test" "$d/extra" ir "$level")
        cmp "$d/extra/manifest" "$k/hashes/extra-$source-O$level.sha256"
        cmp "$d/extra/rejected" "$k/ir/rejected-O$level.txt"
        echo "PASS $arm O$level, 1,594 pinned and 270 supplemental raw IR hashes, three expected exclusions"
    done
    for level in 0 1 2 3; do
        if [[ $arm == early && $level == 0 ]]; then continue; fi
        d="$out/$arm-obj-O$level"
        mkdir "$d"
        bin=buster-opt
        runner=obj$level
        ref=obj-main-O$level
        extra=corrected-extra-O$level
        if [[ $arm == early ]]; then runner=early$level; fi
        if [[ $arm == parent ]]; then extra=obj-extra-O$level; fi
        if [[ $level == 0 ]]; then bin=buster-cc; fi
        if [[ $level == 2 ]]; then ref=objects; fi
        QUIET=1 "./$runner" "$inputs" "$w/$source" "$d/main" obj "${sys[@]}" > "$d/inputs" 2> "$d/build.log"
        (cd "$d/main" && sha256sum *.o | cmp - "$k/hashes/$ref.sha256")
        (cd "$w/resolved" && bash "$k/fixtures.sh" "$inputs" "$w/$source/$bin" "$d/extra" obj "$level" "${opts[@]}")
        cmp "$d/extra/manifest" "$k/hashes/$extra.sha256"
        [[ ! -s $d/extra/rejected ]]
        echo "PASS $arm O$level, 1,594 pinned and 273 supplemental object hashes"
    done
done
echo "PASS 11,184 raw IR hashes, 20,537 object hashes"
