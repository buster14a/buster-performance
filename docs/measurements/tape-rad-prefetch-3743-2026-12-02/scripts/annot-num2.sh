#!/usr/bin/env bash
# num2 (round 22's tree) built with debug information (num2g), then front_lex_text's annotate with source lines in
# metagen_main.c and lnk.c, each step its own hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../num2g 539c558f8 >/dev/null 2>&1
git -C num2g apply "$PWD"/zyd/fast4-src.patch && git -C num2g apply "$PWD"/zyd/num2-src.patch && git -C num2g diff --stat | tail -1
(cd num2g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-num2g.log 2>&1; echo "build exit $?")
for unit in metagen/metagen_main linker/lnk raddbg/raddbg_main; do
  name=$(basename $unit)
  for fn in front_lex_text front_lex_plain; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-annot.sh num2g/build/compiler annotnum2-$name ../src/$unit.c $fn
  done
done
echo done
} > annot-num2.log 2>&1
