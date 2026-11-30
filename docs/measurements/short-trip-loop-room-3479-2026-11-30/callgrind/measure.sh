#!/bin/bash
# measure.sh NAME COMPILER [st|lua|both] [ENV=VALUE...]: build the programs, callgrind them, check outputs.
set -euo pipefail
name=$1; cc=$2; which=${3:-both}; shift 3 || true
d=/root/m/$name; mkdir -p "$d"
env "$@" /root/tools/build-progs.sh "$cc" "$d" "$which"
/root/tools/run-progs.sh "$d" "$which"
if [[ $which != lua ]]; then grep -q 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "$d/cap-speedtest1/hash.txt" && echo "$name speedtest1 hash ok" || { echo "$name SPEEDTEST1 HASH MISMATCH"; cat "$d/cap-speedtest1/hash.txt"; }; fi
if [[ $which != st ]]; then for w in tables arithmetic calls strings closures; do if [ -f /root/m/ref/$w.out ]; then cmp -s "$d/cap-$w/output" "/root/m/ref/$w.out" && echo "$name $w ok" || echo "$name LUA $w MISMATCH"; fi; done; fi
for f in "$d"/cap-*/total.txt; do echo "$name $(basename $(dirname $f)) $(cat $f)"; done
