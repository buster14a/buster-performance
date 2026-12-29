# Additional C90 through C11 controls

[Selector 5dbde77e6](https://github.com/buster14a/buster/commit/5dbde77e685e18795abbf30436972ae6007c7830)
· [Gate and driver hashes](https://github.com/buster14a/buster-performance/tree/0e0a5fe92b/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6)
· [Standard sources](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/standards)

All 128 programs return zero in each of the two indicated modes under
GCC 16.2.0, Clang 23.1.4 and both Buster drivers on x86-64 Linux. The
112 programs outside the complex group also pass with strict optimization.
All 16 complex programs use the optimizer's O0 fallback in both modes.
The strict optimizer refuses them. [Detailed compiler messages](ccomplex99/results.tsv)
record this separately for each case. The next step is to check complex
lowering and compare the external helper calls.

| Source | Results by case | Mode pair | DeepSeek Flash job |
| --- | ---: | --- | --- |
| [cdiv90](cdiv90/cdiv90.c) | [16](cdiv90/results.tsv) | c90 gnu90 | 261229-062529-7230 |
| [calt95](calt95/calt95.c) | [16](calt95/results.tsv) | iso9899:199409 gnu90 | 261229-064756-bceb |
| [cbool99](cbool99/cbool99.c) | [16](cbool99/results.tsv) | c99 gnu99 | 261229-062519-689f |
| [ccomplex99](ccomplex99/ccomplex99.c) | [16](ccomplex99/results.tsv) | c99 gnu99 | 261229-062515-e579 |
| [ccompound](ccompound/ccompound.c) | [16](ccompound/results.tsv) | c99 gnu99 | 261229-064801-0866 |
| [cgen11](cgen11/cgen11.c) | [16](cgen11/results.tsv) | c11 gnu11 | 261229-062523-0811 |
| [ctls](ctls/ctls.c) | [16](ctls/results.tsv) | c11 gnu11 | 261229-064806-0cef |
| [cunion](cunion/cunion.c) | [16](cunion/results.tsv) | c11 gnu11 | 261229-064811-c5bc |

* cdiv90 covers integer arithmetic, promotions, wraparound and conditional
  evaluation. Implementation-defined C90 outcomes refer to the target above.
* calt95 exercises ISO 646 macros, alternative tokens, stringization,
  concatenation and nested subscripts. GNU90 supplies the GNU comparison.
* cbool99, ccomplex99 and ccompound cover scalar conversions, complex
  arithmetic, compound literals, array bounds, designators and lifetime.
* cgen11, ctls and cunion cover generic selection, static and external
  thread-local objects, aggregate members and copies. The TLS tests
  exercise one thread. Cross-thread isolation needs a separate control.

## Reproduce the 1,280 observations

Use the [same environment](../editions/README.md) with the selector build.
Run in a fresh directory per source with only the corresponding C file.
Set `SRC` and `MODES` from the row. The ISO and GNU modes differ in
diagnostic policy. The complex controls use the system math library.

```bash
LAST=16
TAGS="gcc clang cc opt strict"
libs=()
if [[ $SRC == ccomplex99.c ]]; then libs=(-lm); fi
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
            if [[ "$mode" != gnu* ]]; then flags+=(-pedantic-errors); fi
            obj=$k.$tag.$mode.o
            compile=0
            link=-
            run=-
            "${args[@]}" "${flags[@]}" -c "$SRC" -o "$obj" > "$obj.log" 2>&1 || compile=$?
            if [[ "$compile" = 0 ]]; then
                test -s "$obj"
                link=0
                clang -no-pie "$obj" "${libs[@]}" -o sample 2>> "$obj.log" || link=$?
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
