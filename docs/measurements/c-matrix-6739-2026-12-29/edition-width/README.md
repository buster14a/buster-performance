# Control flow, qualifiers, literal types and C23 initialization

[Selector under test](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
· [Environment](../README.md). For each source and dialect the reference
compilers are GCC 16.2.0 and Clang 23.1.4. The Buster columns are independent
cc, opt and opt with fallback disabled.

| Source | Cases and results | Dialects | DeepSeek Flash draft job |
| --- | ---: | --- | --- |
| [ccontrol90](ccontrol90/ccontrol90.c) | [16](ccontrol90/results.tsv) | c90 gnu90 | 261229-080416-fdd7 |
| [cqual99](cqual99/cqual99.c) | [16](cqual99/results.tsv) | c99 gnu99 | 261229-080421-99b3 |
| [cboolconv](cboolconv/cboolconv.c) | [16](cboolconv/results.tsv) | c99 gnu99 | 261229-075420-7108 |
| [cbitfield](cbitfield/cbitfield.c) | [16](cbitfield/results.tsv) | c99 gnu99 | 261229-074040-e706 |
| [carrparam](carrparam/carrparam.c) | [16](carrparam/results.tsv) | c99 gnu99 | 261229-075428-d058 |
| [cfloat11](cfloat11/cfloat11.c) | [16](cfloat11/results.tsv) | c11 gnu11 | 261229-074035-8629 |
| [cstr16](cstr16/cstr16.c) | [16](cstr16/results.tsv) | c11 gnu11 | 261229-080426-7998 |
| [cempty](cempty/cempty.c) | [16](cempty/results.tsv) | c23 gnu23 | 261229-074029-3b64 |
| [cstdver](cstdver/cstdver.c) | [16](cstdver/results.tsv) | c23 gnu23 | 261229-074045-a6ab |
| [stddef23](stddef23/stddef23.c) | [6](stddef23/results.tsv) | c23 gnu23 | coordinator |

Both references pass all 144 main cases per mode family. Each regular
Buster driver passes 138. Strict opt passes 132. The 60 additional
stddef23 observations below are separate. All 1,500 commands have a
result, including refusals.

* C90 control flow and C99 qualifiers and bit-fields pass throughout.
  The checked C90 source corrects the expected sum and final counter in
  the draft of case 16. The two loops add 1 + 2 + 11 + 12 and stop with
  both counters at three.
* Both normal drivers pass the 16 Boolean conversion and 16 adjusted array
  parameter programs. With fallback disabled the optimizer rejects complex
  operands in 6–8 of the former and variable row strides in 7–9 of the latter.
* All 16 C11 literal cases pass, including UTF-16 surrogate pairs in string
  literals. The floating cases pass except 12 and 13, which encounter
  missing `__builtin_flt_rounds` (#6882) and `__builtin_huge_valf` (#6782)
  respectively. A first error can mask later gaps.
* The 16 empty initializers pass except 14, a VLA in a loop (#6881).
  In the C23 integer header group, 2 fails on the missing Boolean width
  predefine (#6884). Cases 13 and 14 fail in the standard header.

## Isolating two apparent width failures

All six [additional controls](stddef23/stddef23.c) pass on both references.
Buster passes 2, 3 and 6. The width macros work with the needed typedefs
requested individually and with the intrinsic type names. Cases 1, 4 and 5
all fail in both Buster drivers. The pinned Clang `<stddef.h>` requests
`__stddef_nullptr_t.h` from C23 onward, where line 26 uses
`typedef typeof(nullptr) nullptr_t;`. That same declaration in isolation
gives the same diagnostic. Retest the complete header after integrating
#6765 and #6772. Internal header selectors here are diagnostic controls.

## Reproduce

Use the compiler paths from the parent report. Run from a fresh directory
per file. Select SRC, LAST and MODES from the table.

```bash
SRC=ccontrol90.c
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
