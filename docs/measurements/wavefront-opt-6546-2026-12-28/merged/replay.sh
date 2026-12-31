#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Standalone generated controls on Linux x86-64. The source checkout stays read-only.
set -euo pipefail
export LC_ALL=C BUSTER_TOOLCHAIN=path GIT_NO_LAZY_FETCH=1 GIT_NO_REPLACE_OBJECTS=1
if [[ $# != 3 ]]; then
    echo "usage: bash replay.sh LOCAL_GIT_REPOSITORY BUNDLE_OR_REVISION_OR_DASH NEW_DIRECTORY" >&2
    exit 2
fi
repo=$(realpath -e -- "$1")
bundle=$2
case "$bundle" in
    -|e1ac7d45c) digest=e1ac7d45c; bundle=- ;;
    86a243a03|891dbdcff) digest="$bundle"; bundle=- ;;
    *) bundle=$(realpath -e -- "$bundle")
       digest=$(sha256sum < "$bundle" | cut -c1-64) ;;
esac
out=$(realpath -m -- "$3")
k=$(cd "$(dirname "$0")" && pwd -P)
r=$(dirname "$k")
base=96f196fa2bb077c881eb0ba32e10f01ab003cb7b
fix=7b0e123883958ed2dd1e2eb7403808d299f5e9b1
case "$digest" in
    e1ac7d45c|23680a0c16f5baf22ebfe5cc5aac8795147c019d9944e2f2ac5bb13e4ec9970a)
        head=e1ac7d45ca1ba73c56f0ffa3cfbf064d7848eb41
        manifest="$r/frontend/revisions.txt"
        branch=6546-frontend
        depth=4 ;;
    86a243a03|82b0404b7b23220e0546a659d7a99a2b5882d415bd2fac9e4c2fd121a611e797)
        head=86a243a033ab9f80aabc2591283a4cf428e7ec7b
        manifest="$k/final/revisions.txt"
        branch=6546-resolved-types
        depth=3 ;;
    891dbdcff|a946082cb0cbabae363728d3c462b44a894f8650f316e95589e4ea7f933c9e0c)
        head=891dbdcff8b01eed7dbf311490a4ed52db307710
        manifest="$k/revisions.txt"
        branch=6546-resolved-merged
        depth=2 ;;
    *) echo "wrong bundle" >&2; exit 2 ;;
esac
# Put the local objects and all compilation products in a new directory.
mkdir -- "$out"
cd "$out"
mkdir tmp
export TMPDIR="$out/tmp"
git init -q --bare objects.git
git_dir="$out/objects.git"
local_git() { git -c protocol.allow=never --git-dir="$git_dir" "$@"; }
alternates=$(git -C "$repo" rev-parse --path-format=absolute --git-path objects)
printf '%s\n' "$alternates" > "$git_dir/objects/info/alternates"
printf '%s\n' "$base" > "$git_dir/shallow"
local_git cat-file -e "$base^{commit}"
if [[ $bundle == - ]]; then
    # The published prototype branch already contains the four commits.
    local_git cat-file -e "$head^{commit}"
    printf '%s refs/heads/codex/%s\n' "$(local_git rev-parse "$head^{commit}")" "$branch" > refs
    printf 'Using local Git objects at %s\n' "$head"
else
    local_git bundle verify "$bundle" > verify.log 2>&1
    local_git bundle unbundle "$bundle" > refs
    grep -Fx "$head refs/heads/codex/$branch" refs
fi
while read -r revision tree; do
    [[ $(local_git rev-parse "$revision^{tree}") == "$tree" ]]
done < "$manifest"
[[ $(local_git rev-parse "$head~$depth") == "$base" ]]
for a in parent corrected resolved; do
    rev="$base"
    if [[ $a == corrected ]]; then rev="$fix"; fi
    if [[ $a == resolved ]]; then rev="$head"; fi
    mkdir "$a"
    local_git archive "$rev" src build.sh cmake CMakeLists.txt | tar -C "$a" -xf -
