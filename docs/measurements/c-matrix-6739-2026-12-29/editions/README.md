# ISO and corresponding GNU edition controls

[Selector 5dbde77e6](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
· [Gate and driver hashes](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6)
· [Standard sources](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/standards)

These 1,280 observations cover 128 cases in two modes and five configurations
on Linux x86-64. The ISO modes include `-pedantic-errors`. GNU modes retain
their ordinary diagnostic policy. Scores below are successful builds, links
and results per mode. A refusal, a missing operator and a wrong result all
remain gaps.

| Group | Applicable feature | GCC 16.2.0 | Clang 23.1.4 | cc | opt | Strict opt |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| cstrings | C90 narrow string literals | 16 | 16 | 16 | 16 | 16 |
| cfunc90 | C90 function pointers, promotions and old-style definitions | 16 | 15 ISO, 16 GNU | 16 | 16 | 16 |
| carray | C99 designators and mixed initializers | 16 | 16 | 16 | 16 | 16 |
| cfunc | C99 declarators and function pointers | 16 | 16 | 16 | 16 | 16 |
| cvlasize | C99 variable length arrays, typedefs and sizeof | 16 | 16 | 16 | 16 | 1 |
| cstruct | C11 aggregate layout and anonymous members | 16 | 16 | 16 | 16 | 16 |
| calign | C11 alignment specifiers and queries | 16 | 16 | 16 | 16 | 16 |
| cembed | C23 binary resources and availability | 16 | 16 | 0 | 0 | 0 |

## Differences and follow-up

* Clang diagnoses the empty parameter list in the old-style definition
  in cfunc90 case 12 with `-Werror,-Wstrict-prototypes` under the ISO
  flags. The same source passes GNU90. GCC and Buster pass both modes.
  I corrected the fixture's comparison with a null pointer in case 6
  before recording this run.
* Strict optimization passes cvlasize case 14, where the array parameter
  adjusts to a pointer. The other cases require support for variable
  extents, typedefs, saved evaluations or automatic array storage.
  Preserve normal results and check optimized lowering independently.
* Cases 1–12 in cembed are active `#embed` forms including empty files,
  limits, prefix and suffix tokens, if_empty and macro expansion.
  Both Buster drivers reject these directives. Cases 13–15 return 2
  because `__has_embed` is missing. Case 16 returns 1 for the missing
  constants. I added separator tokens to the prefix and suffix fixtures
  and made operator tests independent of the named constants. A comparison
  of two undefined values can otherwise look like success in a conditional.
  Both references agree on resource states and byte values.

## Reproduce

The initial controls came from DeepSeek Flash. The case count links to
all 160 rows in that group. Use the source in a fresh directory, set
`SRC` to the group name followed by .c and set `MODES` to its two modes.
For cembed, first run `printf 'ABCD' > data.bin` and `: > empty.bin`.
Leave __buster_missing_6739.bin absent. The four-byte file has no newline.

| Source | Cases | Modes | Job |
| --- | --- | --- | --- |
| [cstrings](cstrings/cstrings.c) | [16](cstrings/results.tsv) | c90 gnu90 | 261229-060059-fd01 |
| [cfunc90](cfunc90/cfunc90.c) | [16](cfunc90/results.tsv) | c90 gnu90 | 261229-061321-4d30 |
| [carray](carray/carray.c) | [16](carray/results.tsv) | c99 gnu99 | 261229-060046-5824 |
| [cfunc](cfunc/cfunc.c) | [16](cfunc/results.tsv) | c99 gnu99 | 261229-060054-abf9 |
| [cvlasize](cvlasize/cvlasize.c) | [16](cvlasize/results.tsv) | c99 gnu99 | 261229-061316-7860 |
| [cstruct](cstruct/cstruct.c) | [16](cstruct/results.tsv) | c11 gnu11 | 261229-060037-8f02 |
| [calign](calign/calign.c) | [16](calign/results.tsv) | c11 gnu11 | 261229-061311-3be6 |
| [cembed](cembed/cembed.c) | [16](cembed/results.tsv) | c23 gnu23 | 261229-061326-c4ec |

Set `NEW` to the gate binaries directory, `ORACLE` to pinned GCC and
put pinned Clang first in PATH. Each object is compiled separately.
A dash indicates no execution or no message, according to the column.

```bash
LAST=16
TAGS="gcc clang cc opt strict"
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
