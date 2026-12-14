#!/bin/bash
# measure.sh NAME [st|lua|both]: copy the tagged tree's compiler, build the programs, callgrind them, check outputs.
set -euo pipefail
name=$1; which=${2:-both}
d=/root/m/$name; mkdir -p "$d"
cp /root/wt-meas/build/compiler "$d/compiler"
/root/tools/build-progs.sh "$d/compiler" "$d" "$which"
/root/tools/run-progs.sh "$d" "$which"
if [[ $which != lua ]]; then grep -q 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$d/cap-speedtest1/hash.txt" && echo "speedtest1 hash ok" || echo "SPEEDTEST1 HASH MISMATCH"; fi
if [[ $which != st ]]; then for w in tables arithmetic calls strings closures; do cmp -s "$d/cap-$w/output" "/root/m/ref/$w.out" && echo "$w ok" || echo "LUA $w MISMATCH"; done; fi
