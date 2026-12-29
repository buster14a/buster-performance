# Pointer, call, floating and alignment controls

[Selector under test](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
· [Build and environment](../README.md). These 1,280 observations cover 128
programs in two dialects each with five compiler configurations.

| Source | Cases and results | Dialects | DeepSeek Flash draft job |
| --- | ---: | --- | --- |
| [cptr](cptr/cptr.c) | [16](cptr/results.tsv) | c90 gnu90 | 261229-065644-beaf |
| [cfam](cfam/cfam.c) | [16](cfam/results.tsv) | c99 gnu99 | 261229-065633-3c20 |
| [cucn](cucn/cucn.c) | [16](cucn/results.tsv) | c99 gnu99 | 261229-065638-9d7f |
| [cshort](cshort/cshort.c) | [16](cshort/results.tsv) | c90 gnu90 | 261229-070351-1f18 |
| [cfp99](cfp99/cfp99.c) | [16](cfp99/results.tsv) | c99 gnu99 | 261229-070357-70c0 |
| [ccall99](ccall99/ccall99.c) | [16](ccall99/results.tsv) | c99 gnu99 | 261229-072034-e159 |
| [csalign](csalign/csalign.c) | [16](csalign/results.tsv) | c11 gnu11 | 261229-072044-59b7 |
| [cbool11](cbool11/cbool11.c) | [16](cbool11/results.tsv) | c11 gnu11 | 261229-072039-2bb6 |

## Findings

Both Buster drivers and the two oracles pass every pointer arithmetic, flexible
array member, short-circuit, alignment and conditional pointer type program.
For the C90 pointer arithmetic control use the checked source here, which fixes
the expected value for `q[2]` in the initial draft. The over-aligned controls
include 32- and 64-byte objects on this target. A passing value observes the
address used on this run. It cannot alone prove a general layout rule.

* In C99 and GNU99 the two references pass all 16 universal character name
  cases. Buster rejects identifiers in 1–8 and passes literal escapes in 9–16
  in both drivers and strict optimization. See #5915.
* Hexadecimal floating constants pass with both normal drivers and references.
  Strict optimization rejects 8 and 16, which exercise signed zero.
* All 16 call controls pass in both Buster drivers, strict optimization and GCC
  in both modes. Clang passes all 16 in GNU99. With C99 and `-pedantic-errors`
  it rejects the non-prototype declaration in 5 under `-Wstrict-prototypes`.
  This difference is separate from the C23 prototype change.

For each set of modes in the table each normal Buster driver passes 120/128.
With fallback disabled the optimizer passes 118/128. GCC passes all 128 and
Clang passes 127 in ISO modes and 128 in GNU modes. The counts apply to these
specific programs, including their ABI assumptions.

## Reproduction

In a fresh directory per source with the compiler paths from the parent report,
copy the source and substitute the file and dialects from the table.

```bash
SRC=cptr.c
LAST=16
TAGS="gcc clang cc opt strict"
MODES="c90 gnu90"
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
