#!/bin/bash
# run.sh BUNDLE REF: the setup (both builds), the outputs' check, each program's job, hello by --lanes 4 over 101
# rounds, and the head's own commands that build and run the programs (a lock hold each).
cd "$(dirname "$0")/.."
. scripts/common.sh
scripts/setup.sh "$1" "$2" > setup.log 2>&1 || { echo "setup failed"; exit 1; }
scripts/check-job.sh
for p in $PROGRAMS; do
    scripts/link-job.sh $p ${ROUNDS:-11}
done
scripts/hello4-job.sh 101
scripts/harness-job.sh
echo run-done
