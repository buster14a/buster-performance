#!/bin/bash
# The pull request's diff (f5: f4 with its comments and documentation as committed): once the mutants are through,
# built and tested, then under the sanitizers.
cd ~/buster-fast-bench/4273-opencode
while pgrep -f "scripts/mutants" > /dev/null || pgrep -f "scripts/try.sh" > /dev/null; do sleep 5; done
scripts/try.sh f5 f5.patch "test-foreign --cross-check" test-executable test-dynamic test-static test-foreign-corpus test-check-debug test-debug test-link test-object-writer "-fsyntax-only -march=native -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror src/buster/compiler/main.c" test-call-graph
scripts/sanitize.sh f5
