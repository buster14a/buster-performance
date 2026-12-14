#!/bin/bash
# var3.sh: zen5 builds (zen5-build.sh) of head 2b971a0e8 and its G2 variants (var3.py) in build/wt-head, to binp2/var-<name>.
set -u
L=/home/user/buster/build/selfhost-4252
W=/home/user/buster/build/wt-head
git -C "$W" checkout -q --detach 2b971a0e8 || exit 1
for v in head A B AB R P L RPL; do
    git -C "$W" checkout -q -- src || exit 1
    [ "$v" != head ] && { python3 "$L/var3.py" "$W" "$v" || exit 1; }
    git -C "$W" diff --stat | tail -1
    "$L/zen5-build.sh" "$W" > "$L/var-$v.log" 2>&1; st=$?
    echo "$v zen5 build=$st $(date -u +%T)"
    [ $st = 0 ] && cp --reflink=never "$W/build/compiler" "$L/binp2/var-$v"
done
git -C "$W" checkout -q -- src
echo variants done
