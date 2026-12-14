#!/bin/bash
# The order: each program's job (a lock hold each), then the checks.
set -uo pipefail
. "$(dirname "$0")/common.sh"
. "$(dirname "$0")/programs.sh"
mkdir -p $W/inputs
printf '#include <stdio.h>\nint main(void)\n{\n    puts("hello, world");\n    return 0;\n}\n' > $W/inputs/hello.c
[ -x $W/runlist ] || $LOCK gcc -O2 -o $W/runlist $O/scripts/runlist.c
for p in $PROGRAMS; do
    $W/scripts/link-job.sh $p ${ROUNDS:-11}
done
$W/scripts/check-job.sh
echo run-done
