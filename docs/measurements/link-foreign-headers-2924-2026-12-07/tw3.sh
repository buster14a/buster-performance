#!/bin/bash
# tw3.sh NAME OTHER...: builds compiler-NAME from NAME.patch, runs its tests, then the two link gates against main and OTHER.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-2924 EXCLUSIVE_TITLE='link-foreign twins' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2924
n=$1; shift
rm -rf tree-$n lg-$n hl-$n mk-$n.status tw3-$n.done
./mk2.sh $n $n.patch
[ "$(cat mk-$n.status)" = ok ] || { echo failed > tw3-$n.done; exit 1; }
(cd tree-$n && for t in "test-import --cross-check" "test-foreign --cross-check" test-link; do ~/buster-fast-bench/exclusive.sh ./build/compiler $t > ../test-$n-${t%% *}.log 2>&1; echo "$t: $?"; done) > test-$n.status
./linkgate.sh lg-$n 1 5 main $* $n
./hello.sh hl-$n 5 main $* $n
echo done > tw3-$n.done
