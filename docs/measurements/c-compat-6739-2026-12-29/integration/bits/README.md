# Constant evaluation and scalar builtins together

This local integration experiment starts with [main at 622abbfeb](https://github.com/buster14a/buster/commit/622abbfeb5128eabb0e54570dde13e2820357db4).
It adds the following snapshots in order. Separate PR builds and
qualification use their own exact heads.

| PR | Input |
| --- | --- |
| [#6672](https://github.com/buster14a/buster/pull/6672) | `042f0c93e272853093e00b186e1de917b4885092` |
| [#6784](https://github.com/buster14a/buster/pull/6784) | `164e4e38a26ebf9c25b6a6e5bf934f1a6da2c93f` |
| [#6791](https://github.com/buster14a/buster/pull/6791) | `c97f249f33c4a1c1384d26ef64eda2efbeca43fb` |
| [#6789](https://github.com/buster14a/buster/pull/6789) | `a975291aa148234577fe2793a3c6efcc61d3974a` |
| [#6794 revision](https://github.com/buster14a/buster/pull/6794) | `489b8a12843158a02dd02461ec233bd8d92bf77b` |

The [explicit resolution](resolution.diff) preserves floating comparisons
before integer coercion, rejects vector arguments to the scalar bit
operations in both paths, keeps each emission routine and its register
restoration, and retains the query names from both sides. The resolved
tree is `1f2f4578eccd6649e150c89809477b859c73448f`. [Driver hashes](binary-sha256.txt)
identify the release programs built here.

## Results

All 431 rows passed their respective checks. The C17 scalar group
uses the selector without pedantic flags. The remaining groups use
C17 with pedantic errors and GNU17. Strict optimization here means
`buster-opt -O2 --opt-strict --opt-list --opt-verify`. Language mode
is a separate choice.

| Source | Results | Checks |
| --- | --- | --- |
| [21 scalar bit operations](joint-bit/bit.c) | [189](joint-bit/results.tsv) | type, static assertion and runtime separately in cc, opt and strict |
| [4 rotations](joint-rot/rot.c) | [8](joint-rot/results.tsv) | all four in one program, two modes and Clang as well as three Buster configurations |
| [3 redundant sign counts](joint-sign/sign.c) | [54](joint-sign/results.tsv) | expression, initializer and assertion in two modes and three configurations |
| [4 reversals](joint-reverse/reverse.c) | [72](joint-reverse/results.tsv) | same three contexts, both modes and three configurations |
| [6 comparisons](joint-rel/relation.c) | [108](joint-rel/results.tsv) | three floating precisions, both modes and three configurations |

This combination accepts the 21 assertions that failed in the
[original control](../../controls/bits/README.md). Further work includes
checking each actual merge result, tests with incorrect constant values,
and target-specific lowering. No branch or full-suite result is implied
by a synthetic tree.

## Reproduction

Use Git 2.52.0 with the revisions available locally. Set `OUT` to an
empty absolute directory and `DATA` to this directory of evidence.
Start in the Buster repository. Retain the short references in the
commands since Git uses these strings in the unresolved conflict markers.
Use the [pinned build inputs](../../README.md).

```bash
set -euo pipefail
export LC_ALL=C
t=$(git merge-tree --write-tree 622abbfeb 042f0c93e)
for ref in 164e4e38a c97f249f3 a975291aa 489b8a128; do
    out=$(git merge-tree --write-tree --merge-base="$(git merge-base 622abbfeb "$ref")" "$t" "$ref") || test "$?" = 1
    t=$(head -1 <<< "$out")
done
test "$t" = ffaabe41a16b9a709cd50eb975f0acd71c57dbdf
export GIT_INDEX_FILE="$OUT/merge-index"
git read-tree "$t"
git apply --cached --unidiff-zero "$DATA/resolution.diff"
tree=$(git write-tree)
test "$tree" = 1f2f4578eccd6649e150c89809477b859c73448f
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

Set `WORK` to a new absolute directory. Each test is compiled fresh.
Only the runtime part of the 21-operation group goes through a link
and execution step.

```bash
NEW="$OUT"
for name in bit rot sign reverse rel; do
    mkdir "$WORK/joint-$name"
    cp "$DATA/joint-$name/"*.c "$WORK/joint-$name/"
done
cd "$WORK/joint-bit"

set -euo pipefail
export LC_ALL=C
printf 'case\tbuiltin\tdriver\ttest\tcompile\tlink\trun\tdetails\n' > results.tsv
for k in {1..21}; do
    name=$(awk -v key="FIXTURE_$k" '$2==key {split($0,a,", "); print a[4]}' bit.c)
    test -n "$name"
    for tag in cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror -pedantic-errors) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for test in type fold runtime; do
            flags=(-std=c17 "-DBUSTER_CASE=$k")
            if [[ "$test" != runtime ]]; then flags+=("-DBUSTER_${test^^}"); fi
            obj=$k.$tag.$test.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c bit.c -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                if [[ "$test" = runtime ]]; then
                    link=0
                    clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                    if [[ "$link" = 0 ]]; then
                        run=0
                        timeout 5 ./sample || run=$?
                    fi
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$name" "$tag" "$test" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done

echo joint-bit;wc -l results.tsv
cd "$WORK/joint-rot"
SRC=rot.c
LAST=1
TAGS="clang cc opt strict"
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
echo joint-rot;wc -l results.tsv
cd "$WORK/joint-sign"
SRC=sign.c
LAST=3
TAGS="cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tcontext\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for context in expression initializer assertion; do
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
            if [[ "$context" == initializer ]]; then flags+=(-DCHECK_INIT); fi
            if [[ "$context" == assertion ]]; then flags+=(-DCHECK_ASSERT); fi
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$context.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$context" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

echo joint-sign;wc -l results.tsv
cd "$WORK/joint-reverse"
SRC=reverse.c
LAST=4
TAGS="cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tcontext\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for context in expression initializer assertion; do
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
            if [[ "$context" == initializer ]]; then flags+=(-DCHECK_INIT); fi
            if [[ "$context" == assertion ]]; then flags+=(-DCHECK_ASSERT); fi
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$context.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$context" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

echo joint-reverse;wc -l results.tsv
cd "$WORK/joint-rel"
SRC=relation.c
LAST=6
TAGS="cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tprecision\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 1 "$LAST"); do
    for prec in 1 2 3; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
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
                clang -no-pie "$obj" -o sample 2>> "$obj.log" || link=$?
                if [[ "$link" = 0 ]]; then
                    run=0
                    timeout 5 ./sample || run=$?
                fi
            else
                test ! -f "$obj"
            fi
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$prec" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
done

echo joint-rel;wc -l results.tsv
```
