#!/usr/bin/env bash
# fast9 (round 25, #3980) built with debug information (fast9g), then the annotates with source lines of the front's
# heaviest functions in metagen_main.c and raddbg_main.c, each step its own hold of the lock.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast9g 539c558f8 >/dev/null 2>&1
git -C fast9g apply "$PWD"/zyd/fast4-src.patch && git -C fast9g apply "$PWD"/zyd/num2-src.patch && git -C fast9g apply "$PWD"/zyd/fast6-src.patch && git -C fast9g apply "$PWD"/zyd/fast9-src.patch && git -C fast9g diff --stat | tail -1
(cd fast9g && ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 ./build.sh --config Release > ../build-fast9g.log 2>&1; echo "build exit $?")
for unit in metagen/metagen_main raddbg/raddbg_main; do
  name=$(basename $unit)
  for fn in front_lex_text front_segment front_engine; do
    ~/buster-fast-bench/exclusive.sh timeout -k 5 600 ./bp-annot.sh fast9g/build/compiler annotfast9-$name ../src/$unit.c $fn
  done
done
echo done
} > annot-fast9.log 2>&1
