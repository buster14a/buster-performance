#!/bin/bash
# Waits for the setup's end, then runs the measurement.
cd "$(dirname "$0")/.."
until grep -q -E 'setup-done' setup.log 2>/dev/null; do
    if ! pgrep -u david -f '[s]cripts/setup.sh' > /dev/null; then echo "setup ended without setup-done"; exit 1; fi
    sleep 5
done
scripts/run.sh
