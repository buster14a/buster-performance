#!/bin/bash
# chain5.sh: the base commit unpatched (compiler-pristine), then benchmark-debug's default shape by it and by
# compiler-main (the base with bench.patch), to show the benchmark's new options leave its default as it was.
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE=DWARF-line-rows EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
{
    rm -rf tree-pristine
    git clone -q --shared ../3449-claude-fable/base tree-pristine && git -C tree-pristine checkout -q --detach "$(cat base.commit)" || exit 1
    (cd tree-pristine && $L timeout -k 5 1500 ./build.sh --config Release) || exit 1
    cp tree-pristine/build/compiler compiler-pristine && sha256sum compiler-pristine > compiler-pristine.sha256
} > mk-pristine.log 2>&1 || { echo "failure" > chain5.status; exit 1; }
$L ./gate0.sh g0 5 pristine main
echo done > chain5.status
