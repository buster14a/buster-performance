set -euo pipefail
export LC_ALL=C
cd /workspace/c2-work/initial
ref=references/case_range
clang -std=gnu17 -O0 -Wall -Wextra -Werror -pedantic -c /workspace/c2-performance/docs/measurements/wavefront-c2-5715-2026-12-27/spill.c -o "$ref/spill.o"
for test in wf clang gcc-excerpt F1; do
    obj=base/objects/case_range-$test.o
    if test "$test" = gcc-excerpt; then obj=$ref/gcc-excerpt.o; fi
    if test "$test" = F1; then obj=F1/objects/case_range-wf.o; fi
    clang "$ref/spill.o" "$obj" -o "$ref/spill-$test"
    rc=0
    timeout 10 "$ref/spill-$test" > "$ref/spill-$test.out" || rc=$?
    printf '%s %s ' "$test" "$rc"
    cat "$ref/spill-$test.out"
    if test "$test" = F1; then
        test "$rc" = 1 && grep -q 'deepest_change=400 changed_beyond_192=4 word_at_400=00000003' "$ref/spill-$test.out"
    else
        test "$rc" = 0
    fi
done
