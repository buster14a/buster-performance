# C23 review reproductions

These 740 observations supplement the reviews for
[#6874](https://github.com/buster14a/buster/pull/6874)
and [#6859](https://github.com/buster14a/buster/pull/6859).
The compile, link and exit status columns agree between C23 with pedantic
errors and GNU23 for each driver in these tests. The tables retain both
modes separately, with the original diagnostics.

## Macro tokens

[13d1e4529](https://github.com/buster14a/buster/commit/13d1e452943100618bf1fe7fb5439263f2245e36)
· [Hashes](13d1e4529.txt).

* [Round trips](cmreview/cmreview.c) · [160 results](cmreview/results.tsv).
  Cases 1–3 and 16 use a character containing a hash mark. Cases 4–6 put a
  character next to a number before a multiline comment. Both Buster
  drivers reject all seven. In 7–11 both produce the wrong spelling when
  stringizing. Cases 12–15 pass. GCC and Clang pass all 16.
* [Invalid definitions](cmhashneg/cmhashneg.c) · [60 translations](cmhashneg/results.tsv).
  GCC and Clang diagnose all six. Buster accepts all six, even with
  fallback disabled. These inputs are never linked or executed.

## Variable sizes and effects

[6daeee1d0](https://github.com/buster14a/buster/commit/6daeee1d0fcaaeb3742699a965ad7f87d5a98784)
· [Hashes](6daeee1d0.txt).
For the comparison at
[5dbde77e6](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
· [Hashes](5dbde77e6.txt), use `__typeof__` for both keyword forms.
This checks the shared path. It cannot test qualifier removal.

| Source and result at 6daeee1d0 | Comparison with GNU spelling at 5dbde77e6 | Expected exit status |
| --- | --- | --- |
| [Public stdarg](tyvm2/tyvm2.c) · [results](tyvm2/results.tsv) | [Source](tyvm2gnu/tyvm2gnu.c) · [results](tyvm2gnu/results.tsv) | 1 in 1–7 and 10, 0 in 8–9 |
| [Direct va builtins](tydirect/tydirect.c) · [results](tydirect/results.tsv) | [Source](tydirectgnu/tydirectgnu.c) · [results](tydirectgnu/results.tsv) | 1 in 1–7 and 10, 0 in 8–9 |
| [Separate sizeof functions](tysize/tysize.c) · [results](tysize/results.tsv) | [Source](tysizegnu/tysizegnu.c) · [results](tysizegnu/results.tsv) | 0 in all six |

For the first two suites the return value records the number of
increments. A bad size or unexpected pointer adds 10. The sizeof
expressions refer to an actual array of the measured size, with a
separate statement before reading a modified counter.

* In cases 1 and 2, the atomic pointer cast and compound literal, GCC
  returns 1 and Clang rejects both. Buster refused both at 5dbde77e6.
  Both ordinary Buster drivers now return 0 at 6daeee1d0.
* In cases 3 and 4 the public header first needs the C23 va_start
  implementation (#6768). Direct builtins isolate va_arg from that
  dependency. GCC and Clang return 1, both Buster drivers at 6daeee1d0
  return 0. The earlier parent refuses these.
* In 5–10 all ordinary drivers give the expected result. The separate
  sizeof suite also gives the expected answers. Optimization listings
  show fallback for the dynamic measurements. Strict opt refuses them.
  The reported B1 wrong value was not reproduced in these valid forms.
  Only case 6 of the separate suite, a constant size, optimizes strictly.

A refusal receives no implementation credit. Check both regular and
strict optimized behavior again after integrating T2 from #6694 and the
review fixes. No change to a project expectation follows from this report.

## Reproduction

Use the [pinned environment](../README.md) with NEW set to the driver
directory for each indicated revision and ORACLE to GCC. Use a fresh
directory and the corresponding basename in SRC. LAST is 16 for cmreview,
10 for tyvm2 and tydirect and 6 for tysize and their respective variants.

```bash
SRC=cmreview.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```

For invalid definitions use only the compilation harness.

```bash
SRC=cmhashneg.c
LAST=6
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
