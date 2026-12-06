#!/bin/bash
# The order: the setup (HEAD's build), then each program's job (a lock hold each).
cd "$(dirname "$0")/.."
. scripts/common.sh
scripts/setup.sh "$1" > setup.log 2>&1 || { echo "setup failed"; exit 1; }
for p in $PROGRAMS; do
    scripts/files-job.sh $p ${ROUNDS:-11}
done
echo run-done
