#!/bin/bash
cd ~/buster-fast-bench/5836-claude; ./go.sh 3 base head > stat8.out 2> stat8.err; ./gopair.sh 0 528 1056 1584 2112 2640 3168 3696
