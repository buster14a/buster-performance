#!/bin/bash
# variant.sh NAME HEADER-TEXT: the znver5 Release link of the working tree with c_tape_study.h holding HEADER-TEXT,
# kept as links/NAME.link. The tape unit's two objects are all that rebuilds; the build's last step (baking, which
# needs a Zen 5) fails here by design, so the link's own step is what is checked.
set -euo pipefail
name=$1
cd /home/user/buster
printf '%b' "$2" > src/buster/compiler/c_tape_study.h
log=/tmp/claude-0/s/028635369312/scratchpad/next/links/build-$name.log
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release > $log 2>&1 || true
if grep -q "error:" $log; then grep -n "error:" $log | head -5; exit 1; fi
grep -q "Linking C executable Release/compiler.link" $log
cp build/cmake/znver5-g0/Release/compiler.link /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.link
nm -S /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.link | grep -i " t " | grep -E " (tape_|front_|c_tape)" | python3 -c "
import sys
t=0;n=0
for l in sys.stdin:
    a=l.split(); t+=int(a[1],16); n+=1
print('$name', 'tape unit text bytes', t, 'functions', n, 'sha', '$(sha256sum /tmp/claude-0/s/028635369312/scratchpad/next/links/$name.link | cut -c1-16)')"
