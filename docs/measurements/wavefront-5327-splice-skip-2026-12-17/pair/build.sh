#!/usr/bin/env bash
# Builds main (972214c8) and head arms: buster-wf-cc at wf_pad 0/1040/2112, buster-wf, and wf_bench (from head).
set -eu
D=$HOME/buster-fast-bench/5327-claude/perf
CL=$(ls -d ~/.cache/buster/benchpress-clang/*/bin/clang | head -1)
mkdir -p $D/base $D/head
for v in base head; do
    repo=$HOME/buster-fast-bench/5327-claude/buster; [ $v = base ] && repo=$HOME/buster-fast-bench/5327-claude/base
    git -C $repo log -1 --format="$v %H" >> $D/commits.txt
    $CL -O3 -march=znver5 -fno-strict-aliasing -I$repo/src -c $repo/tools/wavefront/wf_cc.c -o $D/$v/wf_cc.o
    for p in 0 1040 2112; do
        $CL -O2 -c -DWF_PAD_BYTES=$p $repo/tools/wavefront/wf_pad.c -o $D/$v/pad$p.o
        $CL -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $D/$v/pad$p.o $D/$v/wf_cc.o -o $D/$v/buster-wf-cc-p$p
        nm $D/$v/buster-wf-cc-p$p | grep -E " (wf_warp_inactive_if|wf_lex_tile_core|wf_skip_hash_after_splice_cold)$" > $D/$v/nm-p$p.txt || true
    done
    $CL -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -I$repo/src $repo/tools/wavefront/wf_driver.c -o $D/$v/buster-wf -lm
done
$CL -O2 -Wall -Wextra -Werror $HOME/buster-fast-bench/5327-claude/buster/tools/wavefront/wf_bench.c -o $D/wf_bench
sha256sum $D/*/buster-wf* $D/wf_bench > $D/sha256.txt
echo BUILT
