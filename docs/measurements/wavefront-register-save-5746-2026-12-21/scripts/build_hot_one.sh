#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5746-opencode-deepseek-max"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
arm="$1"; pad="$2"
case "$arm" in
  today) src=common; ipra=() ;;
  ipra)  src=common; ipra=(-mllvm -enable-ipra) ;;
  *)     src="$arm"; ipra=(-mllvm -enable-ipra) ;;
esac
mkdir -p "$ROOT/bin2"
cd "$ROOT/arms/$src"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_HOT_PAD_BYTES="$pad" "${ipra[@]}" -Isrc -S tools/wavefront/wf_cc.c -o "$ROOT/work/$arm-p$pad.s"
if [ "$arm" = today ] && [ "$pad" = 0 ]; then cp "$ROOT/work/$arm-p$pad.s" "$ROOT/work/base-p0.s"; fi
python3 "$ROOT/reorder.py" "$ROOT/work/base-p0.s" "$ROOT/work/$arm-p$pad.s" "$ROOT/work/$arm-p$pad.ord.s"
"$CLANG" -c "$ROOT/work/$arm-p$pad.ord.s" -o "$ROOT/work/$arm-p$pad.o"
"$CLANG" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$ROOT/work/$arm-p$pad.o" -o "$ROOT/bin2/buster-wf-cc-$arm-p$pad"
echo "BUILT-HOT $arm p$pad"
