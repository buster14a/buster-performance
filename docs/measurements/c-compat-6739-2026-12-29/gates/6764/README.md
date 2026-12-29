# C23 keyword spellings on the selector branch

[Head b3af29a8f](https://github.com/buster14a/buster/commit/b3af29a8f95ddc9fb0a5839bcbce1b10beccbe68) ·
[Selector parent 5dbde77e6](../6740/review-5dbde77e6/README.md) ·
[All 16 gates](wf_gates.log) · [Binary hashes](binary-sha256.txt)

Use `wf_gates --require-qemu --arch vector --inputs "$INPUTS"` with the
[record's pins](../../README.md). These observations apply to the selector and
the keyword slice alone. They exclude the separate inferred-object PR #6828.

## Positive controls

* [16 cases](ckey.c) · [160 results](results.tsv). The cases cover bool
  conversions, types and values of true and false, preprocessor conditions,
  macro identity, alignas, alignof, thread_local, static_assert, and two
  no-parameter declarator forms. Every case passed with both references,
  both drivers and strict optimization in C23 and GNU23. The no-parameter
  calls are positive controls only. They do not prove diagnostics for
  arguments supplied to an empty parameter list.
* [Edition sample](edition/edition.c) · [240 results](edition/results.tsv)
  · [Clause map](../../standards/controls.tsv). GCC 16.2.0 and Clang
  23.1.4 pass all 24 in both modes. Each Buster configuration passes
  cases 1 to 6, 9, 17 to 20 and 23 in C23 with pedantic errors, plus
  case 14 in GNU23. Other C23 work is still open.
* [16 bit utility cases](stdbit/cstdbit.c) · [160 results](stdbit/results.tsv).
  All passed. The [70-signature suite](../../controls/headers/README.md)
  also passed, across ten hosted and ten freestanding builds. All six
  type, address and value checks pass in each of the 1,400 rows.
  [Hashes](stdbit/sha256.txt) match the published [data](../../controls/headers/api)
  byte for byte. Repeat those commands with the drivers at this head.

## Preprocessing token accounting

At 9ac1e50e8 both drivers produced the right diagnostic for two
cases of `&&&` still marked as known failures, so the gate failed.
In `a &&& 2` maximal munch gives `a && (&2)`. The address operand is
an integer constant. The same applies with the operator from a macro
body. This head removes just those stale expectations. It keeps both
inputs, the frozen answers and the separate `++=` entry.

Repeat `wf_gates --fixture pptok "$NEW/$driver" clang` for each
driver in the source root. The full 226 by 45 set has 9,863 matching
both oracles, 263 matching one where they differ and 44 remaining
known failures on both drivers. Neither row counts a known failure as
a success. [cc before](pptok/buster-cc.previous.log) ·
[opt before](pptok/buster-opt.previous.log) · [cc after](pptok/buster-cc.log)
· [opt after](pptok/buster-opt.log).

## Reproduce the three standalone sets

For each set, use its own fresh directory with the source file, set NEW
to the candidate driver directory, set ORACLE to GCC 16.2.0 and put
Clang 23.1.4 on PATH. Select one of these three parameter blocks.

```bash
SRC=ckey.c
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
SRC=cstdbit.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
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
