# Hosted and freestanding standard header controls

[Source and toolchain pins](../../README.md) · [C23 selectors](../../gates/6740/review-5dbde77e6/README.md) ·
[Experimental combined build hashes](binary-sha256.txt)

The C17 controls use the default Linux x86-64 ABI at `ddd68523f`.
Each of 32 cases passed with GCC 16.2.0, Clang 23.1.4, buster-cc,
buster-opt at O2, and the same optimization with strict verification,
in C17 with pedantic errors and GNU17. Every combination was compiled
both hosted and freestanding. All 640 linked programs passed. Executions
use a hosted startup and linker in both cases.

| Fields | Input | Rows |
| --- | --- | ---: |
| `stddef.h`, `stdint.h`, size, offset, alignment, integer types, limits, and constant macros | [16 cases](cbase/cbase.c) | [320](cbase/results.tsv) |
| `limits.h`, `float.h`, integer bounds, precision, subnormals, types, and extreme values | [16 cases](climits/climits.c) | [320](climits/results.tsv) |

The tests admit the different fast integer widths of the Clang
freestanding and glibc hosted headers. The numerical expectations for
plain char, long and extended precision target this platform.

## C23 bit utilities

[Generic cases](cstdbit/cstdbit.c) · [Selector results](cstdbit/results.tsv) ·
[Local combination](cstdbit/combined.tsv) · [70 signatures](api/api.tsv) ·
[20 API builds](api/builds.tsv) · [1,400 API observations](api/calls.tsv)

The system provides glibc 2.41's `/usr/include/stdbit.h`, SHA-256
`ba6fa12f66332e1abbb8991644c4db5d0c43f3e7817bf4353bc41e2a43d4b906`.
On [#6776](https://github.com/buster14a/buster/pull/6776) alone, both
drivers and strict optimization fail all 16 cases at an unrecognized
`bool` declaration. Both references pass all 128 of their combinations.

The separate local tree `a2f92b00ace049fa45508557efa58e166185fae8` combines
[#6763](https://github.com/buster14a/buster/issues/6763) at
`72edb4ba1486060a0711ee2e00c1023fa5a19bee` and
[#6764](https://github.com/buster14a/buster/issues/6764) at
`30de43f1e63ee93f64de9eb9c985e4c55da70d6f`. With this build the
192 Buster combinations all pass. The cases include zero, single
evaluation and five widths for all 14 generic families plus two
explicitly suffixed calls. The keyword snapshot still needs a module
ownership correction. Verify the replacement revision independently.

The [API probe](api/api.c) and [external caller](api/caller.c)
exercise all 70 suffixed names in N3220 7.18.3 through 7.18.16,
including the type of the function address. Each combination checks
the generic result type, the suffixed result type and the underlying
prototype, then checks the three calls using the value eight. Parentheses
around the function name suppress a function-like macro. All six columns
are one for all 1,400 rows including the references. The header version
and byte-order macros also match. These measurements establish one
input per signature. This header can use library calls, inline bodies
or compiler operations. Check every corresponding builtin and feature
query separately.

## Reproduction

The initial C fixtures came from DeepSeek jobs `261229-033010-86a7`,
`261229-033015-17cd` and `261229-033020-e0fa`. The coordinator
replaced two proposed nonstandard C17 macro tests with type checks,
corrected the bit-utility clause references, added the API matrix, and
ran the listed programs. Use clean directories for each series.

For the local combination start in a Buster checkout with the two
revisions and set OUT to a fresh absolute directory.

```bash
set -euo pipefail
tree=$(git merge-tree --write-tree 72edb4ba1486060a0711ee2e00c1023fa5a19bee 30de43f1e63ee93f64de9eb9c985e4c55da70d6f)
test "$tree" = a2f92b00ace049fa45508557efa58e166185fae8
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

Set `NEW` to the corresponding binary directory and `ORACLE` to GCC.
Select one of the four rows below, using the settings as shell variables.

| NEW | SRC | LAST | TAGS | MODES |
| --- | --- | --- | --- | --- |
| baseline | cbase.c | 16 | gcc clang cc opt strict | c17 gnu17 |
| baseline | climits.c | 16 | gcc clang cc opt strict | c17 gnu17 |
| 5dbde77e6 | cstdbit.c | 16 | gcc clang cc opt strict | c23 gnu23 |
| combination | cstdbit.c | 16 | cc opt strict | c23 gnu23 |

```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tmode\tenvironment\tcompile\tlink\trun\tmessages\n' > results.tsv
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
            for env in hosted freestanding; do
            flags=("-f$env" "-std=$mode" "-DBUSTER_CASE=$k")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.$env.o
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
            printf '%s\t%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$k" "$tag" "$mode" "$env" "$compile" "$link" "$run" "${details:--}" >> results.tsv
            done
        done
    done
done
```

For the separate API measurement, copy the two C files and api.tsv
into a new directory and use the combined directory for NEW.

```bash
set -euo pipefail
export LC_ALL=C
clang -std=c17 -O2 -c caller.c -o caller.o
printf 'driver\tmode\tenvironment\tcompile\tlink\tstatus\tdetails\n' > builds.tsv
printf 'driver\tmode\tenvironment\tfunction\tgeneric_type\tsuffixed_type\taddress_type\tgeneric_value\tsuffixed_value\tfunction_value\n' > calls.tsv
for tag in gcc clang cc opt strict; do
    case "$tag" in
        gcc) args=("$ORACLE" -O2) ;;
        clang) args=(clang -O2) ;;
        cc) args=("$NEW/buster-cc") ;;
        opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
        strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
    esac
    for mode in c23 gnu23; do
        for env in hosted freestanding; do
            flags=("-std=$mode" "-f$env")
            if test "$mode" = c23; then flags+=(-pedantic-errors); fi
            obj=$tag.$mode.$env.o
            compile=0; link=-; status=-
            "${args[@]}" "${flags[@]}" -c api.c -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if test "$compile" = 0; then
                test -s "$obj"
                link=0
                clang -no-pie caller.o "$obj" -o sample 2>> "$obj.log" || link=$?
                if test "$link" = 0; then
                    status=0
                    timeout 5 ./sample > out || status=$?
                    if test "$status" = 0; then
                        test "$(wc -l < out)" = 70
                        awk -F'\t' -v t="$tag" -v m="$mode" -v e="$env" '
                            NR==FNR{if(FNR>1)a[FNR-1]=$3;next}
                            {print t"\t"m"\t"e"\t"a[FNR]"\t"$0}' api.tsv out >> calls.tsv
                    fi
                fi
            else
                test ! -f "$obj"
            fi
            msg=$(tr '\t' ' ' < "$obj.log"|paste -sd'|' -)
            printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$mode" "$env" "$compile" "$link" "$status" "${msg:--}" >> builds.tsv
        done
    done
done
```
