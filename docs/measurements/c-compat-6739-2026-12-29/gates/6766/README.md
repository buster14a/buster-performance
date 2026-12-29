# Digit separators in C23 preprocessing numbers and constants

[Candidate 13d1e4529](https://github.com/buster14a/buster/commit/13d1e452943100618bf1fe7fb5439263f2245e36)
· [Gate](wf_gates.log) · [Driver hashes](binary-sha256.txt) ·
[Selector base](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6)

The 16 gates passed for this head. The comparison target was Linux
x86-64. The reference compilers were GCC 16.2.0 and Clang 23.1.4.
Each table separates both Buster drivers and the strict optimizer.
The ISO modes use pedantic errors. The GNU modes keep their default
diagnostic policy.

* All [160 results](results.tsv) for [16 programs](cdigit.c)
  pass. These include binary, octal, decimal, hexadecimal, unsigned,
  long, floating, exponent, type, macro, conditional and spelling checks.
  The original control source is from DeepSeek Flash job 261229-035946-baba.
* The [edition suite](edition/results.tsv) now passes 6/24 in C23 and
  7/24 in GNU23 in each Buster configuration. Case 10 is the new passing
  case. Compare with [the 24 cases](edition/edition.c) and the
  [selector baseline](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6).
  Other keyword and declaration slices remain separate.
* The [480 compilation records](translation/results.tsv) give identical
  exit classifications for all five compilers or configurations.
  This compares acceptance, not diagnostic wording. Trailing diagnostic padding is omitted. Individual inputs
  avoid detecting malformed numbers in other conditional branches.
  The translation-only cases were never linked or executed.

| Files under translation | C17 and GNU17 | C23 and GNU23 |
| --- | --- | --- |
| 1–8, separated numbers, conditional and paste | reject | accept |
| 9–18, misplaced separators | reject | reject |
| 19, spliced separator | reject | accept |
| 20–21, ordinary character constants | accept | accept |
| 22–23, stringized and omitted argument | accept | accept |
| 24, macro arguments containing numbers and a character | reject | accept |

## Reproduce

Use the [pinned build and setup](../../../README.md). Point `NEW`
at the gate binaries. Run in fresh directories with copies of the
C inputs, including the edition directory and translation subdirectory.
For each block keep only its own results in the current directory.

```bash
SRC=cdigit.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
if [[ -f edition.c ]];then SRC=edition.c; LAST=24; fi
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

From the translation subdirectory run this block instead.

```bash
LAST=24
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17 c23 gnu23"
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
            "${args[@]}" "${flags[@]}" -c "$k.c" -o "$obj" > "$obj.log" 2>&1 || compile=$?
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
sed -i 's/  *$//' results.tsv
```
