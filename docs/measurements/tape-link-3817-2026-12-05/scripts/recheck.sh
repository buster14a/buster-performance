#!/bin/bash
# After Lua's second job: the outputs' checks again, with Lua's programs.
cd "$(dirname "$0")/.."
until grep -q 'rerun-done' rerun.log 2>/dev/null; do sleep 10; done
mv results/check results/check-first; mv results/check-hold.log results/check-first-hold.log; rm -f results/check.done
scripts/check-job.sh
echo recheck-done
