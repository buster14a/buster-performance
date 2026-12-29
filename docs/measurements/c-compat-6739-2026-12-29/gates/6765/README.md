# C23 typeof and typeof_unqual

[Candidate 4a62f705c](https://github.com/buster14a/buster/commit/4a62f705cd19e0b94f16274a9b2626157f1692f5)
· [Selector parent](../6740/review-5dbde77e6/README.md)
· [16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt).
The local run used `wf_gates --require-qemu --arch vector --inputs "$INPUTS"`
with the [pinned compilers](../../README.md) on Linux x86-64.

## Results

* [16 cases](ctypeof.c) · [160 results](results.tsv). Both reference compilers,
  both drivers and strict optimization pass every C23 and GNU23 case. These check
  expression and type-name forms, scalar qualifiers, pointers, top-level
  atomicity, arrays and function types. The initial focused fixture came from
  DeepSeek Flash job 261229-034244-1d2d.
* [Edition sample](edition/edition.c) · [240 results](edition/results.tsv)
  · [Clause map](../../standards/controls.tsv). GCC 16.2.0 and Clang 23.1.4
  pass all cases in both modes. The three Buster configurations each pass
  cases 9, 14, 15, 17, 18, 19 and 23 in both modes. This branch covers the
  selector and typeof work only.
* [GNU17 macro rescans](macrobranches/macrobranches.c) · [75 values](macrobranches/results.tsv).
  The return codes are observed integers. All configurations produce
  7, 7, 7, 8, 7, 8, 9, 10, 7 for cases 7–15, including macro replacements
  that shadow typeof. Cases 2–5 still expose #6634. Both Buster drivers
  return 0 after a forwarded and discarded counter, both references return 1.
  All six status and identity columns match the [earlier run](../6798/macrobranches/results.tsv).

## Semantic accounting

The first run at 22ec01d0f stopped on eight previously failing cases
that now match. [The follow-up](https://github.com/buster14a/buster/commit/4a62f705cd19e0b94f16274a9b2626157f1692f5)
changes only `sema/known.tsv`. The inputs, selected cells, expected answers,
optimizer exceptions and all remaining failure entries are unchanged.
One invalid declarator and six bit-field typeof uses now receive the
expected diagnostics. These are negative controls. The pointer-to-VLA sizeof
control now gives the expected non-evaluation. The separate VLA operand
case remains tracked by #6227. Both drivers still run 23,176 semantic cells.
There are 6,591 known failures with buster-cc and 6,561 with buster-opt.
Rerun the whole census after integrating newer main and reconcile changes
to the same rows with #6694 and #6712.

## Reproduction

In a fresh copy of the corresponding directory, set `NEW` to the gate
binary directory, `ORACLE` to pinned GCC, and put pinned Clang first in PATH.
Choose one setup block, then run the common loop.

```bash
SRC=ctypeof.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
```

```bash
SRC=edition.c
LAST=24
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
```

```bash
SRC=macrobranches.c
LAST=15
TAGS="gcc clang cc opt strict"
MODES="gnu17"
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
