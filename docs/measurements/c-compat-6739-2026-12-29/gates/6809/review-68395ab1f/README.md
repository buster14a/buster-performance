# Pack labels and deferred diagnostic state

[PR #6848](https://github.com/buster14a/buster/pull/6848) at
[68395ab1f](https://github.com/buster14a/buster/commit/68395ab1f6909dd0bb1d77c957741008dfd71a43)
keeps the packing fields below bit 26 and changes only the low five bits of
the active byte when the alignment changes. The high bits can carry the
conversion settings from [#6712](https://github.com/buster14a/buster/pull/6712).

## Exact head

[All 16 gates](wf_gates.log) passed with the [recorded binaries](binary-sha256.txt).
The separate [module check](68395ab1f-original.log) fails with two inherited
#6818 findings. [Comparing the table from #6821](68395ab1f-trial.log)
yields zero. The exact module check must pass after integration.
No timing or merge clearance follows from the comparison.

I repeated the [previous controls](../README.md) with the new binaries.
All 440 candidate rows match the previous head on case, driver,
mode, compiler exit, link and execution result. The original report
included 160 selector baseline rows in the repeated count. The [unmatched pop comparison](policies.tsv)
is byte-identical to [the prior ten results](../unmatched/policies.tsv).

| Results | Programs per mode | cc | opt | Strict opt |
| --- | ---: | ---: | ---: | ---: |
| [Pack labels](cpack/results.tsv) | 16 | 16 | 16 | 16 |
| [Mixed pragmas](pragmas/results.tsv) | 12 | 9 | 9 | 9 |
| [Macro save and restore](cmacros/results.tsv) | 16 | 10 | 10 | 10 |

The remaining cases belong to #6810 and #6811. The packing change covers
named and unnamed frames, including a named pop that discards younger
frames. On an unmatched name with a live stack Clang and Buster retain
the current setting. GCC warns and pops.

## Local integration only

I also built the two drivers from a temporary combination with
`c67450e47e129b521fb739af201817fcfeb7ebce` of #6712.
[Sources after resolution](combined/combined.txt) and
[driver hashes](combined/sums.txt) identify that build. The PR contains
only the packing change. The integration uses the diagnostic state branch
before the pack case, both flag sets, the new label-aware stack and the
prototype-aware call path with the half-type check retained.

[The eight translation units](combined/mixed.c) check the struct size
after each operation, with conversion permissions crossing pack directives,
deferred function bodies and the pragma operator. Odd cases must compile.
Even cases must diagnose the marked conversion after the pop. All
[80 outcomes](combined/results.tsv) match across GCC 16.2.0, Clang 23.1.4
and the three Buster configurations in ISO C17 and GNU17. No unit was
executed. Recheck preamble handling separately when integrating #6826.

## Reproduce the local combination

Use a fresh scratch directory and the [pinned tools](../../../README.md).
In an isolated Buster checkout set the local remote-tracking ref
`origin/compat-pr-6712` to the exact commit above and ensure both short
commit names are unique. The marker names enter the temporary tree hash.
Run this Bash block from the checkout with a writable `TOP`. Copy
`combined/mixed.c` from this record into `$OUT` before the second block.

```bash
set -euo pipefail
export LC_ALL=C
OUT="$TOP/check-pack-diagnostics/combined"
test ! -d "$OUT/srcroot/src"
mkdir -p "$OUT/srcroot"
mstatus=0
test "$(git rev-parse origin/compat-pr-6712)" = c67450e47e129b521fb739af201817fcfeb7ebce
git merge-tree --write-tree --name-only 68395ab1f origin/compat-pr-6712 > "$OUT/merge-log" || mstatus=$?
test "$mstatus" = 1
t=$(head -1 "$OUT/merge-log")
test "$t" = 558210e3670eaa882615021cbe833f6a9acb0478
git archive 68395ab1f | tar -xf - -C "$OUT/srcroot"
git archive "$t" src/buster | tar -xf - -C "$OUT/srcroot"
cd "$OUT/srcroot"
f=src/buster/compiler/lower.c
grep -q '^<<<<<<< 68395ab1f' "$f"
h=src/buster/compiler/engine.h
sed -i '4001d;4037d;4042d' "$h"
sed -n '5217,5221p' "$f" > "$OUT/state"
sed -i "5128d;5130,5132d;5138d;5140,5142d;5161r $OUT/state
5161d;5216,5255d;21196,21197d;21199,21201d;21205d" "$f"
printf '%s\n' '_Static_assert(BUSTER_WF_PRAGMA_PACKING == BUSTER_WF_PRAGMA_PACK_VAL_MASK, "packing mask");' >> "$h"
if grep -rE '^<<<<<<<|^>>>>>>>' src/buster;then exit 2;fi
sha256sum "$f" "$h" > "$OUT/combined.txt"
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done

cd "$OUT"
sha256sum buster-cc buster-opt|tee sums.txt
```

```bash
cd "$OUT"
NEW=$OUT
SRC=mixed.c
LAST=8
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
