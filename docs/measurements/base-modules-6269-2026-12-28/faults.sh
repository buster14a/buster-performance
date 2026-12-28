#!/bin/bash
# faults.sh BUSTER HEAD MODULES MODULE-TESTS RESTRUCTURE ISA-TEST: plants one mistake at a time in Mod 3b's tree, and shows which check refuses it and with
# what words. "MISSED" would be a check that doesn't. MODULES and the others are the tools built from HEAD, CLANG names the pinned clang.
set -uo pipefail
cd "$1"; modules=$(realpath "$3") tests=$(realpath "$4") tool=$(realpath "$5") isa=$(realpath "$6"); work=$(mktemp -d)
builds=src/buster/tools/ci/modules-builds.txt; b=src/buster
tree() { git worktree add -q --detach "$work/$1" "$2"; cd "$work/$1"; }
fault() { # NAME, WORDS that its check has to say, EDIT, CHECK
    tree now "$HEAD"; eval "$3"; if git diff --quiet; then echo "$1: NOT PLANTED"; fi
    eval "$4" > "$work/out" 2>&1; status=$?
    if [ $status -ne 0 ] && grep -qE "$2" "$work/out"; then echo "$1: refused: $(grep -m1 -E "$2" "$work/out" | sed "s|$work/now/||g" | cut -c1-230)"; else echo "$1: MISSED (exit $status): $(tail -2 "$work/out" | cut -c1-300)"; fi
    cd "$OLDPWD" 2>/dev/null || cd /; git -C "$REPO" worktree remove --force "$work/now"
}
REPO=$PWD HEAD=$(git rev-parse "$2")
check="'$modules' check --area base --builds $builds"
alone="mkdir -p '$work/o' && rm -rf '$work/o/'* && '$tests' '$work/o' -- -march=x86-64"
fault "arena uses a function of lane, a later module" "lane_current_count|lane_count|lane_index" "printf '\nuint32_t lane_index(void);\nuint32_t arena_stray(void);\nuint32_t arena_stray(void)\n{\n    return lane_index();\n}\n' >> $b/arena.c" "$check"
fault "string.h includes a header of a later module" "cpu.h|includes" "sed -i 's|^#include <stdint.h>|&\n#include \"cpu.h\"|' $b/string.h" "$check"
fault "arena uses lane's switch, only in sanitizer builds" "lane" "printf '\n#if BUSTER_SANITIZER_RESOURCES\nvoid lane_sync(void);\nvoid arena_stray(void);\nvoid arena_stray(void)\n{\n    lane_sync();\n}\n#endif\n' >> $b/arena.c" "$check"
fault "json has no test" "json" "sed -i '/^test json /d' $b/tools/ci/modules.txt" "$alone"
fault "file uses arena when it is linked alone" "arena_reset|undefined" "printf '\nvoid arena_reset(void*);\nvoid file_stray(void);\nvoid file_stray(void)\n{\n    arena_reset(0);\n}\n' >> $b/file.c" "$alone"
fault "each unit of build/compiler has its own thread state" "^main_units:.*[1-9][0-9]* failed|main_test_state.*fail|main.c:[0-9]+:" "sed -i 's/^#if !defined(BUSTER_UNIT) || BUSTER_UNIT == BUSTER_UNIT_DRIVER/#if 1/; 0,/apply_to = function)/s//apply_to = any(function, variable(is_global)))/' $b/base_unity.c" "./build.sh --config Release > /dev/null || { echo 'the build stops'; exit 1; }; ./build/compiler test-lanes"
fault "os.c has a vector instruction that the audit doesn't list" "_mm512_conflict_epi32" "printf '\n#include <immintrin.h>\n__m512i os_stray(__m512i a);\n__m512i os_stray(__m512i a)\n{\n    return _mm512_conflict_epi32(a);\n}\n' >> $b/os.c" "'$isa' --repo . --quiet"
# A name that the list of names lacks. In a file without a rest line (`to FILE *`) the move itself stops.
move=$(git log --format=%H -1 --grep="^Move the base's definitions into modules" "$HEAD")
tree now "$move^"; sed -i -E "/^to /s/ perf_literal( |$)/\\1/" $b/tools/ci/restructure.names; git diff --quiet && echo "NOT PLANTED"
"$tool" apply --staged . > "$work/out" 2>&1 || echo "perf_literal isn't in the list: the move stops: $(grep -m1 perf_literal "$work/out" | cut -c1-200)"
cd "$REPO"; git worktree remove --force "$work/now"
# In lane.c the rest goes to lane, so there the account has to find it.
tree old "$move^"; "$modules" --builds $builds raw > "$work/old.txt"; cd "$REPO"; tree now "$HEAD"; "$modules" --builds $builds raw > "$work/new.txt"
awk '/^# The tests of these three modules/ { skip = 1 } /^new src\/buster\/string.h/ { skip = 0 } /^new src\/tests\/test.h/ { skip = 1 } !skip' $b/tools/ci/restructure.names > "$work/names"
for name in nothing ProcmapQuery; do
    sed -E "/^(to|in) /s/ $name( |$)/\\1/" "$work/names" > "$work/without"
    "$tool" --names "$work/without" account "$work/old" "$work/old.txt" . "$work/new.txt" > "$work/out" 2>&1
    echo "$name is missing in the list: the account, exit $?: $(grep -m1 "$name" "$work/out" | cut -c1-200) $(tail -1 "$work/out")"
done
cd "$REPO"; git worktree remove --force "$work/now"; git worktree remove --force "$work/old"; rm -rf "$work"
