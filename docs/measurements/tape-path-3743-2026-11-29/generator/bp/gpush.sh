#!/bin/bash
# gpush.sh NAME [diag]: the generator's worktree's tape sources to benchpress as int/src-NAME, and a detached
# fused.sh NAME there.
cd "$(dirname "$0")"
name=$1
tar czf - -C /home/user/wt-gen/src buster/compiler/c_direct.h buster/compiler/c_tape.c buster/compiler/c_tape.h buster/compiler/c_tape_base.c buster/compiler/c_tape_cc.c buster/compiler/c_tape_elf.c buster/compiler/c_tape_expr.c buster/compiler/c_tape_front.c buster/compiler/c_tape_scalar_front.c buster/compiler/c_tape_test.c buster/compiler/c_tape_test_cases.inc buster/compiler/c_tape_types.c buster/compiler/c_tape_values.c buster/compiler/c_tape_x86.c -C /home/user/work/gen/bp fused.sh diag.sh | timeout 120 tailscale ssh david@benchpress "mkdir -p ~/buster-fast-bench/3743-claude/int/src-$name && cd ~/buster-fast-bench/3743-claude/int/src-$name && tar xzf - && mv -f fused.sh diag.sh ~/buster-fast-bench/3743-claude/gen/ && chmod +x ~/buster-fast-bench/3743-claude/gen/fused.sh ~/buster-fast-bench/3743-claude/gen/diag.sh && cd ~/buster-fast-bench/3743-claude/gen && (nohup ./fused.sh $name $2 > results-fused-$name.log 2>&1 < /dev/null &); sleep 1; echo queued $name $2"
