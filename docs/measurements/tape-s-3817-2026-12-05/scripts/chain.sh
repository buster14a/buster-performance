#!/bin/bash
# After the builds (build-run.log's "done"), the measurements and then the profile, each run under the lock itself.
D=$(cd "$(dirname "$0")" && pwd)
until grep -q '^done' "$D/build-run.log"; do sleep 10; done
grep -q '^base 0' "$D/build-run.log" && grep -q '^branch 0' "$D/build-run.log" || { echo "builds failed"; exit 1; }
"$D/measure.sh"
"$D/profile.sh"
echo chain-done
