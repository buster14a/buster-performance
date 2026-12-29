# Four C language controls on selector 5dbde77e6

[Exact build](../../gates/6740/review-5dbde77e6/README.md) · Linux x86-64.
The following 720 observations apply only to the selector and its ancestors.
Columns count programs that returned the expected result in each mode.
A matching value can still hide an ignored attribute or absent query.

| Probe | Modes in order | GCC 16.2.0 | Clang 23.1.4 | buster-cc | buster-opt | strict |
| --- | --- | --- | --- | --- | --- | --- |
| [Byte reversal](cbswap/cbswap.c) · [data](cbswap/results.tsv) | GNU17 | 16 | 0 | 0 | 0 | 0 |
| [Macro save](cmacros/cmacros.c) · [data](cmacros/results.tsv) | C17, GNU17 | 16, 16 | 16, 16 | 10, 10 | 10, 10 | 10, 10 |
| [Standard attributes](cstdattr/cstdattr.c) · [data](cstdattr/results.tsv) | C23, GNU23 | 16, 16 | 16, 16 | 0, 0 | 0, 0 | 0, 0 |
| [Keyword queries](cidquery/cidquery.c) · [data](cidquery/results.tsv) | C17, GNU17, C23, GNU23 | 0, 0, 0, 0 | 16, 16, 16, 16 | 2, 4, 2, 4 | 2, 4, 2, 4 | 2, 4, 2, 4 |

* #6758. GCC supports `__builtin_bswap128`. Bit zero moves to bit
  120 with its byte. Check single evaluation, all byte positions, type,
  static assertions and static initialization. Clang and Buster reject
  these uses.
* #6810. Buster handles direct pushes and pops of macros. Cases 3, 4,
  6, 8, 10 and 12 use the pragma operator and fail translation.
* #6773. Cases 14 and 15 attach unsequenced and reproducible to function
  declarators. Clang warns and ignores them. Successfully executing the
  function bodies does not demonstrate optimization semantics. Other cases
  exercise placement and parsing. Separate warning and effect probes remain
  necessary for the attributes themselves.
* #6800. Clang distinguishes plain identifiers from keywords. GCC rejects
  the query. Buster accepts some cases that compare against zero.
  These matches do not establish support. In the first two modes 14 and
  12 checks respectively return wrong answers in each Buster configuration.
  In the C23 modes other missing features prevent translation of ten
  and nine cases. Isolate the preprocessor query from declarations before
  evaluating a fix.

## Reproduction

In a fresh directory per source, set NEW to the selector drivers,
ORACLE to the GCC binary and put Clang on PATH. Use one of these four
parameter blocks, then run the common loop. ISO profiles use pedantic
errors. The stronger optimizer configuration disallows fallback.

```bash
SRC=cbswap.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="gnu17"
```

```bash
SRC=cmacros.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17"
```

```bash
SRC=cstdattr.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c23 gnu23"
```

```bash
SRC=cidquery.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c17 gnu17 c23 gnu23"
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
