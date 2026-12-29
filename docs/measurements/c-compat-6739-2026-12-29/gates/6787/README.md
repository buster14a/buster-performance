# SSE2 scalar counts on packed 32-bit lanes

[Candidate c84bdfc8e](https://github.com/buster14a/buster/commit/c84bdfc8e1049a82c5363b5971f5814abd466111) ·
[16 passing gates](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Builtin query runs](query-runs.tsv) · [Query changes](changes.tsv)

On the default Linux x86-64 target, all three new operations use SSE2.
Each takes a 16-byte vector of four signed ints and an int, and returns
the same vector type. All three are newly reported in the
[8,491-name probe](../../inventory/README.md) for the available ISO
and GNU profiles. No other name changed.

| Case | Header interface | Builtin | Instruction | Result when the unsigned count exceeds 31 |
| ---: | --- | --- | --- | --- |
| 13 | `_mm_slli_epi32` | `__builtin_ia32_pslldi128` | PSLLD | zero |
| 14 | `_mm_srai_epi32` | `__builtin_ia32_psradi128` | PSRAD | sign fill |
| 15 | `_mm_srli_epi32` | `__builtin_ia32_psrldi128` | PSRLD | zero |

Repeat the [24-case header control](../../headers/sse/README.md)
with NEW set to the candidate directory. The [120 rows](results.tsv)
are all successful including strict optimization. The [object scan](lowering.tsv)
records the expected instructions in the three Buster configurations
on these cases. No undefined symbol appeared in any of the 120 objects.
Run the scans on a fresh directory with [sse.c](sse.c).

## Runtime and initializer controls

[Input](counts/shift.c) · [90 observations](counts/results.tsv)

Each program checks four lanes with 12 counts ranging from `INT_MIN`
to `INT_MAX`, including 31, 32, 33, 255, 256 and 257. The oracle uses
only defined unsigned C shifts. Form 1 tests variable counts and single
evaluation of the input and count, form 2 supplies constant counts
with a volatile input, and form 3 requires a static initializer.
Operation order here is left, logical right and arithmetic right.

Both references, both Buster drivers and strict optimization pass
all 60 runtime translations and executions in C17 with pedantic errors
and GNU17. In the static form Clang and all Buster configurations
also pass 24 cases. GCC 16.2.0 rejects all six with a nonconstant
initializer diagnostic. The outcome records this compiler difference.
No result here covers other lane widths or a target without SSE2.

Run with the [pinned tools](../../README.md) and NEW as above, in
a fresh directory containing shift.c.

```bash
SRC=shift.c
LAST=3
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tform\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for form in 1 2 3; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DFORM=$form" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$form.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$form" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done
```
