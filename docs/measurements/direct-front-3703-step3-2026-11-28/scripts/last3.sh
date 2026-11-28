#!/bin/bash
# last3.sh: after last2.sh's small units, a one-function unit by the same three harnesses.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
while [ ! -e results/last2-small.done ]; do sleep 10; done
./tiny.sh f6 2 base7 hf8 hf7
touch results/last3.done
