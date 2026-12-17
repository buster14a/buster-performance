#!/usr/bin/env bash
cd /home/user 2>/dev/null; D=/home/david/buster-fast-bench/5301-claude
export EXCLUSIVE_OWNER=claude-5301 EXCLUSIVE_TITLE="Wavefront #5301: per-unit depfiles vs clang" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5301
mkdir -p $D/deps/r4
for c in sqlite rad lua musl; do for m in -MD -MMD; do
    $HOME/buster-fast-bench/exclusive.sh timeout -k 5 900 $D/deps/deps.sh $c $m > $D/deps/r4/$c$m.txt 2>&1; echo "RUN $c $m exit $?"
done; done

echo ALL-DONE
