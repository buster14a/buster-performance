#!/usr/bin/env bash
# main 539c558f8 (#3957's merge, r20b's code) built with debug information (r20g), then the lexer's annotates with
# source lines in raddbg_main.c and metagen_main.c, each step its own hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo fetch -q origin main
git -C repo worktree add --detach ../r20g 539c558f8 >/dev/null 2>&1
git -C r20g log --oneline -1
(cd r20g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-r20g.log 2>&1; echo "build exit $?")
for unit in raddbg/raddbg_main metagen/metagen_main; do
  name=$(basename $unit)
  for fn in front_lex_text front_lex_number front_ident_slow front_lex_literal front_lex_line; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-annot.sh r20g/build/compiler annotlex-$name ../src/$unit.c $fn
  done
done
echo done
} > annot-lex.log 2>&1
