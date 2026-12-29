#!/bin/bash
# accept.sh: which files each compiler takes. One process a file, 8 at a time. Results in $R/out/accept.
R=$(cd "$(dirname "$0")" && pwd); export R; . $R/proj.sh; ulimit -c 0; O=$R/out/accept; mkdir -p $O
one() { # arm src
  o=$O/$1/$P/${2//\//__}; case $1 in cc) C="$R/bin/buster-cc -w -c";; opt) C="$R/bin/buster-opt --wf-opt -O2 -w -c";; ref) C="clang -w -c -O0";; esac
  timeout 60 $C $FLAGS $2 -o $o.o > $o.log 2>&1; s=$?; [ $s -eq 0 ] && echo "ok $1 $P $2 $(stat -c %s $o.o)" || echo "FAIL$s $1 $P $2 $(grep -v '^ ' $o.log | head -1 | cut -c1-260)"; }
export -f one
for P in ${PROJ:-zlib lua zstd mbedtls sqlite ffmpeg}; do proj $P; export P FLAGS O; for a in ${ARMS:-cc opt ref}; do mkdir -p $O/$a/$P; (cd $D; echo $FILES | tr ' ' '\n' | xargs -P 8 -I{} bash -c "one $a {}"); done; done > $O/${RES:-results.txt}
awk '{k=$2" "$3; n[k]++; if ($1=="ok") g[k]++} END {for (k in n) print k, g[k]+0 "/" n[k]}' $O/${RES:-results.txt} | sort
