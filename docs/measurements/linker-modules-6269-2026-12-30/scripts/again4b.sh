#!/bin/bash
# again4b.sh TOOL: a second move of 4b's tree changes nothing
t=$(mktemp -d); git worktree add -q --detach $t/w HEAD && (cd $t/w && $1 apply . > $t/log 2>&1; s=$?; [ $s = 0 ] && [ -z "$(git status --porcelain)" ]); r=$?; tail -1 $t/log; git worktree remove --force $t/w; rm -rf $t; exit $r
