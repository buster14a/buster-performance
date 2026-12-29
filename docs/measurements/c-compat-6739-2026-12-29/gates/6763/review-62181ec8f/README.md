# Inferred declarations after review

[PR #6828](https://github.com/buster14a/buster/pull/6828)
· [62181ec8f](https://github.com/buster14a/buster/commit/62181ec8ffbe2f3bdfe6019e2b9940be6d1f7e17)
· [First review comparison](../review/README.md)
· [Earlier driver and edition results](../README.md)

All [16 gates](wf_gates.log) pass. The [driver digests](binary-sha256.txt)
match the [intermediate build](calls/intermediate.txt) at
`ff4e7202f0f4ff48954abc0132a0c3a543ae8c69` byte for byte.
The final commit changes only one expectation in the calls suite.
I used this identity to retain the following 605 translation records
from the intermediate binaries. The final gate ran from the final source.

## Independent observations

The target is Linux x86-64 with GCC 16.2.0 and Clang 23.1.4.
Each full pair covers C23 with pedantic errors and GNU23. A fraction
gives passing programs in each respective mode.

| Suite | cc | opt | Strict opt |
| --- | ---: | ---: | ---: |
| [Inferred objects](cauto/results.tsv) | 16 and 16 of 16 | 16 and 16 | 16 and 16 |
| [VLA evaluation, short circuits and scope](autovla/results.tsv) | 11 and 12 of 12 | 11 and 12 | 6 and 7 |
| [Statement expressions, GNU23](autognu/results.tsv) | 5/5 | 5/5 | 4/5 |
| [Rejected declarations, translation only](autonegs/results.tsv) | 6 and 6 diagnosed | 6 and 6 | 6 and 6 |
| [Edition controls](edition/results.tsv) | 6 and 7 of 24 | 6 and 7 | 6 and 7 |

All six invalid forms are diagnosed by both reference compilers too.
No invalid unit was executed. The earlier extra evaluation of VLA bounds
is gone in the normal drivers. Case 7 uses the separate ISO `typeof`
keyword (#6765). Strict optimization of variable bounds remains open
under #6869 and #6870. #6496 covers assignment to const objects.

## Why the calls expectation decreased

The [intermediate gate](calls/intermediate.log) found one base
general/vector register trade refusal, with two listed under #6352.
I repeated the 1,500 base signatures with that entry removed from a
temporary copy, so all such occurrences would be reported individually.
[Old](calls/OLD.log) identifies 31 and 723. [New](calls/NEW.log)
identifies only 723. Replays confirm that the caller of a void-returning
function through a volatile pointer in [31 before](calls/replay-31-OLD.log)
now optimizes [afterward](calls/replay-31-NEW.log). The distinct complex
callee fallback remains. Case 723 remains a caller fallback
[before](calls/replay-723-OLD.log) and [after](calls/replay-723-NEW.log).
The source change reduces that one base count from two to one.
The required gate still exercises all signatures, with 1,468 right,
32 listed reference differences and zero unexpected. This does not
claim all cross-compiler pairings agree.

## Local combination only

The [combined driver hashes](combined/sums.txt) and
[resolved lower.c hash](combined/combined.txt) refer to a temporary
combination of `ff4e7202f` with `4a62f705c` from #6859. I kept
`auto_count` and `saw_typeof` in the one conflicting compiler hunk.
This was a separate investigation of the ISO dependency. It predates
the #6859 review fixes and makes no clearance claim for either PR.
There are 705 further translation observations.

* Both ordinary drivers pass 12/12 [VLA cases](combined/autovla/results.tsv)
  in each mode, including ISO case 7. Strict optimization passes 7/12.
* The [GNU expressions](combined/autognu/results.tsv) match the standalone
  scores. The [inference](combined/cauto/results.tsv) and
  [typeof](combined/ctypeof/results.tsv) suites pass all 16 tests per
  configuration in each mode.
* The [edition suite](combined/edition/results.tsv) passes 8/24 in each
  Buster mode and configuration. It includes other C23 features still in progress.

## Reproduce

Use the [pinned settings](../../../README.md) in a fresh directory per
suite. Each results directory contains its corresponding C file.
Set `NEW` to the chosen driver directory.

```bash
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
case "$SRC" in
    cauto.c|ctypeof.c) LAST=16 ;;
    autovla.c) LAST=12 ;;
    autognu.c) LAST=5; MODES="gnu23" ;;
    autonegs.c) LAST=6 ;;
    edition.c) LAST=24 ;;
    *) exit 1 ;;
esac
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
            if [[ "$compile" = 0 && "$SRC" == autonegs.c ]]; then
                test -s "$obj"
            elif [[ "$compile" = 0 ]]; then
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

For the independent diagnostic runs, set `BEFORE` and `AFTER` to
the output directories at `72edb4ba1` and `ff4e7202f` respectively.
Use the same gate directory layout, including the sibling `srcroot`
and a writable `WORK`. The two nonzero statuses from the deliberately
stricter diagnostic copy are expected. The six diagnostic logs here
omit trailing spaces. The gate logs are unchanged.

```bash
set -euo pipefail
export LC_ALL=C
mkdir -p "$WORK/abcalls"
cd "$WORK/abcalls"
OLD=$BEFORE
NEW=$AFTER
known="$NEW/../srcroot/src/samples/compiler/calls/known.tsv"
grep -v $'refusal\tbase\t2\t#6352\targuments that trade general and vector registers' "$known" > expose.tsv
test "$(wc -l < expose.tsv)" -eq "$(($(wc -l < "$known")-1))"
for variant in OLD NEW;do
    bin=${!variant}
    rc=0
    "$NEW/wf_calls" run --config base --cases 1..1500 --cc "$bin/buster-cc" --opt "$bin/buster-opt" --clang clang --known "$PWD/expose.tsv" --jobs 2 --no-shrink > "$variant.log" 2>&1 || rc=$?
    echo "$variant rc $rc"
    head -4 "$variant.log" |cut -c1-172
    tail -2 "$variant.log" |cut -c1-172
done
set -euo pipefail
export LC_ALL=C
cd "$WORK/abcalls"
OLD=$BEFORE
NEW=$AFTER
while IFS=$'\t' read -r kind k tag code;do
    [ "$kind" = base ] || continue
    for variant in OLD NEW;do
        bin=${!variant}
        rc=0
        "$NEW/wf_calls" replay "$code" --cc "$bin/buster-cc" --opt "$bin/buster-opt" --clang clang > replay-$k-$variant.log 2>&1 || rc=$?
        echo "$k $variant $rc"
        tail -4 replay-$k-$variant.log | cut -c1-106
    done
done < OLD.log
```

To reconstruct the local combination only, use the same short names and
a writable `TOP` in an isolated Buster checkout.

```bash
set -euo pipefail
export LC_ALL=C
OUT="$TOP/check-auto-typeof/combined"
test ! -d "$OUT"
mkdir -p "$OUT/srcroot"
mstatus=0
git merge-tree --write-tree ff4e7202f 4a62f705c > "$OUT/merge-log" || mstatus=$?
test "$mstatus" = 1
t=$(head -1 "$OUT/merge-log")
test "$t" = 6a1321ecaeff26aea476f887e1892e2ac77d4203
git archive ff4e7202f | tar -xf - -C "$OUT/srcroot"
git archive "$t" src/buster | tar -xf - -C "$OUT/srcroot"
cd "$OUT/srcroot"
f=src/buster/compiler/lower.c
grep -q '^<<<<<<< ff4e7202f' "$f"
sed -i '7093d;7096,7097d;7099d' "$f"
if grep -rE '^<<<<<<<|^>>>>>>>' src/buster;then exit 2;fi
sha256sum "$f" > "$OUT/combined.txt"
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
