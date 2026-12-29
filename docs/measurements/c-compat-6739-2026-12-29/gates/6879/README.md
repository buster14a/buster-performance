# Round to nearest, ties to even

[5bf42bdf4](https://github.com/buster14a/buster/commit/5bf42bdf42cc35634e21995a66b931dfe75af998)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [#6879](https://github.com/buster14a/buster/issues/6879).

The C23 comparison text N3220 covers the operation in 7.12.9.8 and
the IEC 60559 cases in F.10.6.8. The prefixed spellings also work in
C17 with pedantic errors and GNU17. These runs use the Linux x86-64 libm.
Decimal formats and public header declarations are outside this change.

| Control | Observed in each mode |
| --- | --- |
| [16 programs](cround.c), [before](before.tsv) and [after](results.tsv) | Both drivers improve from 0/16 to 16/16, including positive and negative ties under all four rounding directions. GCC and Clang pass 16/16. Strict optimization passes 15/16. Case 13 uses signbit and needs fallback. |
| [18 edge cases](roundflags/roundflags.c), [results](roundflags/results.tsv) | Both Buster drivers and Clang pass 18/18. Strict opt passes 12/18, refusing the six signbit cases. For both infinities, a quiet NaN, negative zero, −0.25 and 3.5, all completed calls return the expected value. GCC raises FE_INEXACT for the last two long double values. |
| [C17](runtime-c17.tsv) and [GNU17](runtime-gnu17.tsv) calls | All three pass in all five configurations. Optimized Buster objects call roundeven, roundevenf and roundevenl. |
| [GNU17 return types](type-gnu17.tsv) | All three agree with the [declared signatures](selected.tsv) in all five configurations. |
| [GNU17 file initializers](initializer-gnu17.tsv) | GCC accepts all three, Clang and both Buster drivers refuse all three. No folding credit. |
| [Feature queries](queries.tsv) | Both Buster drivers advertise all three, 161/183 in total, hosted and freestanding. A positive feature query does not ensure the target library is linked. The constant evaluation query is absent. |
| [15 translation-only cases](mathdecl6879/mathdecl6879.c), [results](mathdecl6879/results.tsv) | Each group tests the right prototype, too few arguments, too many, a conflicting declaration and a struct argument. All agree on the first three. Clang rejects all three conflicts, GCC warns and Buster accepts silently. Both Buster drivers accept a struct in place of long double. Strict opt refuses that function. See #6888 and #6889. |

In the edge cases exit bits 1, 2, 4 and 8 indicate failure to clear
exceptions, wrong value, FE_INVALID and FE_INEXACT respectively. The
GCC difference is a measured flag difference. The value results stand
independently. The [Clang -O0](round-0.out) and [Clang -O2](round-2.out)
project outputs match in the additional host check, including the sign of
zero. DeepSeek Flash jobs `261229-081206-f704` and `261229-081207-fd46`
prepared the initial signatures and separate focused fixture draft.

## Reproduction

Run `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
using the [pinned environment](../../README.md).
The [exact module check](5bf42bdf4-exact.log) reports the same four issues
as the parent at 5752ce0ab under #6875. The [comparison](5bf42bdf4-combined.log)
using the table correction from #6883 reports zero. The integrated
candidate still needs its exact check, including the later #6892 change.

For the focused suite use each driver directory for NEW in turn, the pinned
GCC for ORACLE and Clang 23.1.4 on PATH. Use a fresh directory with
[cround.c](cround.c). The baseline is [5752ce0ab](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
with [these hashes](before-hashes.txt).

```bash
SRC=cround.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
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
                clang -no-pie "$obj" -lm -o sample 2>> "$obj.log" || link=$?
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

Use the [183-name sources and procedure](https://github.com/buster14a/buster-performance/tree/dd6d733802/docs/measurements/c-matrix-6739-2026-12-29/mathfn)
for the separate call, type, initializer and query files.
Set NEW to the candidate directory. Replace the loop input
`done <cases.tsv` in the three-form test with `done <selected.tsv`
using the local [selection](selected.tsv). Keep the full
`cases.tsv` as input to the query generator.

For the edge cases use the same focused harness with SRC=roundflags.c
and LAST=18 from the roundflags directory. For the translation-only cases
use a fresh directory with mathdecl6879.c.

```bash
SRC=mathdecl6879.c
LAST=15
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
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

For the additional host check use a fresh WORK directory in the same
environment. Run from the commit above.

```bash
set -euo pipefail
export LC_ALL=C
s=src/samples/compiler/values/library_builtins
dir="$WORK/lb-6879"
mkdir -p "$dir"
clang -std=gnu17 -O0 -c "$s"_main.c -o "$dir/main.o"
for opt in 0 2;do
   clang -std=gnu17 -O"$opt" -c "$s".c -o "$dir/clang-$opt.o"
   clang -no-pie "$dir/main.o" "$dir/clang-$opt.o" -lm -o "$dir/test-$opt"
   timeout 5 "$dir/test-$opt" > "$dir/clang-$opt.out"
   grep '^roundeven ' "$dir/clang-$opt.out"|tee "$dir/round-$opt.out"
done
cmp "$dir/round-0.out" "$dir/round-2.out"
```
