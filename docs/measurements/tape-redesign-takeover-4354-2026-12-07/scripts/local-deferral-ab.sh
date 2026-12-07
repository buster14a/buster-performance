#!/bin/sh
for u in metagen/metagen_main.c raddbg/raddbg_main.c IMM; do
  for c in defer nodefer; do
    if [ $u = IMM ]; then src=/tmp/claude-1000/s/613136560171/scratchpad/imm.c; args="-march=znver5"; else src=/home/david/dev/ai/antigravity/buster/build/raddebugger/src/$u; args="-O0 -DBUILD_DEBUG=1 -mcx16 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -w -I/home/david/dev/ai/antigravity/buster/build/raddebugger/src/ -I/home/david/dev/ai/antigravity/buster/build/raddebugger/local/ -I/usr/include/freetype2 -I/usr/include/libpng16 -DWITH_GZFILEOP"; fi
    best=999999
    for i in 1 2 3 4 5 6 7; do
      t0=$(date +%s%N); /tmp/claude-1000/s/613136560171/scratchpad/compiler.$c --tape -c $args $src -o /tmp/claude-1000/s/613136560171/scratchpad/ab.$c.o 2>/dev/null; t1=$(date +%s%N)
      d=$(( (t1-t0)/1000 )); [ $d -lt $best ] && best=$d
    done
    cm=$(readelf -p .comment /tmp/claude-1000/s/613136560171/scratchpad/ab.$c.o 2>/dev/null | grep -o -E 'buster[^ ]*' | head -1)
    echo "$u $c min_us=$best ($cm)"
  done
done
