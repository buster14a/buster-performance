#!/bin/bash
# setup.sh BUNDLE REF: a clone of the several-file measurement's tree with BUNDLE's REF fetched (REF is HEAD_COMMIT's
# tree, its parent BASE's); BASE's Release build and then HEAD_COMMIT's, in the same tree (a lock hold each); and the
# small inputs.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/results $W/inputs $W/lists $T
cd $W
if [ ! -d $W/tree ]; then git clone -q $F/tree $W/tree; fi
git -C $W/tree fetch -q "$1" "$2"
head=$(git -C $W/tree rev-parse FETCH_HEAD)
for k in base head; do
    if [ $k = base ]; then c=$head^; commit=$BASE; tree=$BASE_TREE; else c=$head; commit=$HEAD_COMMIT; tree=$HEAD_TREE; fi
    git -C $W/tree checkout -q --detach $c
    [ "$(git -C $W/tree rev-parse HEAD^{tree})" = $tree ] || { echo "$k: not $commit's tree"; exit 1; }
    echo $commit > results/$k.commit
    echo $tree > results/$k.tree
    (cd $W/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.$k.log 2>&1
    cp $W/tree/build/compiler $W/compiler-$k
done
rm -rf $W/tree/build
printf '#include <stdio.h>\nint main(void)\n{\n    puts("hello");\n    return 0;\n}\n' > $W/inputs/hello.c
printf '#include <stdio.h>\nint second(int);\nint main(void)\n{\n    printf("%%d\\n", second(4));\n    return 0;\n}\n' > $W/inputs/first.c
printf 'int second(int value)\n{\n    return value * 3;\n}\n' > $W/inputs/second.c
printf 'int absent_function(int value);\nstatic int uncalled(int value)\n{\n    return absent_function(value);\n}\nint spare_value = 1;\n' > $W/inputs/spare.c
[ -x $W/runlist ] || cp $F/runlist $W/runlist
echo setup-done
