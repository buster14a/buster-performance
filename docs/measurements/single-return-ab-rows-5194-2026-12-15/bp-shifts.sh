#!/bin/bash
set -u
D=~/buster-fast-bench/5194-claude
export EXCLUSIVE_OWNER=claude-5194 EXCLUSIVE_TITLE="5194: single-return A/B slowdowns" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5194
cd $D/main || exit 1
for spec in "main.c 64" "main.c 128" "main.c 192" "main_unit_executable.c 16" "main_unit_executable.c 32" "main_unit_executable.c 48" "main_unit_executable.c 128"; do
  set -- $spec
  ~/buster-fast-bench/exclusive.sh env BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh shifts $D/s-${1%.c} $1 $2 > $D/s-${1%.c}-$2.log 2>&1 && echo "ok $spec" || echo "fail $spec"
done
echo done
