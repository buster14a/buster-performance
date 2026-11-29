#!/bin/bash
# push.sh NAME [REFERENCE...]: the working tree's tape sources to benchpress as build NAME, built under the lock, then
# stat.sh over REFERENCE... and NAME in turn (twice), each a hold of its own. Logs: mk-NAME.log, stat-NAME.log there.
name=$1; shift
refs="$*"
cd /home/user/buster && tar czf - src/buster/compiler/c_tape*.c src/buster/compiler/c_tape*.inc src/buster/compiler/c_tape.h src/buster/compiler/c_direct.h | timeout 90 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3743-claude/int && rm -rf src-$name && mkdir -p src-$name && tar xzf - -C src-$name --strip-components=1 && (nohup ../lock.sh 'build the tape harness ($name)' ./mk.sh $name > mk-$name.log 2>&1 < /dev/null &); sleep 2; (nohup ../lock.sh 'the tape path on sqlite3.c: $refs $name' ./stat.sh $refs $name > stat-$name.log 2>&1 < /dev/null &); sleep 1; echo queued $name"
