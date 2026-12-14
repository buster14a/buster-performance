#!/usr/bin/env bash
# checks.sh: objects and tape-path coverage for every list, then the census, then one timed run of each list per build.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
while ! grep -q '^done' setup.log; do sleep 5; done
for l in rad sqlite lua string sum; do ./objects.sh objects/$l list-$l.txt base p37 p38 both; done
./census.sh census list-rad.txt list-sqlite.txt list-lua.txt list-string.txt list-sum.txt
for l in rad sqlite lua string sum; do for b in base both; do
  ~/buster-fast-bench/exclusive.sh taskset -c 2 ./runset list-$l.txt shifts-$b/compiler-0 1 2>&1 | sed "s/^/$l $b /"
done; done > timing.txt
echo done
