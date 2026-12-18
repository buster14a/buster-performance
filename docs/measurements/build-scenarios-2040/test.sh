#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail
export LC_ALL=C
here=$(cd -- "$(dirname -- "$0")" && pwd)
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/observe.c" -o "$work/observe"
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/observe_test.c" -o "$work/observe-test"
clang -std=c17 -O2 -Wall -Wextra -Werror "$here/scenario_test.c" -o "$work/scenario-test"
cd -- "$work"
export NINJA_STATUS='buster-edge %f/%t '

cat > build.ninja <<'NINJA'
rule generate
  command = cp $in $out
build product: generate input
default product
NINJA
printf 'original\n' > input
ninja -n -v -d explain > plan.log 2>&1
[[ ! -e product ]]
ninja -v > measured.log 2>&1
"$work/observe" inspect plan.log > plan.tsv
"$work/observe" inspect measured.log > measured.tsv
grep -Fx $'edges\t1' measured.tsv
grep -Eq '^dirty_reasons[[:space:]][1-9]' plan.tsv
cmp input product
ninja -v > noop.log 2>&1
"$work/observe" inspect noop.log | grep -Fx $'edges\t0'

cat > commands.log <<'LOG'
buster-edge 1/4 /tools/ccache '/tool chain/clang-23' -c 'work/input path.c' -o 'Release/object path.c.o'
buster-edge 2/4 cd /build && /tools/clang -c -x ir part.bc -o part.o && cmake -E touch stamp
buster-edge 3/4 : && /tools/clang main.o part.o -o Release/compiler.link && :
buster-edge 4/4 cd /build && cmake -DINPUT=/build/Release/compiler.link -DOUTPUT=/build/Release/compiler -P /source/cmake/BusterPostLink.cmake
LOG
"$work/observe" inspect commands.log > work.tsv
for record in $'compiler_invocations\t3' $'compiles\t2' $'compile_and_links\t0' $'links\t1' $'post_links\t1' \
    $'compile_output\tRelease/object path.c.o' $'compile_output\tpart.o'; do
    grep -Fx "$record" work.tsv
done
sed 's/-DINPUT=/-DBAKE=1 -DINPUT=/' commands.log > baked.log
if "$work/observe" inspect baked.log > /dev/null; then
    echo 'a post-link bake from before buster#5396 was accepted' >&2
    exit 1
fi
{
    printf 'buster-edge 0/1 cmake --regenerate-during-build -S/source -B/build\n'
    sed 's,/4 ,/5 ,' commands.log
} > regenerated.log
"$work/observe" inspect regenerated.log | grep -Fx $'edges\t5'
head -n 3 commands.log > incomplete.log
if "$work/observe" inspect incomplete.log > /dev/null; then
    echo 'an incomplete trace was accepted' >&2
    exit 1
fi
sed 's/2\/4/1\/4/' commands.log > duplicated.log
if "$work/observe" inspect duplicated.log > /dev/null; then
    echo 'a repeated edge ordinal was accepted' >&2
    exit 1
fi

"$work/observe" run usage.tsv -- sh -c 'exit 7' && exit 1
[[ $? == 7 ]]
awk -F '\t' 'NR == 2 { good = ($1 == 7 && $2 >= 0 && $3 >= 0 && $4 >= 0 && $5 >= 0 && NF == 5) }
    END { exit !good }' usage.tsv
bash "$here/run.sh" profile author > author
bash "$here/run.sh" profile nightly > nightly
printf '%s\n' clean-unity no-op leaf unit-private > author.expected
printf '%s\n' clean-unity no-op leaf shared-header unit-private unit-shared generated-input build-option link-input > nightly.expected
cmp author.expected author
cmp nightly.expected nightly
"$work/observe-test" "$work/observe"
"$work/scenario-test" "$here/run.sh"
printf 'Build scenario observer and profiles passed\n'
