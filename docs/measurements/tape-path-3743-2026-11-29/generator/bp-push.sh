#!/bin/bash
# bp-push.sh TAG: the worktree's tape sources, the harness and the stream to benchpress, and a detached run.
cd "$(dirname "$0")"
tag=${1:-run}
tar czf - -C /home/user/wt-gen src/buster/compiler/c_tape_base.c src/buster/compiler/c_tape_elf.c src/buster/compiler/c_tape_x86.c src/buster/compiler/c_tape_types.c src/buster/compiler/c_tape_values.c src/buster/compiler/c_tape_expr.c src/buster/compiler/c_tape_cc.c src/buster/compiler/c_tape_scalar_front.c src/buster/compiler/c_direct.h -C /home/user/work/gen gen_main.c bp-lock.sh bp-run.sh | timeout 120 tailscale ssh david@benchpress "mkdir -p ~/buster-fast-bench/3743-claude/gen && cd ~/buster-fast-bench/3743-claude/gen && tar xzf - && mv -f bp-lock.sh lock.sh && mv -f bp-run.sh run.sh && (nohup ./run.sh $tag > results-$tag.log 2>&1 < /dev/null &) ; sleep 1; echo queued $tag"
