# GNU __alignof spelling

[Patch](https://github.com/buster14a/buster/commit/576531445ec9d7b05525f444ff778b1d6b753f0e)
· [16 gates](wf_gates.log) · [Candidate hashes](binary-sha256.txt)
· [Comparison build](main-sha256.txt) · [Reference compilers](../../README.md).

The new spelling uses the same keyword as `__alignof__`. The table of fixed
identifiers is unchanged. The Linux x86-64 runs use C99 and C17 with
`-pedantic-errors`, GNU99 and GNU17. Inputs include types, objects, arrays,
an unevaluated increment, an aligned typedef, a field and a packed object.
Each group checks GCC 16.2.0, Clang 23.1.4, both Buster drivers and the
optimizer again without fallback.

| Fixture | Main 5752ce0ab, per Buster configuration per mode | 576531445 |
| --- | --- | --- |
| [16 types and expressions](calias/calias.c) | [0/16](calias/main-5752.tsv) | [16/16](calias/results.tsv) |
| [8 macro and token controls](aliaspp/aliaspp.c) | [3/8](aliaspp/main-5752.tsv) | [8/8](aliaspp/results.tsv) |

Both references pass all 24 cases in all four modes. The 960 observations
include 480 from a [separate main build](https://github.com/buster14a/buster/commit/5752ce0abef52f8c0fc373474ddd4a66a6db0702).
Main already passes 1, 6 and 7 of the macro controls by replacing or
stringizing the token. The revision now also handles undefinition, token
pasting and a wrapper that passes the keyword as an argument. DeepSeek Flash
jobs 261229-065528-6ba5 and 261229-070346-b8ef provided the initial change
and focused fixture respectively.

The candidate predates #6665. Its [unmodified module check](modules/576531445-original.log)
still has the four base issues #6818 and #6855. [Comparing both corrections](modules/576531445-both.log)
removes all four. Independently, the unmodified checker has [zero findings](modules/576531445-merged.log)
on the [local merge tree](modules/576531445-merged.tree) with #6883
(`git merge-tree --write-tree 576531445 2b35bf747`), which includes current
main and its separate statement-walk hook. Recheck on final integration.

## Reproduction

Run `wf_gates --require-qemu --arch vector --inputs "$INPUTS"` on the patch.
For the comparison use the two compiler builds as in the
[separate main run](https://github.com/buster14a/buster-performance/tree/dadfa01207/docs/measurements/c-matrix-6739-2026-12-29/header-types).
Set NEW to the applicable build and ORACLE to GCC. Use a fresh directory
with the selected source. For the second set use `SRC=aliaspp.c` and `LAST=8`.

```bash
SRC=calias.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c99 gnu99 c17 gnu17"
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
