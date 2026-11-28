#!/bin/bash
# bp-run.sh TITLE COMMAND...: one command on the 9700X under its lock, pinned to CPU 2, with a timeout. Run from the
# record's work directory there.
title=$1; shift
exec env EXCLUSIVE_OWNER=claude-ptolemy-3a1u5w EXCLUSIVE_TITLE="Prototype the body machine's reading (step 2): $title" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3703 \
  timeout -k 5 300 ~/buster-fast-bench/exclusive.sh taskset -c 2 "$@"
