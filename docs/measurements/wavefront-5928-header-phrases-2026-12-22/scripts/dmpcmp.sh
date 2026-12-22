#!/bin/bash
# dmpcmp.sh ON OFF "CORPORA": every name's binding, type extras and waiting parameters at the end of each unit, phrase path on against off.
. /home/user/buster/build/ceiling/bench/corp_local.sh; cd /home/user/buster/build/ceiling || exit 1
for c in $3; do (for b in $1 $2; do d=out/dmp/$b.$c; mkdir -p $d; args_for $c $PWD/$d/x.o; (cd $d && timeout 200 /home/user/buster/build/ceiling/bin/$b "${ARGS[@]}" 2>&1 >/dev/null | grep "^DMP" > ../$b.$c.txt); done
  if cmp -s out/dmp/$1.$c.txt out/dmp/$2.$c.txt; then echo "$c: same, $(grep -vc 'DMP unit' out/dmp/$1.$c.txt) names in $(grep -c 'DMP unit' out/dmp/$1.$c.txt) units"; else echo "$c: DIFFERS in $(diff out/dmp/$1.$c.txt out/dmp/$2.$c.txt | grep -c '^<') of $(wc -l < out/dmp/$1.$c.txt) lines"; diff out/dmp/$1.$c.txt out/dmp/$2.$c.txt | head -6 | cut -c1-200; fi) & done; wait
