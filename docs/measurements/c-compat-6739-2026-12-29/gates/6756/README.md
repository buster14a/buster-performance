# Rotation feature queries at a975291aa

[Change for #6756](https://github.com/buster14a/buster/commit/a975291aa148234577fe2793a3c6efcc61d3974a)
· [Local gate](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Runtime control](rot-runtime.c) · [Assertion control](rot.c) · [Results](results.tsv)

All 16 gates passed on a source export based on `c7289836d`.
Use the [same build](../6741/README.md) with the candidate source.

The four 32-bit and 64-bit left and right rotation names move from 0 to 1
in every mode that produced an answer. These are C99, C11, C17, GNU99,
GNU11 and GNU17, hosted and freestanding. Each driver now has 240 yes
answers per such configuration. All other answers among the 8,491 names
are unchanged. Clang advertises the four names and GCC does not. This
change does not introduce new rotation operations.

The runtime case covers counts 32, 33, 64 and 65 and checks increments.
All eight C17 and GNU17 runs passed, including strict optimization.
The combined static assertions succeeded with Clang. Each Buster
configuration still rejected them. Track the integer constant evaluator
separately in [#6672](https://github.com/buster14a/buster/issues/6672).
The option checks here are independent of [the dialect branch](../6740/README.md).

## Feature-query comparison

[Query runs](query-runs.tsv) · [Changed rows](changes.tsv).
Within ISO, columns are C90, the 1995 amendment, C99, C11, C17 and C23.
GNU columns are GNU90, GNU99, GNU11, GNU17 and GNU23. Each edition has
hosted then freestanding results. Experimental C2y and GNU2y are separate.
A dash indicates no answer due to a failed translation. The delta compares
the candidate with the [pinned inventory](../../inventory/README.md)
at ddd68523f.

Recreate `names` and `queries.c` from that inventory. Set `WORK` to a
fresh directory holding the two inputs, `PERF` to the root of this
measurement record, `BASE` to a directory containing the [opt2](../../opt2.c)
executable and `NEW` to the candidate gate's binary directory.

```bash
SLICE=rot-q
mkdir -p "$WORK/$SLICE"
cp "$WORK/"{names,queries.c} "$WORK/$SLICE/"
cd "$WORK/$SLICE"
set -euo pipefail
export BUSTER_OPT="$NEW/buster-opt"
dest="$PWD"
count=$(wc -l <names)
printf 'driver\tcolumn\targuments\texit\tyes\tfirst_diagnostic\n' > "$dest/query-runs.tsv"
for tool in "$NEW/buster-cc" "$BASE/opt2"; do
    tag=${tool##*/}
    if test "$tool" = "$ORACLE"; then tag=gcc; fi
    if test "$tool" = "$BASE/opt2"; then tag=buster-opt; fi
    for series in iso gnu experimental; do
        case "$series" in
            iso) modes='c90 iso9899:199409 c99 c11 c17 c23' ;;
            gnu) modes='gnu90 gnu99 gnu11 gnu17 gnu23' ;;
            experimental) modes='c2y gnu2y' ;;
        esac
        { echo name; cat names; } > ids
        cols=(ids)
        for mode in $modes; do
            for env in hosted freestanding; do
                col=$mode.$env
                cols+=("$col")
                echo "$col" > "$col"
                opts=("-std=$mode" "-f$env")
                if test "$series" = iso; then opts+=(-pedantic-errors); fi
                rc=0
                "$tool" "${opts[@]}" -c queries.c -o result.o 2>log || rc=$?
                yes=-
                if test "$rc" -eq 0; then
                    objcopy -O binary --only-section=.data result.o result.bin
                    od -An -v -tu1 result.bin | awk '{for(i=1;i<=NF;i++) print $i}' > answers
                    awk -v rows="$count" 'NR==1 {if($1!=97) exit 1;next} NR==rows+2 {if($1!=98) exit 1;next} $1!=0 && $1!=1 {exit 1} {print} END{if(NR!=rows+2) exit 1}' answers >> "$col"
                    yes=$(grep -c '^1$' "$col" || :)
                else
                    sed 's/.*/-/' names >> "$col"
                fi
                msg=$(head -1 log | tr '\t' ' ')
                printf '%s\t%s\t%s\t%s\t%s\t%s\n' "$tag" "$col" "${opts[*]}" "$rc" "$yes" "${msg:--}" >> "$dest/query-runs.tsv"
            done
        done
        paste "${cols[@]}" > "$dest/query-$tag-$series.tsv"
    done
done
cmp "$dest/query-buster-cc-iso.tsv" "$dest/query-buster-opt-iso.tsv"
cmp "$dest/query-buster-cc-gnu.tsv" "$dest/query-buster-opt-gnu.tsv"
cmp "$dest/query-buster-cc-experimental.tsv" "$dest/query-buster-opt-experimental.tsv"
printf 'driver\tseries\tname\tbefore\tafter\n' > changes.tsv
for tag in buster-cc buster-opt; do
    for series in iso gnu experimental; do
        tab=query-$tag-$series.tsv
        awk -F'\t' -v tool="$tag" -v part="$series" '
            NR == FNR {name[FNR]=$1; old[FNR]=substr($0,length($1)+2); total=FNR;next}
            name[FNR]!=$1 {exit 1}
            {now=substr($0,length($1)+2)}
            now!=old[FNR] {gsub(/\t/,",",old[FNR]);gsub(/\t/,",",now);print tool"\t"part"\t"$1"\t"old[FNR]"\t"now}
            END{if(FNR!=total)exit 1}' "$PERF/inventory/$tab" "$tab" >> changes.tsv
    done
done
wc -l changes.tsv; head -6 changes.tsv
```

## Call controls

Use a fresh directory with both C files, the same `NEW` and pinned
Clang on PATH.

```bash
SRC=rot.c
LAST=1
TAGS="clang cc opt strict"
MODES="c17 gnu17"
set -euo pipefail
export LC_ALL=C
printf 'source\tdriver\tmode\tcompile\tlink\trun\tmessages\n' > results.tsv
for SRC in rot.c rot-runtime.c; do
    for tag in $TAGS; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2) ;;
            clang) args=(clang -O2) ;;
            cc) args=("$NEW/buster-cc") ;;
            opt) args=("$NEW/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$NEW/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for mode in $MODES; do
            flags=("-std=$mode")
            if [[ "$mode" == c* ]]; then flags+=(-pedantic-errors); fi
            obj=$SRC.$tag.$mode.o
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
            printf '%s\t%s\t%s\t%d\t%s\t%s\t%s\n' "$SRC" "$tag" "$mode" "$compile" "$link" "$run" "${details:--}" >> results.tsv
        done
    done
done
```
