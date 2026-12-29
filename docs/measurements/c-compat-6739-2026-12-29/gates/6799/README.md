# GNU variadic substitution and C17/C23 diagnostics

[Candidate ad6fa6382](https://github.com/buster14a/buster/commit/ad6fa63826ca67d6a5b7bd7193034316ec45fe28) ·
[All 16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt).
The local run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
on Linux x86-64. The reference compilers were GCC 16.2.0 and Clang 23.1.4.
The optimized drivers include listing and verification. Strict optimization
also requires that no fallback occur.

The separate, unmodified module check still fails on two inherited
`wf_si_is_lazy` references under [#6818](https://github.com/buster14a/buster/issues/6818).
[Actual output](original.log) · [Comparison](trial.log) with
[#6821](https://github.com/buster14a/buster/pull/6821) applied to the table
alone. The comparison has zero findings. Keep the candidate on hold until
the unmodified check succeeds on the integrated revision.

## Expansion bytes

* [20 spacing cases](spacing.c), [100 rows](spacing.tsv). Each Buster
  configuration agrees with both references in 20/20 GNU17 cases,
  up from 10/20 on the [baseline](../../controls/pp/spacing).
* [16 additional cases](delta.c), [320 rows](delta.tsv). At default
  severity both references, both drivers and strict optimization agree on
  every C17 and GNU17 byte sequence. For a fixed head with a variadic tail
  the omitted argument loses the comma and the explicitly empty argument
  retains it. An argument that expands to empty is still present.
  With no fixed parameters, cases 5 and 8 keep the comma in C17 and
  remove it in GNU17. Nested expansion in case 15 preserves that difference.
  The pedantic rows measure a different question.

## Diagnostic gap in #6835

[Eight isolated definitions](var.c) · [Candidate](var.tsv) ·
[Selector 5dbde77e6](selector.tsv). Each unit defines just one macro under
test, to keep diagnostics about GNU named parameters separate from the
other seven cases. [Reduced examples](minimal/var.c) and
[results](minimal/var.tsv) also exercise simple aggregate initializers
on the candidate and [selector](minimal/selector.tsv).

The following are case numbers diagnosed under both `-pedantic` and
`-pedantic-errors`, with the latter stopping translation. C23 and GNU23
use the selector branch only. Both Buster drivers and strict optimization
silently compile all eight cases in all tested modes on each respective
head. This is a diagnostic gap, even where expansion matches.

| Mode | GCC | Clang |
| --- | --- | --- |
| C17 | 1, 3, 6 | 1, 3, 5, 6, 8 |
| GNU17 | 6 | 1, 3, 5, 6, 7, 8 |
| C23 | 6 | 3, 5, 6, 8 |
| GNU23 | 6 | 3, 5, 6, 7, 8 |

Case 1 omits the argument and case 2 explicitly supplies an empty argument
without any GNU paste. Cases 3 through 5 paste after a fixed parameter.
Case 6 defines a named GNU variadic macro. Cases 7 and 8 paste where
the only parameter is variadic. The final field shows the first message,
so a paste diagnostic need not be the only one emitted.

## Reproduction

Set NEW to the directory containing the two Buster drivers, ORACLE to the
pinned GCC and put pinned Clang on PATH. Use a fresh directory with each
corresponding input. For selector.tsv use the selector drivers and rename
var.tsv after running. For the selector’s eight-case run add c23 and gnu23
after gnu17 in the mode loop. The three-case run uses C17 and GNU17 only.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\texit\ttext\n' > spacing.tsv
for k in $(seq 1 20); do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        esac
        rc=0
        "${args[@]}" -std=gnu17 -DBUSTER_CASE="$k" -c spacing.c -o result.o > log 2>&1 || rc=$?
        value=-
        if test "$rc" = 0; then
            objcopy -O binary --only-section=.data result.o data.bin
            value=$(tr -d '\000' < data.bin)
            test "${value:0:1}" = '['
            test "${value: -1}" = ']'
        fi
        printf '%d\t%s\t%d\t%s\n' "$k" "$tag" "$rc" "$value" >> spacing.tsv
    done
done
awk -F'\t' 'NR>1 && $2=="gcc" {printf "%2d ",$1} NR>1{printf "%-14s",$4} $2=="strict"{print ""}' spacing.tsv
```

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tseverity\texit\ttext\tfirst_message\n' > delta.tsv
for k in $(seq 1 16); do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in default pedantic-errors; do
                args2=("-std=$mode" "-DBUSTER_CASE=$k")
                if test "$severity" != default;then args2+=(-pedantic-errors); fi
                rc=0
                obj=$k.$tag.$mode.$severity.o
                "${args[@]}" "${args2[@]}" -c delta.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
                v=-
                if test "$rc" = 0; then
                    objcopy -O binary --only-section=.data "$obj" data.bin
                    v=$(tr -d '\000' < data.bin)
                    test "${v:0:1}" = '['
                    test "${v: -1}" = ']'
                else
                    test ! -f "$obj"
                fi
                msg=$(head -1 "$obj.log" | tr '\t' ' ')
                printf '%d\t%s\t%s\t%s\t%d\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" "$v" "${msg:--}" >> delta.tsv
            done
        done
    done
done
wc -l delta.tsv
```

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tseverity\texit\ttext\tfirst_message\n' > var.tsv
for k in $(seq 1 8); do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in default pedantic pedantic-errors; do
                args2=("-std=$mode" "-DBUSTER_CASE=$k")
                if test "$severity" != default;then args2+=("-$severity"); fi
                rc=0
                obj=$k.$tag.$mode.$severity.o
                "${args[@]}" "${args2[@]}" -c var.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
                v=-
                if test "$rc" = 0; then
                    objcopy -O binary --only-section=.data "$obj" data.bin
                    v=$(tr -d '\000' < data.bin)
                    test "${v:0:1}" = '['
                    test "${v: -1}" = ']'
                else
                    test ! -f "$obj"
                fi
                msg=$(head -1 "$obj.log" | tr '\t' ' ')
                printf '%d\t%s\t%s\t%s\t%d\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" "$v" "${msg:--}" >> var.tsv
            done
        done
    done
done
wc -l var.tsv
```

From minimal with its separate var.c input use the following loop.

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tseverity\texit\ttext\tfirst_message\n' > var.tsv
for k in $(seq 1 3); do
    for tag in gcc clang cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-list --opt-strict --opt-verify) ;;
        esac
        for mode in c17 gnu17; do
            for severity in default pedantic pedantic-errors; do
                args2=("-std=$mode" "-DBUSTER_CASE=$k")
                if test "$severity" != default;then args2+=("-$severity"); fi
                rc=0
                obj=$k.$tag.$mode.$severity.o
                "${args[@]}" "${args2[@]}" -c var.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
                v=-
                if test "$rc" = 0; then
                    test -s "$obj"
                else
                    test ! -f "$obj"
                fi
                msg=$(head -1 "$obj.log" | tr '\t' ' ')
                printf '%d\t%s\t%s\t%s\t%d\t%s\t%s\n' "$k" "$tag" "$mode" "$severity" "$rc" "$v" "${msg:--}" >> var.tsv
            done
        done
    done
done
wc -l var.tsv
```
