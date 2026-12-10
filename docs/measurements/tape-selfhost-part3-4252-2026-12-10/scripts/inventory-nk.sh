#!/bin/bash
# inventory-nk.sh: after final-nk.sh, the whole inventory (inventory3.sh) on the PR's tree c3892e75a with its Develop
# build, then the failures named beside inventory3.out's (2b971a0e8) and failed13-main.out's (main's Develop build).
set -u
L=/home/user/buster/build/selfhost-4252
P=/home/user/buster/build/p3-wt
until grep -q "final-nk done" "$L/final-nk.out"; do sleep 30; done
[ "$(git -C "$P" rev-parse HEAD)" = "$(git -C "$P" rev-parse c3892e75a)" ] || { echo "p3-wt is not at c3892e75a"; exit 1; }
"$L/inventory3.sh" "$P/build/compiler" "$L/inventory-nk.out"
grep -E '^parallel: [0-9]+ commands in' "$L/inventory-nk.out" | head -1
for f in inventory-nk.out inventory3.out failed13-main.out; do grep -E '^== .*: failed' "$L/$f" | sed 's/: failed.*//' | sort -u > "$L/$f.failed"; done
echo "failed here, not on main's build:"; comm -23 "$L/inventory-nk.out.failed" "$L/failed13-main.out.failed"
echo "inventory-nk done $(date -u +%T)"
