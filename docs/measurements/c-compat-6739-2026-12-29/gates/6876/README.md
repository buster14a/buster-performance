# nexttoward, scalbln and remquo

[7b752d947](https://github.com/buster14a/buster/commit/7b752d947c48783bf66d2fd84b8297b3bc606493)
· [16 gates](wf_gates.log) · [Hashes](binary-sha256.txt) · [First attempt](original.log).

The first run timed out during the B2 execution test at the required
120-second limit. A complete repeat with the same configuration passed
all 16 gates. The cc and opt binaries used for supplemental verification
were identical in both runs. No qualification is claimed.

| Evidence | Observed on Linux x86-64 |
| --- | --- |
| [16 focused programs](cmath99.c) | [Before](before.tsv) and [after](results.tsv) in C17 and GNU17. Both Buster drivers and strict opt improve from 0/16 to 16/16 per mode. GCC and Clang pass all 16. |
| [C17](runtime-c17.tsv) and [GNU17](runtime-gnu17.tsv) runtime | All nine calls pass in all five configurations. Both Buster drivers refer to the scalar library symbols. The optimizer lists the calls as optimized. |
| [Return types](type-gnu17.tsv) | All nine match in all five configurations. |
| [Static initializers](initializer-gnu17.tsv) | GCC accepts six pure calls. Clang and both Buster drivers reject all six. Skip the three remquo output-pointer forms. |
| [Hosted and freestanding queries](queries.tsv) | Each Buster driver advertises all nine in both modes. 167 of 183 total names in this set answer yes. The constexpr query is unavailable. |
| [Diagnostics](https://github.com/buster14a/buster-performance/tree/2d4d285679/docs/measurements/c-matrix-6739-2026-12-29/math-diagnostics) | All nine correct declarations work. All 18 wrong-arity calls are rejected per mode. Explicit conflicts and incompatible operands still need #6888 and #6889. |

The focused programs cover the long double direction, long exponents,
conversions, negative results, evaluation counts and signed quotient bits.
DeepSeek Flash jobs `261229-075338-fd34` and `261229-075414-9590`
prepared the initial signatures and separate fixture draft.

## Separate host comparison

The full project fixture passes under the required Clang procedure.
In an extra mixed comparison, the GCC-built fixture object with the
Clang-built main exited 139. The fixture has a deliberately local
`strcasecmp` object next to a builtin call of the same name.
[Object inspection](comparison.log) shows GCC relocations to local data
at the call on both the unmodified parent and candidate. The earlier
object was inspected without executing this path. This extra comparison
is excluded from the passing observations. The [isolated caller](check.c)
checks just the new function. It returned the expected result with
both GCC and Clang objects using the following commands in the source tree.

```bash
s=src/samples/compiler/values/library_builtins.c
clang -std=gnu17 -O2 -c "$OUT/check.c" -o "$OUT/check.o"
for tool in clang "$ORACLE";do
    "$tool" -std=gnu17 -O2 -c "$s" -o "$OUT/fixture.o"
    clang -no-pie "$OUT/check.o" "$OUT/fixture.o" -lm -o "$OUT/probe"
    "$OUT/probe"
done
```

## Reproduction

Run `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
using the [pinned environment](../../README.md).
The [exact module check](7b752d947-exact.log) reports the same four issues
as the parent at 5752ce0ab under #6875. The [comparison](7b752d947-combined.log)
using the table correction from #6883 reports zero. The integrated
candidate still needs its exact check, including the later #6892 change.

For the focused suite use each driver directory for NEW in turn, the pinned
GCC for ORACLE and Clang 23.1.4 on PATH. Use a fresh directory with
[cmath99.c](cmath99.c). The baseline is [5752ce0ab](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702)
with [these hashes](before-hashes.txt).

```bash
SRC=cmath99.c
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
