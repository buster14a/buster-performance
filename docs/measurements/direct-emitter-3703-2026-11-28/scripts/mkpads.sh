#!/bin/bash
# mkpads.sh NAME TREE [PADS...]: the harness (mk-harness.sh's flags) around TREE's c_direct.c at several code
# placements, each with a function of PAD nops ahead of FastArena in c_direct_lex.c (0: none), built in parallel; to
# bin/direct-NAME-pPAD. The placements of the same code: the generator's stage moves with placement alone.
set -euo pipefail
W=$HOME/buster-fast-bench/3703-claude-emit
name=$1; tree=$2; shift 2
pads=("$@"); [ ${#pads[@]} -eq 0 ] && pads=(0 48 528 1584 2560 4128 6000)
PATH="$(bash "$W/base/tools/ci/session-toolchain.sh" stage):$PATH"
flags=(-Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -g -static ${EXTRA_FLAGS:-})
mkdir -p "$W/bin"
for pad in "${pads[@]}"; do
  (
    work=$(mktemp -d "$W/pad.XXXXXX")
    mkdir -p "$work/src"; cp -r "$tree/src/buster" "$work/src/"
    if [ "$pad" != 0 ]; then
      nops=$(printf 'nop\\n%.0s' $(seq "$pad"))
      python3 - "$work/src/buster/compiler/c_direct_lex.c" "$nops" <<'PY'
import sys
p, nops = sys.argv[1], sys.argv[2]
s = open(p).read()
anchor = 'typedef struct FastArena FastArena;'
assert s.count(anchor) == 1
s = s.replace(anchor, 'static __attribute__((used, noinline)) void fast_layout_pad(void) { __asm__ volatile("' + nops + '"); }\n' + anchor)
open(p, 'w').write(s)
PY
    fi
    cd "$work"
    clang -march=native "${flags[@]}" src/buster/compiler/c_direct.c "$W/direct_main.c" -o "$W/bin/direct-$name-p$pad"
    rm -rf "$work"
  ) &
done
wait
ls "$W/bin" | grep -c "direct-$name-p"
