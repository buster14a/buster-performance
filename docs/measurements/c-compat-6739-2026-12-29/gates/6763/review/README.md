# C23 auto review controls at 72edb4ba1

The [independent review](https://github.com/buster14a/buster/pull/6828#issuecomment-8173623435)
identified five categories of additional cases. These probes test a subset.
[Driver builds](../binary-sha256.txt) · [Earlier positive set](../README.md).

| Case | Expected | buster-cc | buster-opt | Strict optimization |
| --- | --- | --- | --- | --- |
| [C23 / GNU23](autovla/autovla.c) 1 to 4 | Evaluate a live VLA bound once, skip three unused bounds | wrong values | wrong values | rejected |
| 5 | Saved array extent after n changes | pass | pass | rejected |
| 6 to 8 | Prototype parameter allowed to share the inferred name | rejected | rejected | rejected |
| 9 to 12 | Calls through void function pointers and volatile pointers or arrays | pass | pass | pass |
| [GNU23](autognu/autognu.c) 1 | Single evaluation inside statement expression | wrong value | wrong value | rejected |
| 2 to 3 | Later declarations after sizeof of a statement expression | rejected | pass | pass |
| 4 to 5 | Inner for variable and typedef shadowing | rejected | rejected | rejected |
| [Negative](autonegs/autonegs.c) 1 to 3 | Diagnose auto parameters on unused declarations | accepted | accepted | accepted |
| 4 | Diagnose restrict on a function pointer | accepted | accepted | accepted |
| 5 to 6 | Diagnose self-initialization | diagnosed | diagnosed | diagnosed |

GCC 16.2.0 and Clang 23.1.4 pass all positive forms in the modes
shown and diagnose all six negative forms in both modes. Normal optimization
can fall back to the unoptimized function. A wrong result in that configuration
does not by itself establish the cause in the optimizer. Observed values in
cases 9 to 12 do not prove that the correct volatile or atomic qualifiers
are recorded in optimizer metadata. Also inspect that representation and
the preamble cache resets before reconsidering clearance.

[120 C23 and GNU23 observations](autovla/results.tsv) ·
[25 GNU23 observations](autognu/results.tsv) ·
[60 compile-only observations](autonegs/results.tsv)

Repeat the [parent loop](../README.md) with the matching source in each
fresh directory and the variables below.

```bash
SRC=autovla.c
LAST=12
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
```

```bash
SRC=autognu.c
LAST=5
TAGS="gcc clang cc opt strict"
MODES="gnu23"
```

Compile the negative forms without linking or executing.

```bash
SRC=autonegs.c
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
