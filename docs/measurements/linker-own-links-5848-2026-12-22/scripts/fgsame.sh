#!/bin/bash
# pairsame.sh INPUT...: the SHA-256 of main"s and the head"s output on one and default lanes; one line for the same bytes
cd ~/buster-fast-bench/5848-claude || exit 2
for input in "$@"; do mkdir -p /dev/shm/5848-claude/$input; o=/dev/shm/5848-claude/$input/one.out
  for mode in 1t mt; do line=$(sed "s#/dev/shm/5848-claude/$input/[^\t]*\.out#$o#g" lists/$input.$mode.list | head -1); n=${line%%$'\t'*}; rest=${line#*$'\t'}
    for b in g0 g1; do IFS=$'\t' read -r -a f <<< "${rest//"$PWD/bin/$n"/$PWD/real/$b}"; "${f[@]:2}" > /dev/null 2>&1 || echo "FAIL $input $b"; sha256sum < $o | cut -c1-16; rm -f $o; done; done | sort | uniq -c | sed "s/^/$input /"
  rm -rf /dev/shm/5848-claude/$input; done
