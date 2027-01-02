# Can the checker detect a bad answer?

A wrong reference can produce good-looking bytes. These checks cover three ways that happened in this record.

1. **The plain pair tied.** In an early replay, passing the optimizer in both slots still passed every object comparison. The strict replay now checks each executable's SHA-256. A separate behavioral check requires the direct driver to refuse `-mavx2` by name and the optimizer to accept it. [Both duplicate pairs fail](rejections.tsv) even in `rebuilt` mode.
2. **The v4 and znver5 objects tied.** The [wrong-reference experiment](wrong.tsv) requires equal full hashes and unequal target values on this pair. An explicit substitution in the candidate path now fails on `__ADX__`. Conversely, changing v3 to v2 for `object.c` alone leaves the macro unit correct and fails the whole-object comparison.
3. **Dropping PIE only at O2 looked correct.** I tested [the first checker](https://github.com/buster14a/buster-performance/commit/94db1138db71df0bde51eec08179c731726460de) with a stand-in that ignored PIE at O2. It passed `future-modes` because the search sources are macro-insensitive. The checker now also compiles a data-only probe with plain, lowercase and uppercase options at both levels. It checks the four values, `__OPTIMIZE__` and `__NO_INLINE__`. The same fault fails on `-O2 -fpie`. The historical split remains a separate test.

These are checks of the fixture itself. They confer no independent review clearance or approval for compiler work.

## Replay the candidate interface

[standin.c](standin.c) is a test double that takes only this fixture's arguments. It delegates to the frozen drivers. It uses Clang for the high-count PIE rows where only explicit values matter. It supplies test responses for the future acceptance path and never generates the reference table. Its success says nothing about a new Buster driver.

Run after the [frozen replay](REPLAY.md#replay-with-frozen-programs) in the same shell. The unmodified stand-in must pass first. Each [planted fault](faults.tsv) must then fail on the specified input for the specified reason. This checks wrong routing, level collapse, accepting PIC, undoing an undefinition, changing only target macros or only code, overflowing the synthetic line, losing an interior definition and dropping PIE at O2.

```sh
clang -std=c17 -O2 -Wall -Wextra -Werror -Wpedantic standin.c -o "$out/standin"
export PLAN_CC="$plan/buster-cc" PLAN_OPT="$plan/buster-opt" SEARCH_OPT="$now/vector/buster-opt"
unset BUSTER_FAULT
"$out/check" candidate "$out/standin" cc
"$out/check" native "$PLAN_OPT" "$out/standin" cc | cmp "$out/native.tsv" -
"$out/check" future-modes "$out/standin" "$inc" cc
count=0
while IFS=$'\t' read -r fault input text; do
    args=(candidate "$out/standin" cc)
    if test "$fault" = lose-o2-pie; then
        args=(future-modes "$out/standin" "$inc" cc)
    fi
    rc=0
    BUSTER_FAULT="$fault" "$out/check" "${args[@]}" >"$out/$fault.out" 2>"$out/$fault.err" || rc=$?
    test "$rc" = 1
    grep -Fq "FAIL [$input]" "$out/$fault.err"
    grep -Fq "$text" "$out/$fault.err"
    count=$((count+1))
done < <(tail -n +2 faults.tsv)
test "$count" = 9
```
