#!/bin/bash
cd ~/buster-fast-bench/3449-claude-fable || exit 1
until [ -e profile.status ]; do sleep 5; done
./mk.sh v1 v1.patch
./mk.sh tbase - ticks
./mk.sh tv1 v1.patch ticks
echo done > chain1.status
