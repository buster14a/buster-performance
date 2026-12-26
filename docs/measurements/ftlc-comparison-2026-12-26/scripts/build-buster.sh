#!/bin/bash
# Builds buster's drivers out of tree with drivers.flags. Usage: build-buster.sh REPO OUT
set -uo pipefail
repo=$1 out=$2
mapfile -t zen5 < "$out/zen5.flags"
cd "$repo"
one() { # driver source
  local c l; c=$(grep "^$1 compile " tools/wavefront/drivers.flags | cut -d' ' -f3-); l=$(grep "^$1 link " tools/wavefront/drivers.flags | cut -d' ' -f3-)
  local s=$(date +%s.%N); clang "${zen5[@]}" $c -Isrc "$2" -o "$out/$1" $l; echo "$1 rc=$? $(echo "$(date +%s.%N) - $s" | bc)s"
}
one buster-wf-cc tools/wavefront/wf_cc.c & one buster-wf-opt tools/wavefront/wf_opt_cc.c & wait
one buster-wf tools/wavefront/wf_driver.c
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_opt_diff.c -o "$out/wf_opt_diff"; echo "wf_opt_diff rc=$?"
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_gates.c -o "$out/wf_gates"; echo "wf_gates rc=$?"
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o "$out/wf_bench" -lm; echo "wf_bench rc=$?"
echo BUILD-DONE
