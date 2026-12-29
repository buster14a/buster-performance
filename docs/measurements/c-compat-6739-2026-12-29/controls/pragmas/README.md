# Pack, macro state and weak alias pragmas

[Source](pragmas.c) · [120 results](results.tsv) ·
[Reductions](small/reduced.c) · [External caller](small/use.c) ·
[40 results](small/results.tsv)

Each control was run under C17 with pedantic errors and under GNU17.
At [ddd68523f](../../README.md), buster-cc, buster-opt and strict
optimization agree on all statuses. In each mode and configuration
eight programs pass, one returns a wrong layout result, and three
are refused. GCC 16.2.0 passes all twelve. Clang 23.1.4 passes the
first ten and rejects the two weak declarations in this particular
form.

| Cases | Effect | Buster |
| --- | --- | --- |
| 1–2 | One or two pack pushes with matching pops | passed |
| 3 | Named pack pop skips another frame | wrong result |
| 4–5 | Reset by pack() and block-scope push/pop | passed |
| 6–8 | Redefinition, nesting, undefined name on push_macro/pop_macro | passed |
| 9 | Macro-produced pack operator | passed |
| 10 | Macro-produced push_macro and pop_macro | refused |
| 11–12 | Function and object alias by pragma weak | refused |

Cases 11 and 12 declare the alias before the pragma. GCC accepts these
declarations. Clang introduces its own declarations and diagnoses the
references. The reduced tests omit the explicit alias declaration from
the defining unit and use a separate caller. Both references then pass
both cases. Their ELF objects define a weak function and a weak object
in the same sections as their respective targets. Buster rejects the
pragma on both reduced definitions.

The reductions reproduce the layout error
([#6809](https://github.com/buster14a/buster/issues/6809)),
macro-state refusal ([#6810](https://github.com/buster14a/buster/issues/6810))
and weak-alias refusal ([#6811](https://github.com/buster14a/buster/issues/6811)).
The twelve-case fixture started in DeepSeek job `261229-030116-66ee`.

## Reproduce

Use the [baseline build](../../README.md) directory as `NEW`, the pinned
GCC executable in `ORACLE` and pinned Clang on PATH. Use a fresh directory
for each block, with the corresponding source files. For the two weak
cases, inspect the objects with `readelf -Ws`.

```bash
SRC=pragmas.c
LAST=12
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

```bash
SRC=reduced.c
LAST=4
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
                links=()
                if test "$k" -ge 3; then
                    clang -std=c17 "-DBUSTER_CASE=$k" -c use.c -o use.o
                    links+=(use.o)
                fi
                link=0
                clang -no-pie "$obj" "${links[@]}" -o sample 2>> "$obj.log" || link=$?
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
