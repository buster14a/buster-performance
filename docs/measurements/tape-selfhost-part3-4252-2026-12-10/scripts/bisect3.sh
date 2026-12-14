#!/bin/bash
# bisect3.sh: zen5 Release compilers (zen5-build.sh) of each step from #4665's head through part 2, part 3's commits and
# its merges of main, in build/wt-head, to binp2/bis-<hash>, for G2's attribution of head's +123K on sqlite3.c (#4252).
set -u
L=/home/user/buster/build/selfhost-4252
W=/home/user/buster/build/wt-head
for c in fbeb60f5b 10794993f 8441f772f 712c14977 dda6a7d07 5d0dcfb0e 8edbf4f04 f4c1218cc 37f8f988c 3fee1727b a4b13d53f d85524c4d 629243914; do
    [ -x "$L/binp2/bis-$c" ] && continue
    git -C "$W" checkout -q --detach "$c" || exit 1
    "$L/zen5-build.sh" "$W" > "$L/bis-$c.log" 2>&1; st=$?
    echo "$c zen5 build=$st $(date -u +%T)"
    [ $st = 0 ] && cp --reflink=never "$W/build/compiler" "$L/binp2/bis-$c"
done
echo bisect done
