#!/bin/bash
# keep.sh IN.c OUT.c: keep the functions of IN that clang compiles silently alone and test-tape-stream takes equal alone
set -e
in=$1; out=$2; d=$(mktemp -d)
python3 /tmp/claude-0/s/679382677435/scratchpad/fx/split2.py $in $d >/dev/null
grep -v '^[a-z].*\b[a-z]*[0-9]*_[a-z]*[0-9]*(.*{.*}\s*$' $in | grep -v '^//' > $out.pre
: > $out.keep
for u in $d/*.c; do
  name=$(basename $u .c)
  if clang -fsyntax-only $u 2>&1 | grep -q 'warning\|error'; then continue; fi
  r=$(/home/user/buster/build/compiler test-tape-stream -w $u 2>&1 | grep '^test-tape-stream:')
  if echo "$r" | grep -q ': 1 functions taken (1 equal'; then echo $name >> $out.keep; fi
done
{ cat $out.pre; grep -E "\b($(paste -sd'|' $out.keep))\(" $in | grep '{'; } > $out
rm -rf $d; wc -l < $out.keep
