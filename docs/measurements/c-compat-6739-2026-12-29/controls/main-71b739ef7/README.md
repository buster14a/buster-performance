# Translation limits and atomics after the December changes

[Main at 71b739ef7](https://github.com/buster14a/buster/commit/71b739ef79b3b0dde15d02789d35fcc3d78a53a2) ·
[Release driver hashes](binary-sha256.txt) · [Earlier baseline](../../README.md)

## Hosted translation limits

[Combined C program and headers](limits) · [200 rows on main](limits/results.tsv) ·
[120 earlier Buster rows](limits/baseline.tsv)

This uses the C17 translation limits in 5.2.4.1. Case 0 combines all 19
groups in one translation unit. The other cases isolate each group for
attribution. Both drivers, strict optimization, GCC 16.2.0 and Clang
23.1.4 pass all 20 programs under C17 with pedantic errors and GNU17
on the new revision. The earlier drivers at `ddd68523f` fail translation
of the combined case and four isolated groups. This independently
checks the target of [#6689](https://github.com/buster14a/buster/pull/6689).
The revisions also differ in other changes. The test only establishes
these specific examples.

| Case | Example | Earlier drivers | Current |
| ---: | --- | --- | --- |
| 0 | All groups | refused | pass |
| 1 | 127 nested blocks | pass | pass |
| 2 | 63 conditional inclusion levels | pass | pass |
| 3 | 12 derived declarators | refused | pass |
| 4 | 63 parentheses in a declarator | pass | pass |
| 5 | 63 parentheses in an expression | pass | pass |
| 6 | 63-character internal and macro names | pass | pass |
| 7 | 31-character external names and 4095 external identifiers including main | pass | pass |
| 8 | 511 identifiers in one block | pass | pass |
| 9 | 4095 macro definitions | pass | pass |
| 10 | 127 function parameters and arguments | refused | pass |
| 11 | 127 macro parameters and arguments | refused | pass |
| 12 | 4095 characters in a logical line | pass | pass |
| 13 | 4095 characters in a concatenated string literal | pass | pass |
| 14 | 65535-byte hosted object | pass | pass |
| 15 | 15 include levels | pass | pass |
| 16 | 1023 switch labels | pass | pass |
| 17 | 1023 structure members | pass | pass |
| 18 | 1023 enumeration constants | pass | pass |
| 19 | 63 nested structure definitions | refused | pass |

The nesting count for case 2 includes the selector conditional. The
63 definitions in case 19 are inside an outer structure. The hosted
object uses 65,535 bytes from C17. The subsequent N3096 and N3220
working texts give 32,767 bytes for that item. Check each edition's
other limits and the effect of freestanding compilation separately.

## GNU builtins and the public C atomic API

[Direct GNU results](direct/direct.tsv) ·
[16-byte output](direct/atomic_128.clang.out) ·
[Argument-conversion output](direct/atomic_builtin_args.clang.out) ·
[204 public API rows](atomic/results.tsv) · [24 step rows](atomic/step.tsv)

Two existing C fixtures check the direct GNU operations after
[#6733](https://github.com/buster14a/buster/pull/6733) and
[#6750](https://github.com/buster14a/buster/pull/6750). The Clang-built
harness with `-latomic` returns zero for every configuration. All 59
lines of the width and contention fixture and all 16 lines of the
operand conversion and evaluation fixture match the Clang reference
byte for byte. `direct.tsv` records the undefined symbols before
linking and the output hashes. These are individual conformance checks,
including one run of the project's four-thread case.

The [public API control](../atomic/README.md) still gives 2/34 passing
in each mode for both drivers and strict optimization. Only the
memory-order constants and `kill_dependency` pass. All four smaller
pointer step cases are still rejected. The status triples match
the earlier Buster measurements. Direct GNU operation support does
not establish `__c11_atomic_*` support for the header. See
[#5565](https://github.com/buster14a/buster/issues/5565).

## Reproduction

Use the [pinned tools and inputs](../../README.md). Start in a Buster
checkout with the revision above. Set `OUT` to an empty absolute path,
`WORK` to a separate fresh directory, and `DATA` to this directory.

```bash
set -euo pipefail
mkdir "$OUT/srcroot"
git archive 71b739ef79b3b0dde15d02789d35fcc3d78a53a2 | tar xf - -C "$OUT/srcroot"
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
NEW="$OUT"
mkdir "$WORK/limits" "$WORK/direct"
cp "$DATA/limits/"{*.c,*.h} "$WORK/limits/"
cp src/samples/compiler/values/{atomic_128,atomic_builtin_args}{,_main}.c "$WORK/direct/"
```

For the earlier limits run, set `NEW` to the baseline driver directory
and remove gcc and clang from TAGS in a fresh copy of the input directory.

```bash
cd "$WORK/limits"
SRC=translation.c
LAST=19
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for k in $(seq 0 "$LAST"); do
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

Use the [two atomic loops](../atomic/README.md) with the main build
as NEW, tags `cc opt strict` and the same two public sources.
For the direct GNU controls run the following in the same environment.

```bash
cd "$WORK/direct"
set -euo pipefail
export LC_ALL=C
printf 'test\tdriver\tcompile\tlink\tstatus\tmatch_clang\toutput_sha256\tundefined\tfirst_message\n' > direct.tsv
for file in atomic_128 atomic_builtin_args; do
    clang -std=gnu17 -O2 -pthread -c "${file}_main.c" -o main.o
    for tag in clang gcc cc opt strict; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        obj=$file.$tag.o
        rc=0
        "${args[@]}" -std=gnu17 -c "$file.c" -o "$obj" > "$obj.log" 2>&1 || rc=$?
        link=-; status=-; eq=-; digest=-; sym=-
        if test "$rc" = 0; then
            test -s "$obj"
            sym=$(nm -u --format=posix "$obj"|awk '{print $1}'|sort|paste -sd, -)
            link=0
            clang -no-pie -pthread main.o "$obj" -latomic -o sample 2>> "$obj.log" || link=$?
            if test "$link" = 0; then
                status=0
                timeout 30 ./sample > "$file.$tag.out" || status=$?
                digest=$(sha256sum < "$file.$tag.out"|cut -d' ' -f1)
                if cmp -s "$file.clang.out" "$file.$tag.out"; then eq=yes; else eq=no; fi
            fi
        else
            test ! -f "$obj"
        fi
        msg=$(head -1 "$obj.log"|tr '\t' ' ')
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$file" "$tag" "$rc" "$link" "$status" "$eq" "$digest" "$sym" "${msg:--}" >> direct.tsv
    done
done
```
