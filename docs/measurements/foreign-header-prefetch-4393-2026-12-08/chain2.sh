#!/bin/bash
# chain2.sh: the revised head (6cac7b5d) built at the eight placements, then the five gates against main's builds.
cd ~/buster-fast-bench/4393-claude || exit 1
[ -d tree-head2 ] || git clone -q tree-head tree-head2
git -C tree-head2 fetch -q https://github.com/buster14a/buster claude/foreign-header-prefetch-4393 && git -C tree-head2 checkout -q 6cac7b5d28c08d87517abccefffa7fd984ff5380 || { echo checkout-failed > chain2.status; exit 1; }
./mk.sh head2
[ "$(cat mk-head2.status)" = ok ] || { echo build-failed > chain2.status; exit 1; }
C="main head2 mains64 head2s64 mains448 head2s448 mains1024 head2s1024 mains2560 head2s2560 mainu16 head2u16 mainu32 head2u32 mainu48 head2u48"
./gate.sh g2-many-1 inputs/many.args 1 5 $C
./gate.sh g2-small-1 inputs/small.args 1 5 $C
./gate.sh g2-hello-1 inputs/hello.args 1 5 $C
./gate.sh g2-many-8 inputs/many.args 8 5 $C
./gate.sh g2-small-8 inputs/small.args 8 5 $C
echo done > chain2.status
