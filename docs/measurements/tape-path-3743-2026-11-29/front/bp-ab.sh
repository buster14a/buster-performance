#!/bin/bash
# ab.sh NAME...: the builds' in-process counters, three rounds interleaved, under one hold
cd ~/buster-fast-bench/3743-claude/front
for round in 1 2 3; do
  for name in "$@"; do
    echo "== $name round $round: $(cd $name && ./run.sh $name --repeat 31 --summary --counters 2>&1 | tail -2 | tr '\n' ' ')"
  done
done
