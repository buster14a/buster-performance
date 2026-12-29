# Sequencing, enum constants, conversions, numbers and identifiers

[Selector source](https://github.com/buster14a/buster/commit/0bbee437848108b0f3b250adde99035ecbfb3c15)
· [Driver hashes and full gates](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378)
· [Pinned toolchains and environment](../README.md).

Each of the eight files supplies 16 examples, built separately in its
ISO mode with pedantic errors and in its GNU mode. Within each mode
the five configurations are GCC 16.2.0, Clang 23.1.4, buster-cc,
buster-opt -O2 with verification and its strict optimization variant.
1,280 observations total. The worker IDs identify the initial drafts
by DeepSeek V4.1 Flash. The coordinator reviewed the sources and ran
the comparisons on Linux x86-64.

| Source | Cases and results | Modes | Worker |
|---|---:|---|---|
| [cseq90](cseq90/cseq90.c) | [16](cseq90/results.tsv) | c90 gnu90 | 261229-095136-c232 |
| [cflex99](cflex99/cflex99.c) | [16](cflex99/results.tsv) | c99 gnu99 | 261229-095143-9866 |
| [cgencvt11](cgencvt11/cgencvt11.c) | [16](cgencvt11/results.tsv) | c11 gnu11 | 261229-095150-5d69 |
| [cucn23](cucn23/cucn23.c) | [16](cucn23/results.tsv) | c23 gnu23 | 261229-095156-c7bc |
| [cfuncname99](cfuncname99/cfuncname99.c) | [16](cfuncname99/results.tsv) | c99 gnu99 | 261229-100800-6a31 |
| [cenum90](cenum90/cenum90.c) | [16](cenum90/results.tsv) | c90 gnu90 | 261229-101603-a8c3 |
| [cbitops99](cbitops99/cbitops99.c) | [16](cbitops99/results.tsv) | c99 gnu99 | 261229-101607-0b0f |
| [cfparith99](cfparith99/cfparith99.c) | [16](cfparith99/results.tsv) | c99 gnu99 | 261229-102252-9637 |

Both reference compilers pass all 128 examples in each mode family.
All three Buster configurations pass 112 in each. The successes cover
sequence points, short circuiting, enumerators, allocated flexible
arrays, bit operations, hexadecimal floating-point literals, the
predefined function name array and C11 generic selections.
The floating cases depend on the target representation. The flexible
array examples use the host allocator. Neither group demonstrates
cross-target ABI compatibility.

All 16 mixed raw and escaped identifier cases in cucn23 fail on Buster
in each mode. The first, for example, updates the same object using
both spellings of its name. Literal escapes do not demonstrate this
translation behavior. Track identifier handling, macro and pasted
identifier spelling and normalization in [#5915](https://github.com/buster14a/buster/issues/5915).
Repeat on its implementation branch. No support credit for a refusal.

## Reproduction

Copy one source into a fresh directory, set SRC to its file name and
MODES to the space-separated pair in the table. Set NEW to the absolute
driver directory and ORACLE to GCC. Use Clang 23.1.4 on PATH.

```bash
LAST=16
TAGS="gcc clang cc opt strict"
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
