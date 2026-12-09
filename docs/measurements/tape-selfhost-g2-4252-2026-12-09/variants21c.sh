#!/bin/bash
# variants21c.sh: vNHk = vNH with tape_cc_definition_attributes kept (used, never called); vNAk = vNA with
# tape_cc_attribute_function_placed kept (used, never called): whether the function's presence or its call pays.
W=/home/user/buster/build/wt-trial4645
OUT=/home/user/buster/build/selfhost-4252/bin21
for v in vNHk vNAk; do
    git -C $W checkout -q 61be53a21 -- . && git -C $W checkout -q --detach 61be53a21 || exit 1
    base=${v%k}
    git -C $W apply $OUT/$base.patch || exit 1
    case $v in
        vNHk) sed -i 's/static __attribute__((unused, noinline, cold)) void tape_cc_definition_attributes(/static __attribute__((used, noinline, cold)) void tape_cc_definition_attributes(/' $W/src/buster/compiler/c_tape_cc.c ;;
        vNAk) sed -i 's/static __attribute__((unused, noinline, cold)) void tape_cc_attribute_function_placed(/static __attribute__((used, noinline, cold)) void tape_cc_attribute_function_placed(/' $W/src/buster/compiler/c_tape_types.c ;;
    esac
    git -C $W diff | grep -c "used, noinline"
    /home/user/buster/build/selfhost-4252/zen5-build.sh $W > $OUT/$v-build.log 2>&1 || { echo "$v build failed"; tail -30 $OUT/$v-build.log; exit 1; }
    git -C $W diff > $OUT/$v.patch
    cp --reflink=never $W/build/compiler $OUT/$v
    echo "$v $(sha256sum < $OUT/$v | cut -c1-64)"
done
git -C $W checkout -q 61be53a21 -- .
