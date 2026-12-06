#!/bin/bash
# run.sh BUNDLE REF: the setup (HEAD's build), the outputs' check, the head's own harnesses, then each program's job
# (a lock hold each).
cd "$(dirname "$0")/.."
. scripts/common.sh
scripts/setup.sh "$1" "$2" > setup.log 2>&1 || { echo "setup failed"; exit 1; }
scripts/check-job.sh
scripts/harness-job.sh
for p in $PROGRAMS; do
    scripts/link-job.sh $p ${ROUNDS:-11}
done
echo run-done
