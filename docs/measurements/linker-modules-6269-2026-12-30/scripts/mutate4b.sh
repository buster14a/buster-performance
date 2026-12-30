#!/bin/bash
# mutate4b.sh [N...]: a fault planted in 4b's build, one at a time on the clone $S/mut4b, and the check that has to find it
S=/tmp/claude-0/s/807251852245/scratchpad; M=$S/m4a; R=$S/mut4b; unset BUSTER_TOOLCHAIN BUSTER_HOST_ARCH CLANG; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH
[ -d $R ] || git clone -q --shared /home/user/wt-mod4b $R
cd $R && git fetch -q /home/user/wt-mod4b mod4b && git checkout -q --detach -f FETCH_HEAD; mkdir -p build $S/regtmp
m=cmake/BusterModules.cmake
plant() { case $1 in
    1) what="a file's text without its depfile"; how=develop; python3 -I - <<'P'
p='cmake/BusterModules.cmake'; t=open(p).read(); a='            DEPFILE "${text}.d"\n'; assert t.count(a)==1; open(p,'w').write(t.replace(a,''))
P
    ;;
    2) what="a file's text that doesn't depend on the precompiled header"; how=develop; python3 -I - <<'P'
p='cmake/BusterModules.cmake'; t=open(p).read(); a='            DEPENDS "${path}" "${pch}" "${BUSTER_BUILD_STEP}"\n'; assert t.count(a)==1; open(p,'w').write(t.replace(a,'            DEPENDS "${path}" "${BUSTER_BUILD_STEP}"\n'))
P
    ;;
    3) what="the tests optimized"; how=develop; sed -i 's/^buster_objects(test_objects TEST FILES/buster_objects(test_objects FILES/' CMakeLists.txt ;;
    4) what="a text that is written anew each time"; how=develop; grep -n "same_files(partial, output)\|same_files" src/buster/tools/codegen/build_step.c | head -3; python3 -I - <<'P'
import re
p='src/buster/tools/codegen/build_step.c'; t=open(p).read(); i=t.index('static void step_ir(void)'); j=t.index('static void step_split(void)'); b=t[i:j]; c=re.sub(r'if \((.*(same|memcmp).*)\)\n',lambda m:'if (false && (%s))\n'%m.group(1),b,count=1); assert c!=b,b[:1500]; open(p,'w').write(t[:i]+c+t[j:])
P
    ;;
    5) what="the places of what a file calls in its text"; how=develop; sed -i 's/;-gno-call-site-info;/;/; s/ -gno-call-site-info / /' $m ;;
    6) what="--unity ignored under a sanitizer"; how="--shard 1/3"; python3 -I - <<'P'
p='CMakeLists.txt'; t=open(p).read(); a='if(buster_unity STREQUAL "on")\n    set(one_file 1)'; assert t.count(a)==1; open(p,'w').write(t.replace(a,'if(buster_unity STREQUAL "on" AND buster_sanitizer STREQUAL "none")\n    set(one_file 1)'))
P
    ;;
    7) what="Release's objects without their depfiles"; how="--shard 1/3"; python3 -I - <<'P'
p='cmake/BusterModules.cmake'; t=open(p).read(); a='        DEPFILE "${object}.d"\n'; assert t.count(a)==1; open(p,'w').write(t.replace(a,''))
P
    ;;
    8) what="a test file left out and another one twice"; how=--ownership-only; python3 -I - <<'P'
p='cmake/BusterSettings.cmake'; t=open(p).read(); a='src/tests/linker/order.c'; assert t.count(a)==1; open(p,'w').write(t.replace(a,'src/tests/linker/place.c'))
P
    ;;
    9) what="a test that includes another's code"; how=--ownership-only; sed -i '0,/^#include/s//#include <tests\/linker\/place.c>\n#include/' src/tests/linker/order.c ;;
    10) what="a file of code that nothing has"; how=--ownership-only; echo 'int nobody;' > src/tests/linker/nobody.c ;;
esac; }
for n in ${*:-8 9 10 1 2 3 4 5 6 7}; do
    git checkout -q -f . && git clean -fdq src; plant $n; git diff --quiet && [ -z "$(git status --porcelain src)" ] && { echo "$n: NOT PLANTED"; continue; }
    cc -std=c17 -O2 -w -o build/build-regression src/buster/tools/ci/build_regression.c || exit 1
    [ "$how" = develop ] && how=--develop-only
    s=$(date +%s); TMPDIR=$S/regtmp timeout 900 build/build-regression $how > $M/mut-$n.log 2>&1; r=$?
    echo "$n $what: $([ $r = 0 ] && echo NOT FOUND || echo found), $(( $(date +%s) - s )) s: $(grep FAILED $M/mut-$n.log | tail -1 | cut -c1-230)"
done
git checkout -q -f . && git clean -fdq src
