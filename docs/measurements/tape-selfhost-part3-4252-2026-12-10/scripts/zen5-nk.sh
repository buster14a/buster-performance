#!/bin/bash
# zen5-nk.sh: zen5-bundle Release builds of part 3's head cc56cdaae (head3, in wt-head) and of the kinds record's
# removal on it, c3892e75a (nk, in wt-trial4645), for G2 beside AB on the 9700X.
set -u
L=/home/user/buster/build/selfhost-4252
git -C /home/user/buster/build/wt-head checkout -q --detach cc56cdaae || exit 1
"$L/zen5-build.sh" /home/user/buster/build/wt-head > "$L/zen5-head3.log" 2>&1; echo "head3 build=$? $(date -u +%T)"
cp --reflink=never /home/user/buster/build/wt-head/build/compiler "$L/binp2/zen5-head3"
git -C /home/user/buster/build/wt-trial4645 checkout -q -- src && git -C /home/user/buster/build/wt-trial4645 checkout -q --detach c3892e75a || exit 1
"$L/zen5-build.sh" /home/user/buster/build/wt-trial4645 > "$L/zen5-nk.log" 2>&1; echo "nk build=$? $(date -u +%T)"
cp --reflink=never /home/user/buster/build/wt-trial4645/build/compiler "$L/binp2/zen5-nk"
sha256sum "$L/binp2/zen5-head3" "$L/binp2/zen5-nk"
echo zen5-nk done