done
clang --version > clang-version.txt
head -n 1 clang-version.txt
(cd resolved && BUSTER_HOST_ARCH=vector ./build.sh print-host-flags) > host.args
mapfile -d '' -t host < host.args
[[ ${#host[@]} -gt 3 ]]
flags=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Isrc)
link=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
tests=(-std=c17 -Wno-unused-function -O0 -Isrc/tests/compiler/opt)
for source in "$r/blocks.c" "$r/headers.c" "$k/instrument.c" "$k/summarize.c"; do
    exe=${source##*/}
    clang -std=gnu17 -O2 -Wall -Wextra -Werror "$source" -o "${exe%.c}"
done
mkdir cases
(
    cd resolved
    clang "${host[@]}" "${flags[@]}" "${tests[@]}" "$k/type-paths.c" -o ../type-paths -lm
)
./type-paths > paths.tsv
cmp paths.tsv "$k/checks/type-paths.tsv"
./type-paths --source > cases.c
sha256sum --quiet -c "$k/checks/type-paths.sha256"
echo "PASS 36,864 checks across six sites, three orders and two tile sizes"
(
    cd cases
    ../headers
    clang -std=c17 -fsyntax-only -Werror ./*.c
    for f in *.c; do printf '%s\t%s\n' "${f%.c}" "$f"; done > sources
    [[ $(wc -l < sources) == 35 ]]
)
for a in parent resolved; do
    (
        cd "$a"
        echo "Building $a"
        clang "${host[@]}" "${flags[@]}" -fno-pie src/buster/app/cc.c -o buster-cc "${link[@]}"
        clang "${host[@]}" "${flags[@]}" -fno-pie -S src/buster/app/opt.c -o opt.s
        clang -fno-pie -c opt.s -o opt.o
        clang -fno-pie opt.o -o buster-opt "${link[@]}"
        mkdir counted read
        ../blocks < opt.s > counted.s
        clang -fno-pie counted.s -o counted/buster-opt "${link[@]}"
        cp -a src read/
        file=src/buster/compiler/opt/capture.c
        ../instrument < "$file" > "read/$file" 2> instrumentation.txt
        (cd read && clang "${host[@]}" "${flags[@]}" -O0 -fno-pie src/buster/app/opt.c -o buster-opt "${link[@]}")
        sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O2;/' src/tests/compiler/opt/b1.c > b1.c
        grep -Fq 'cfg.opt_level = WF_OPT_O2;' b1.c
        clang "${host[@]}" "${flags[@]}" "${tests[@]}" b1.c -o b1 -lm
        if [[ $a == resolved ]]; then
            sed 's/cfg.opt_level = WF_OPT_O2;/cfg.opt_level = WF_OPT_O2; cfg.eager_decls = true;/' b1.c > eager.c
            clang "${host[@]}" "${flags[@]}" "${tests[@]}" eager.c -o eager -lm
        fi
    )
done
cmp parent/buster-cc resolved/buster-cc
sha256sum {parent,resolved}/{buster-cc,buster-opt} > local.sha256
echo "PASS plain compiler bit-identical"
cd cases
mkdir early
for a in parent resolved; do
    mkdir "$a" "$a-vis" "$a-ins"
    # Use the same executable, source and fresh object paths in both arms.
    cp "../$a/counted/buster-opt" buster-opt
    while read -r key file; do
        "../$a/buster-opt" -O2 -w --opt-report -c "$file" -o "$a/$key.o" 2>"$a/$key.log"
        "../$a/read/buster-opt" -O2 -w --opt-report --opt-capture-stats -c "$file" \
            -o "$a-vis/$key.o" 2>"$a-vis/$key.o.log"
        ./buster-opt -O2 -w -c "$file" -o output.o 2>"$a-ins/$key.o.log"
        mv output.o "$a-ins/$key.o"
        "../$a/b1" --file "$file" --dump-bin "$a/$key.ir" > "$a/$key.ir.log" 2>&1
        cmp "$a-vis/$key.o" "$a/$key.o"
        cmp "$a-ins/$key.o" "$a/$key.o"
        if [[ $a == resolved ]]; then
            ../resolved/buster-opt --opt-eager-decls -O2 -w --opt-verify -c "$file" \
                -o "early/$key.o" 2>"early/$key.log"
            ../resolved/eager --file "$file" --dump-bin "early/$key.ir" > "early/$key.ir.log" 2>&1
            for ext in ir o; do
                cmp "parent/$key.$ext" "$a/$key.$ext"
                cmp "early/$key.$ext" "$a/$key.$ext"
            done
        fi
    done < sources
    (cd "$a" && sha256sum --quiet -c "$k/hashes/headers.sha256")
    echo "PASS $a 35 raw IR files and 35 objects"
done
../summarize sources parent-vis parent-ins - resolved-vis resolved-ins - /dev/null > ../header-counts.tsv
# Exclude only the instruction estimate, which can vary with paths and the host compiler.
cut -f1,2,4- ../header-counts.tsv > ../visits.tsv
cut -f1,2,4- "$k/header-counts.tsv" | cmp - ../visits.tsv
echo "PASS early projection and demand agree, all recorded declaration and capture counts reproduced"
awk '$2=="base"{b=$3} $2=="head" && $1 ~ /-4096$/{printf "%-25s %+8.3f%% estimated driver instructions\n", $1,100*($3/b-1)}' ../header-counts.tsv
if [[ $depth -ge 3 ]]; then
    bash "$k/final/check-alias.sh" "$out" "$out/alias"
fi
if [[ $depth == 4 ]]; then
    # Use the preceding B1 reader as the negative control for multiple layers.
    mkdir "$out/single"
    (
        cd "$out/single"
        local_git archive "$head^" src | tar -xf -
        sed 's/cfg.opt_level = WF_OPT_O1;/cfg.opt_level = WF_OPT_O2;/' src/tests/compiler/opt/b1.c > b1.c
        clang "${host[@]}" "${flags[@]}" "${tests[@]}" b1.c -o b1 -lm
    )
    bash "$r/frontend/check-layers.sh" "$out" "$out/layers"
fi
printf 'Results in %s\n' "$out"
