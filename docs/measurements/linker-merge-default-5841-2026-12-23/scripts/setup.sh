#!/bin/bash
# setup.sh: in one hold, the harness, hello.o and the RAD unit
cd ~/buster-fast-bench/5841-claude
clang -O2 -Wall -o bin/linkbench scripts/linkbench.c; echo "linkbench $?"
clang -O2 -c inputs/hello/hello.c -o inputs/hello/hello.o; echo "hello $?"
scripts/prep-rad.sh; echo "rad $?"
