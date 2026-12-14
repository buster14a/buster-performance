#!/usr/bin/env bash
# The intrinsics unit's (imm/imm_only.c) annotates by line with fast9g, the front's heaviest functions; each its own
# hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for fn in front_segment front_lex_text front_condition front_skip front_lex_line front_engine; do
  ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-annot.sh fast9g/build/compiler annotimm ~/buster-fast-bench/3743-claude-rad/imm/imm_only.c $fn
done
echo done
} > annot-imm.log 2>&1
