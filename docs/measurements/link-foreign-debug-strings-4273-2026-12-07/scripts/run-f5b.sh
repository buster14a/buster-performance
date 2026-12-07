#!/bin/bash
# The mutant whose first form didn't build, on the pull request's diff, once its tests and sanitizers are through.
cd ~/buster-fast-bench/4273-opencode
while pgrep -f "scripts/mutants" > /dev/null || pgrep -f "scripts/try.sh" > /dev/null || pgrep -f "scripts/sanitize.sh" > /dev/null || pgrep -f "run-f5.sh" > /dev/null; do sleep 5; done
rm -f results/mutants-f5.txt
python3 scripts/mutants-f5.py f5.patch slots-not-moved
