#!/bin/bash
# The compiler's own units (the self-host bootstrap's, tools/ci/selfhost.c): build.sh's source list and its Release
# flags without debug information, less -O3, -Wall and -Werror as selfhost.c drops them, with --lanes 1 as it adds.
# selfhost.c also sets SOURCE_DATE_EPOCH, which alone sends a unit to the full pipeline (the driver's gate); the census
# leaves it unset to see what the tape path does with each unit. Then census.sh self.
set -euo pipefail
. "$(dirname "$0")/common.sh"
cd $W/main
$LOCK timeout -k 15 120 bash -c 'BUSTER_DEBUG_INFO=0 ./build.sh print-compile-flags --config Release > '$W'/lists/self.flags.nul && ./build.sh print-sources > '$W'/lists/self.sources.nul'
tr '\0' '\n' < $W/lists/self.sources.nul > $W/lists/self
tr '\0' '\n' < $W/lists/self.flags.nul | grep -v -x -e -O3 -e -Wall -e -Werror | grep -v "^-g" | tr '\n' ' ' > $W/lists/self.flags
printf -- '--lanes 1' >> $W/lists/self.flags
wc -l $W/lists/self; cat $W/lists/self.flags; echo
bash $W/scripts/census.sh self
echo self-done
