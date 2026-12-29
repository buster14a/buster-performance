# Selector review at 5dbde77e6

[Candidate](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830) ·
[16 passing gates](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Profile data](dialects.tsv) · [Edition cases](results.tsv)

Repeat the [original procedure](../README.md) with the new source.
Both drivers still match all 60 measured profiles through C23 and
the macro table is byte-identical to the original. The four experimental
C2y profiles per driver still fail. The candidate hashes the contents
of the command-line definitions and undefinitions in the predefine and
preamble keys. The driver tests include reuse with mutated input buffers.
[Retained test lines](cache-tests.log) show 21 baseline steps, 11 optimizer steps and the same 11 steps under sanitizers.

In the 24-case language suite, both ordinary drivers and the strict optimizer
pass 5/24 in C23 with pedantic errors and 6/24 in GNU23. Only the previous
wrong result in case 7 changed status in the ordinary drivers. They now
reject inferred `auto` explicitly. This prevents a wrong object and earns
no implementation credit. See [#6763](https://github.com/buster14a/buster/issues/6763)
for inference and [#6807](https://github.com/buster14a/buster/issues/6807)
for the remaining C11 feature-query disagreement.

## Checked integer arithmetic

[15 programs](checked/checked.c) · [150 results](checked/results.tsv)

Each program passed in both C23 with pedantic errors and GNU23 for
GCC 16.2.0, Clang 23.1.4, buster-cc, buster-opt and strict optimization.
No function in these tests took the fallback path. The groups of five
cover `ckd_add`, `ckd_sub`, `ckd_mul` respectively. They check exact
endpoints, signed and unsigned operands, 64-bit results, narrower
destinations and operand increments on distinct objects. The overflow
checks here target the returned flag. Further controls are needed for
every wrapped destination value, the result-pointer evaluation count
and diagnostics for prohibited operand types. The fixture originated
in DeepSeek job `261229-030108-d194`.

Use a fresh directory with checked.c. Use the same `NEW`, `ORACLE`
and pinned Clang as above.

```bash
SRC=checked.c
LAST=15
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

## Interaction with #6762

[288 translations](joint/results.tsv) · [Binary hashes](joint/binary-sha256.txt)

This separate local combination uses the tree
`67d0a743500cef6a8b6931975decad57b53f74af` produced by merging the selector with
`5b460ebbeb48305a0d2c29579eca0da42e852559`. Neither live branch
contains this merge. For C17, GNU17, C23 and GNU23 the joint drivers
accept the branch-selection control and reject malformed name operands.
Both drivers also accept trailing tokens and allow the new directives
under C17 pedantic errors. These diagnostics remain open under
[#6761](https://github.com/buster14a/buster/issues/6761) and
[#6493](https://github.com/buster14a/buster/issues/6493).

In a checkout containing both revisions, set `OUT` to an empty absolute
directory for the combined programs. Use the [same build inputs](../../../README.md).

```bash
set -euo pipefail
tree=$(git merge-tree --write-tree 5dbde77e685e18795abbf30436972ae6007c7830 5b460ebbeb48305a0d2c29579eca0da42e852559)
test "$tree" = 67d0a743500cef6a8b6931975decad57b53f74af
mkdir "$OUT/srcroot"
git archive "$tree" | tar xf - -C "$OUT/srcroot"
cd "$OUT/srcroot"
set -euo pipefail
export LC_ALL=C
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done
(cd "$OUT";sha256sum buster-cc buster-opt |tee binary-sha256.txt)
```

Use the [conditional directive driver matrix](../../6741/README.md)
with this `OUT` as `NEW` and the baseline drivers in `BASE`. No
performance result or standalone full gate is inferred for the local merge.
