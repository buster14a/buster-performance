#!/bin/bash
# The base's binary (the link measurement's build of BASE, copied) and the head's tree and Release build (one lock
# hold), and the inputs: two small files and a program of test-check-units' synth shape (512 units of 200 functions).
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results $W/inputs $T
cd $W
cp $L/tree/build/compiler $W/compiler-base
git -C $L/tree rev-parse HEAD > results/base.commit
if [ ! -d $W/tree ]; then git init -q $W/tree; fi
git -C $W/tree fetch -q --depth 1 https://github.com/buster14a/buster "$1"
git -C $W/tree checkout -q --detach FETCH_HEAD
git -C $W/tree rev-parse HEAD > results/head.commit
(cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.log 2>&1
cp $W/tree/build/compiler $W/compiler-head
printf '#include <stdio.h>\nint second(int);\nint main(void)\n{\n    printf("%%d\\n", second(4));\n    return 0;\n}\n' > $W/inputs/hello.c
printf 'int second(int value)\n{\n    return value * 3;\n}\n' > $W/inputs/second.c
rm -rf $W/inputs/synth
$LOCK $W/compiler-head test-check-units --generate $W/inputs/synth > results/synth.log 2>&1
[ -x $W/runlist ] || $LOCK gcc -O2 -o $W/runlist $O/scripts/runlist.c
echo setup-done
