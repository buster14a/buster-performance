# Independent C23 controls on the selector

[Selector at 5dbde77e6](../../gates/6740/review-5dbde77e6/README.md) ·
[Binary hashes](binary-sha256.txt) · [Clause index](../../standards/README.md)

Each cell is the number of programs that compile, link and return zero out
of 16. The GCC 16.2.0 and Clang 23.1.4 references pass all 128 programs in
each mode. The Buster columns give C23 with pedantic errors, then GNU23.
These figures describe the selector alone, before the feature branches.

| Issue | Source | Results | buster-cc | buster-opt | strict optimizer |
| --- | --- | --- | ---: | ---: | ---: |
| [#6765](https://github.com/buster14a/buster/issues/6765) | [typeof and typeof_unqual](ctypeof/ctypeof.c) | [observations](ctypeof/results.tsv) | 0 / 10 | 0 / 10 | 0 / 10 |
| [#6766](https://github.com/buster14a/buster/issues/6766) | [digit separators](cdigit/cdigit.c) | [observations](cdigit/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |
| [#6767](https://github.com/buster14a/buster/issues/6767) | [bit-precise integers](cbitint/cbitint.c) | [observations](cbitint/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |
| [#6768](https://github.com/buster14a/buster/issues/6768) | [variadics](cvastart/cvastart.c) | [observations](cvastart/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |
| [#6769](https://github.com/buster14a/buster/issues/6769) | [UTF-8 character and string forms](cu8/cu8.c) | [observations](cu8/results.tsv) | 9 / 9 | 9 / 9 | 9 / 9 |
| [#6770](https://github.com/buster14a/buster/issues/6770) | [fixed enums](cenum/cenum.c) | [observations](cenum/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |
| [#6771](https://github.com/buster14a/buster/issues/6771) | [constexpr objects](cconstexpr/cconstexpr.c) | [observations](cconstexpr/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |
| [#6772](https://github.com/buster14a/buster/issues/6772) | [nullptr](cnullptr/cnullptr.c) | [observations](cnullptr/results.tsv) | 0 / 0 | 0 / 0 | 0 / 0 |

All 1,280 observations have separate compile, link, exit and diagnostic
fields. A dash in a result field means the step was not reached. A
refusal of one of these valid programs earns no credit. Strict optimization
disallows falling back, while `-pedantic-errors` concerns language diagnostics.

- The GNU23 `typeof` cases that pass are 1–9 and 16. Cases 10–15 require
  unqualification. ISO mode fails even the plain spelling on this source.
- In the UTF-8 sample 1–4 fail to compile. Cases 5, 6 and 15 compile and
  return one. The others cover initialization, payload and lengths.
  [A separate test](str-u8/str.c) and its [30 rows](str-u8/results.tsv)
  isolate [#6830](https://github.com/buster14a/buster/issues/6830).
  The test returns zero when the array element type is unsigned char.
  Both references return one in C11, GNU11, C17 and GNU17 and zero in
  C23 and GNU23. All Buster configurations return one in all six modes.
  See N3220 6.4.5 paragraph 6.
- Ordinary bit-precise values keep their type under unary plus. In particular
  two unsigned one-bit operands add modulo two. Adding an ordinary int
  instead tests the usual arithmetic conversions. The constexpr controls
  use array extents and member accesses where permitted, without requiring
  indexed reads of array elements as integer constant expressions.

## Reproduction

Use the [reference tools](../../inventory/README.md) and Linux x86-64.
Set `NEW` to the selector's retained gate directory and `ORACLE` to GCC.
In a fresh directory for each row, copy its C file and set `SRC` to its
basename. For str.c alone use `LAST=1` and
`MODES="c11 gnu11 c17 gnu17 c23 gnu23"` in place of the defaults.

```bash
LAST=16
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

DeepSeek V4.1 Flash supplied initial fixture drafts in table order in jobs
`261229-034244-1d2d`, `261229-035946-baba`, `261229-041453-b081`, `261229-035950-5402`, `261229-035955-ad14`, `261229-041459-3565`, `261229-041503-e7e5`, `261229-041507-bc0b`.
The coordinator reviewed, corrected and exercised the sources.
