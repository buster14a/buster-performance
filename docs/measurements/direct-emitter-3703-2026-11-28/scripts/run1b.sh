#!/bin/bash
# run1b.sh LABEL COMMAND...: one build on the 9700X under its lock, unpinned (it compiles in parallel).
label=$1; shift
exec env EXCLUSIVE_OWNER=claude-3703-emit EXCLUSIVE_TITLE="Direct path step 1, the emitter: $label" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3703 \
  timeout -k 5 900 ~/buster-fast-bench/exclusive.sh "$@"
