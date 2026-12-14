#!/bin/bash
# compare.sh BASE NEW OUTDIR FILE... : compiles each file with both compilers in several modes and compares the objects.
base=$1; new=$2; out=$3; shift 3
mkdir -p "$out"
modes=("-c" "--no-tape -c" "--no-tape -g -c" "--no-tape --tier1 -c" "--no-tape --tier1 -g -c" "--no-tape -fstack-clash-protection -c" "--no-tape --tier1 -fstack-clash-protection -c")
same=0; differ=0; failed_both=0; failed_one=0
for f in "$@"; do
  for m in "${!modes[@]}"; do
    flags=${modes[$m]}
    b="$out/base.o"; n="$out/new.o"; rm -f "$b" "$n"
    "$base" $flags -w -o "$b" "$f" >/dev/null 2>&1; rb=$?
    "$new" $flags -w -o "$n" "$f" >/dev/null 2>&1; rn=$?
    if [ $rb -ne 0 ] && [ $rn -ne 0 ]; then failed_both=$((failed_both+1))
    elif [ $rb -ne $rn ]; then failed_one=$((failed_one+1)); echo "EXIT DIFF ($rb vs $rn): $flags $f"
    elif cmp -s "$b" "$n"; then same=$((same+1))
    else differ=$((differ+1)); echo "OBJECT DIFF: $flags $f"; fi
  done
done
echo "same=$same differ=$differ failed_both=$failed_both exit_differs=$failed_one"
