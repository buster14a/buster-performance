#!/bin/bash
# fused.sh NAME: this tree's tape path to benchpress's fused harness as src-NAME, built and profiled under one hold;
# the log is ~/buster-fast-bench/3743-claude/int/prof-NAME.log
name=$1
cd /home/user/wt-front
if [ -n "$REV" ]; then git archive --format=tar.gz -o /tmp/claude-0/-home-user/0c678f5b-07fc-5a27-ba30-2ef2209cbee0/scratchpad/src-$name.tgz $REV src/buster/compiler; else tar czf /tmp/claude-0/-home-user/0c678f5b-07fc-5a27-ba30-2ef2209cbee0/scratchpad/src-$name.tgz src/buster/compiler/c_tape*.c src/buster/compiler/c_tape*.inc src/buster/compiler/c_tape.h src/buster/compiler/c_direct.h; fi
cat /tmp/claude-0/-home-user/0c678f5b-07fc-5a27-ba30-2ef2209cbee0/scratchpad/src-$name.tgz | timeout 90 tailscale ssh david@benchpress "cd ~/buster-fast-bench/3743-claude/int && rm -rf src-$name unpack-$name && mkdir unpack-$name && tar xzf - -C unpack-$name && mv unpack-$name/src src-$name && rmdir unpack-$name && (nohup env EXCLUSIVE_OWNER=claude-3743-front EXCLUSIVE_TITLE='Tape path front (#3743): fused build $name' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743 timeout -k 5 1800 ~/buster-fast-bench/exclusive.sh bash -c './mk.sh $name && PROF_LINES=34 ./prof.sh $name' > prof-$name.log 2>&1 < /dev/null &); sleep 1; echo queued fused $name"
