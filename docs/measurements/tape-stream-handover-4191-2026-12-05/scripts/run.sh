#!/bin/bash
# run.sh: the order. Each step takes its own holds of the lock.
cd "$(dirname "$0")"
./stages.sh
./handover.sh
./profile.sh
./quality.sh
echo run-done
