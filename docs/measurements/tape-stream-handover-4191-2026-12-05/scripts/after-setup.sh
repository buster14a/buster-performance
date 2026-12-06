#!/bin/bash
# after-setup.sh: waits for setup.sh's last line, then runs the measurements.
cd "$(dirname "$0")"
until grep -q '^setup-done' setup.log 2>/dev/null; do sleep 20; done
grep -q 'build exit 0' ../results/build.log || { echo "build failed"; exit 1; }
./run.sh
