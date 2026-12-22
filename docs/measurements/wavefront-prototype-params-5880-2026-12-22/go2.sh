#!/bin/bash
cd $HOME/buster-fast-bench/5880-claude
X(){ EXCLUSIVE_OWNER=claude-5880 EXCLUSIVE_TITLE="Wavefront prototype parameters (#5880, #5881)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5880 $HOME/buster-fast-bench/exclusive.sh "$@"; }
X timeout -k 5 60 bash ab.sh dry hello sqlite3 shell lua33 musl1336 ctest220 raddbg radbin lnk > dry.log 2>&1; e=$?; echo "dry $e" >> done.log; [ $e = 0 ] || exit 1
for g in "$@"; do X timeout -k 5 118 bash ab.sh ${g//,/ } > out.${g//,/_} 2>&1; echo "exit $? $g" >> done.log; done
