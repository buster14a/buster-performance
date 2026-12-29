# Review verification for the C comparison builtins

[Candidate 164e4e38a](https://github.com/buster14a/buster/commit/164e4e38a26ebf9c25b6a6e5bf934f1a6da2c93f) ·
[Full gate](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Query statuses](query-runs.tsv) · [Query deltas](changes.tsv)

All 16 gates passed on a clean export. Repeat the [original procedure](../README.md)
with this head. [180 comparisons](results.tsv) and
[90 exception checks](fenv/results.tsv) all passed again with byte-identical
tables. Repeat the query comparison from [#6757](../../6757/README.md)
with this candidate and a fresh directory. Only the six comparison names
changed in profiles with answers, relative to ddd68523f.

## Wide atomic operands

[Object relocations by function](atomic.tsv) in the two gate-built
[atomic fixture](https://github.com/buster14a/buster/blob/164e4e38a/src/samples/compiler/values/math_rel_atomic.c)
objects show 32 load calls and one store call in each, with the direct
wide load preceding the second-operand helper in `large_load_ald_seq`.
L is an `__atomic_load` call, S an `__atomic_store` call and C the
`mra_after_lhs` helper. A dash means no such call. These are counts of
static call sites. In particular a narrow inline load need not call a
helper. The gate checks counts by function and compares program results.
The normal optimizer can fall back for wide operands. Strict optimized
wide lowering is still missing.

Reproduce with `NEW` set to the retained gate output directory.

```bash
set -euo pipefail
export LC_ALL=C
printf 'driver\tfunction\tloads\tstores\tsequence\n' > atomic.tsv
for pair in cc:wf opt:opt; do
    obj="$NEW/opt_values/math_rel_atomic.${pair#*:}.o"
    objdump -dr --no-show-raw-insn "$obj" |
    awk -v t="${pair%:*}" '
        function finish() {if (n!="")print t"\t"n"\t"(l+0)"\t"(s+0)"\t"(seq==""?"-":seq)}
        / <[^>]+>:$/{finish();n=$NF;sub(/^</,"",n);sub(/>:$/,"",n);l=s=0;seq=""}
        /R_X86_64_/ && /__atomic_load-/{l++;seq=seq"L"}
        /R_X86_64_/ && /__atomic_store-/{s++;seq=seq"S"}
        /R_X86_64_/ && /mra_after_lhs-/{seq=seq"C"}
        END{finish()}
    ' >> atomic.tsv
done
```

## Binary128 and the invalid flag

[Source](quad/exceptions.c) · [42 observations](quad/results.tsv) ·
[Undefined symbols by case and compiler](quad/helpers.tsv)

The independent GNU17 control uses `__float128`. It checks the return
from clearing exceptions, evaluates a quiet NaN on either side and on
both sides, then checks the result and invalid flag. Exit 1 means setup
failed. Bits 2, 4 and 8 denote the corresponding wrong value and bit
16 a raised invalid flag.

GCC 16.2.0 at both optimization levels, buster-cc and ordinary buster-opt
passed all six. Clang 23.1.4 at both levels returned 16 for isgreater,
isgreaterequal, isless and islessequal and zero for islessgreater and
isunordered. The same link command was used throughout. For example,
the first Clang object calls `__gttf2` without `__unordtf2`. Both
Buster objects use both helpers and preserve the quiet result in this
environment. The strict optimizer refused all six. The project fixture
also checks ordered binary128 operands and mixed types.

Use the same inputs as above in a clean directory with the quad source.

```bash
SRC=exceptions.c
LAST=6
TAGS="gcc0 gcc clang0 clang cc opt strict"
MODES="gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tprecision\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
printf 'case\tdriver\tsymbol\n' > helpers.tsv
for k in $(seq 1 "$LAST"); do
    for prec in 4; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            gcc0) args=("$ORACLE" -O0) ;;
            clang0) args=(clang -O0) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode" "-DBUSTER_CASE=$k" "-DBUSTER_PRECISION=$prec")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$prec.$tag.$mode.o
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
            if [[ "$compile" == 0 ]]; then
                nm -u "$obj" | awk -v num="$k" -v tool="$tag" '{print num"\t"tool"\t"$NF}' >> helpers.tsv
            fi
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$prec" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

```
