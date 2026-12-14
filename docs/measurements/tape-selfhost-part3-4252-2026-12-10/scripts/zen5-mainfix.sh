#!/bin/bash
# zen5-mainfix.sh: after zen5-nk.sh, zen5-bundle Release builds of main 10c7d0acd (in wt-main) and of the #4748 fix on
# it, af6d10b80 (in main-wt), for the final G2 beside the parts 2+3 head (zen5-nk).
set -u
L=/home/user/buster/build/selfhost-4252
until grep -q "zen5-nk done" "$L/zen5-nk.out"; do sleep 20; done
git -C /home/user/buster/build/wt-main checkout -q --detach 10c7d0acd || exit 1
"$L/zen5-build.sh" /home/user/buster/build/wt-main > "$L/zen5-main10c7.log" 2>&1; echo "main build=$? $(date -u +%T)"
cp --reflink=never /home/user/buster/build/wt-main/build/compiler "$L/binp2/zen5-main10c7"
"$L/zen5-build.sh" /home/user/buster/build/main-wt > "$L/zen5-fixaf6d.log" 2>&1; echo "fix build=$? $(date -u +%T)"
cp --reflink=never /home/user/buster/build/main-wt/build/compiler "$L/binp2/zen5-fixaf6d"
sha256sum "$L/binp2/zen5-main10c7" "$L/binp2/zen5-fixaf6d"
echo zen5-mainfix done
