#!/bin/bash
# the receipt's reports that need no 9700X, for BASE mod2-soon, RENAMED mod2-renamed and HEAD wip/mod2
S=/tmp/claude-0/s/807251852245/scratchpad; R=$S/e2e/record; mkdir -p $R
export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
cd /home/user/wt-mod2 || exit 1
run() { local name=$1; shift; "$@" > $R/$name.report 2> $S/e2e/$name.err; echo "$name: exit $?, $(grep -c ^evidence $R/$name.report) lines, $(date -u +%T)"; }
run code build/same-code --strict revisions build/same-strict mod2-renamed wip/mod2
run hot build/same-code revisions build/same mod2-soon wip/mod2
