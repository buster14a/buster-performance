#!/bin/bash
# one.sh OUTDIR FILE [options...]: FILE by head and base; prints a line where the objects, outputs, statuses or bail
# reasons differ, and records each side's bail reason.
out=$1; f=$2; shift 2
k=$(printf '%s' "$f" | sha1sum | cut -c1-16)
d=$out/$k; mkdir -p "$d"
BUSTER_TEST_DIRECT_BAILS=$d/head.bail /home/user/buster/build/compiler -c "$f" -o "$d/head.o" "$@" > "$d/head.out" 2>&1; hs=$?
BUSTER_TEST_DIRECT_BAILS=$d/base.bail /home/user/buster-base/build/compiler -c "$f" -o "$d/base.o" "$@" > "$d/base.out" 2>&1; bs=$?
hb=$(cut -f1 "$d/head.bail" 2>/dev/null); bb=$(cut -f1 "$d/base.bail" 2>/dev/null)
st=same
[ "$hs" = "$bs" ] || st="status $hs/$bs"
if [ -e "$d/head.o" ] || [ -e "$d/base.o" ]; then cmp -s "$d/head.o" "$d/base.o" || st="$st objects"; fi
cmp -s "$d/head.out" "$d/base.out" || st="$st outputs"
[ "$hb" = "$bb" ] || st="$st bail[$hb | $bb]"
echo "$st	${hb:-direct}	$f" >> "$out/all.tsv"
[ "$st" = same ] && rm -rf "$d"
exit 0
