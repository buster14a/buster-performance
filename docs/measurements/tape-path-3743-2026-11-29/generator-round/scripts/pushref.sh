#!/bin/bash
# pushref.sh NAME REF: a commit's tape sources to benchpress as build NAME, built under the lock. Log: mk-NAME.log.
name=$1; ref=$2
cd /home/user/buster && git archive --format=tar "$ref" $(git ls-tree -r --name-only "$ref" src/buster/compiler | grep -E "/c_tape[^/]*\.(c|inc|h)$|/c_direct\.h$") | gzip | timeout 90 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3743-claude/int && rm -rf src-$name && mkdir -p src-$name && tar xzf - -C src-$name --strip-components=1 && (nohup ../lock.sh 'build the tape harness ($name)' ./mk.sh $name > mk-$name.log 2>&1 < /dev/null &); sleep 2; echo queued build $name"
