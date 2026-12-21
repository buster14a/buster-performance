#!/usr/bin/env bash
# One hold per step: the corpora, the wavefront driver and buster-ld at main, the tape compiler before buster#5156.
set -uo pipefail
B=$HOME/buster-fast-bench/5702-claude
X=$HOME/buster-fast-bench/exclusive.sh
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
export EXCLUSIVE_OWNER=claude-5702 EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5702
step() { title=$1; shift; echo "== $title $(date -u +%T)"; EXCLUSIVE_TITLE="$title (buster#5702)" "$X" "$@"; echo "== $title exit $? $(date -u +%T)"; }
if [ ! -d "$B/inputs" ]; then
    step "Stage the wavefront corpora" timeout -k 5 300 bash -c "cd '$B/main' && BUSTER_CI_CACHE=\$HOME/.cache/buster/ci BUSTER_WAVEFRONT_CORPUS_SOURCE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658 PATH=\$(dirname '$CLANG'):\$PATH bash tools/ci/fetch-wavefront.sh '$B/inputs'"
fi
step "Build buster-wf-cc and buster-ld at main" timeout -k 5 300 bash -c "cd '$B/main' && '$CLANG' -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o '$B/bin/buster-wf-cc' && '$CLANG' -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector -Wall -Werror -Isrc src/buster/compiler/buster_ld.c -o '$B/bin/buster-ld' -lm -ldl"
step "Build the tape compiler (main before buster#5156)" timeout -k 5 900 bash -c "cd '$B/tape' && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release && cp -f build/compiler '$B/bin/compiler-tape'"
ls -l "$B/bin"; sha256sum "$B"/bin/*
echo SETUP_DONE
