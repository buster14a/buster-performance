#!/bin/bash
cd ~/buster-fast-bench/3730-claude-takeover
./build.sh main head > results-build.log 2>&1
PAR_SETS="stage musl lua tiny" ./par.sh r1 3 main head > results-par.log 2>&1
