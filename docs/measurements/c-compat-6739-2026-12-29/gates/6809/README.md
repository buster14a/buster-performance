# Labeled pack stacks

[Head 39e0ef642](https://github.com/buster14a/buster/commit/39e0ef642b4b7eaed379a4787554f660aa170927)
· [16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt).
The local run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
with the [pinned compilers](../../README.md) on Linux x86-64.

The separate, unmodified module check still fails on two inherited
`wf_si_is_lazy` references under [#6818](https://github.com/buster14a/buster/issues/6818).
[Actual output](original.log) · [Comparison](trial.log) with
[#6821](https://github.com/buster14a/buster/pull/6821) applied to the table
alone. The comparison has zero findings. Keep the candidate on hold until
the unmodified check succeeds on the integrated revision.

## Results

* [16 layout probes](cpack/cpack.c) · [selector results](cpack/selector.tsv)
  · [candidate](cpack/results.tsv). At [5dbde77e6](../6740/review-5dbde77e6)
  cases 4 and 14 return a wrong result in C17 with pedantic errors and GNU17
  in both drivers and strict optimization. The candidate passes all 16
  per mode, matching GCC 16.2.0 and Clang 23.1.4. The selector is a separate
  comparison build. It is not a dependency of the pack change.
* [12 pragma controls](pragmas/pragmas.c) · [candidate](pragmas/results.tsv).
  The wrong layout in case 3 on [the original baseline](../../controls/pragmas)
  is fixed in each Buster configuration. Cases 1 through 9 now pass. The
  six driver and mode combinations still reject the macro save in case 10
  and weak aliases in 11 and 12. See #6810 and #6811.
* [16 macro controls](cmacros/cmacros.c) · [candidate](cmacros/results.tsv).
  Direct push and pop still work in all ten tested forms. The six cases
  using the pragma operator still fail as in [the selector](../../controls/selector).

## Reproduction

In a fresh directory per set, use the matching source above. Set NEW
to the candidate binaries, ORACLE to GCC 16.2.0 and place Clang 23.1.4
on PATH. Repeat the first set with the selector drivers to reproduce
selector.tsv. Choose one parameter block before the common loop.

```bash
SRC=cpack.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
```

```bash
SRC=pragmas.c
LAST=12
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
```

```bash
SRC=cmacros.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
```

```bash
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
