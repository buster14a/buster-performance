# Bit reversal at c97f249f3

[Change for #6753](https://github.com/buster14a/buster/commit/c97f249f33c4a1c1384d26ef64eda2efbeca43fb)
· [Local gate](wf_gates.log) · [Binary hashes](binary-sha256.txt) ·
[Independent program](reverse.c) · [All 96 results](results.tsv)

All 16 gates passed on a source export based on `e896d92e6`.
Use the [same build](../6741/README.md) with the candidate source.

| Case | Name | Argument and result on LP64 | Values per run | Programs passed |
| ---: | --- | --- | ---: | ---: |
| 1 | `__builtin_bitreverse8` | unsigned char | 256 | 24/24 |
| 2 | `__builtin_bitreverse16` | unsigned short | 65,536 | 24/24 |
| 3 | `__builtin_bitreverse32` | unsigned int | 68 | 24/24 |
| 4 | `__builtin_bitreverse64` | unsigned long | 132 | 24/24 |

Clang 23.1.4 and both Buster drivers ran the independent program under
GNU17 and C17 with pedantic errors. A fourth configuration requires
strict optimization and verified lowering. Each configuration exercises
three contexts. All run the expression checks. One adds a file-scope
initializer and one adds a static assertion. No fallback was observed.
See the [original query matrix](../../inventory/README.md) for the GCC
16.2.0 disagreement.

The expected result is formed one bit at a time. Each case checks
the type, an unevaluated operand, one volatile read with an increment
counter, a direct call, a separate function and two reversals. The
8- and 16-bit loops visit every input. The wider cases use a single
bit at each position, the complement of each such value, zeros, ones
and both alternating patterns. Those are sampled controls.

Exactly these four query names changed across all profiles producing
answers. All other identifiers had the same answer or the same lack
of an answer at the two source pins.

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
SLICE=bitreverse-q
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

Use a fresh directory with `reverse.c`, the same `NEW` and pinned
Clang on PATH.

```bash
SRC=reverse.c
LAST=4
TAGS="clang cc opt strict"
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
```
