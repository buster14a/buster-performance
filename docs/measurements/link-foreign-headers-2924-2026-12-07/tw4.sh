#!/bin/bash
# tw4.sh NAME COMPILER...: the three gates by the compilers.
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
n=$1; shift
for g in small hello many; do ./argsgate.sh $n-$g inputs/$g.args 1 5 "$@"; done
echo done > $n.done
