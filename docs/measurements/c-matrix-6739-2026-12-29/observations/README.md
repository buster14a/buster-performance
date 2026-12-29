# C17 and C23 controls and public SSE2 arithmetic

[Reference compilers](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/inventory) are GCC 16.2.0 and Clang 23.1.4.
All results are for Linux x86-64. Successful reference programs return zero.
The configurations for each Buster build are buster-cc, buster-opt with
`-O2 --opt-list --opt-verify`, and the latter with `--opt-strict`.

## Main after the integer constant reader

[Results](bits/results.tsv) · [inputs](bits/bit.c) · [binary hashes](bits/sums.txt)
· [source a971d14ad](https://github.com/buster14a/buster/commit/a971d14adec5365b542b705a0b7edf84895f039e).

| At -std=c17 | Type via _Generic | Static assertion | Volatile runtime |
| --- | ---: | ---: | ---: |
| GCC and Clang, each | 21/21 | 21/21 | 21/21 |
| buster-cc | 21/21 | 21/21 | 18/21 |
| buster-opt | 21/21 | 21/21 | 18/21 |
| buster-opt strict | 21/21 | 21/21 | 18/21 |

All 21 static assertions previously failed at
[ddd68523f](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/controls/bits). The runtime gaps are
`__builtin_clrsb`, `__builtin_clrsbl` and `__builtin_clrsbll`. Each
still needs the [#6794](https://github.com/buster14a/buster/pull/6794) change.
The type test uses constants. Its success cannot establish the callable
interface with nonconstant inputs. Run the linked baseline procedure for
`bit.c` with `BASE` set to the fresh build of a971d14ad shown below.

## C23 controls

[Selector 5dbde77e6](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/gates/6740/review-5dbde77e6) ·
[keyword branch b3af29a8f](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/gates/6764).
All five configurations pass all 16 [variadic cases](cvaopt/results.tsv)
at the selector in both C23 with pedantic errors and GNU23. The tests cover
omission, an empty argument, expansion to nothing, grouping, stringification,
pasting, rescanning and forwarding. For [assertions and integers](cstatic/results.tsv)
both references pass all 16 in each mode. All three Buster configurations
fail cases 1, 2, 3 and 5 on the undeclared name `true`. With
[the keyword branch](cstatic/keywords.tsv) all 16 pass per configuration
and mode. The [conditional pointer review](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/gates/6764/review)
remains a separate blocker.

## SSE2 at d2b5f3ee1

[Source and drivers](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/gates/6787/review-d2b5f3ee1)
· [160 observations and instructions](operations.tsv)
· [min/max inputs](cminmax/cminmax.c) and [listings](cminmax/results.tsv)
· [multiply inputs](cmul/cmul.c) and [listings](cmul/results.tsv).

All eight functions are declared by `<emmintrin.h>`. Both references
pass every GNU17 case. Each Buster configuration gives the same results.
The test uses aligned storage for unaligned load/store intrinsics, reads
volatile input and compares all output lanes to scalar calculations.

| Cases | API | cc | opt | strict | Observed lowering or blocker |
| --- | --- | ---: | ---: | ---: | --- |
| cminmax 1–4 | `_mm_min_epi16` | 0 | 0 | 0 | unknown `__builtin_elementwise_min` |
| cminmax 5–8 | `_mm_max_epi16` | 0 | 0 | 0 | unknown `__builtin_elementwise_max` |
| cminmax 9–12 | `_mm_min_epu8` | 0 | 0 | 0 | unknown `__builtin_elementwise_min` |
| cminmax 13–16 | `_mm_max_epu8` | 0 | 0 | 0 | unknown `__builtin_elementwise_max` |
| cmul 1–4 | `_mm_mullo_epi16` | 4 | 4 | 4 | pmullw |
| cmul 5–8 | `_mm_mulhi_epi16` | 0 | 0 | 0 | unknown `__builtin_ia32_pmulhw128` |
| cmul 9–12 | `_mm_mulhi_epu16` | 0 | 0 | 0 | unknown `__builtin_ia32_pmulhuw128` |
| cmul 13–16 | `_mm_mul_epu32` | 4 | 4 | 4 | pmuludq |

The last column of `operations.tsv` lists matching mnemonics from GNU
objdump 2.44 in main, including any from the oracle. The value results
establish behavior on these inputs. ISA gating, direct calls and folding
need separate tests. For min/max GCC's header uses x86-specific names
while Clang's uses generic elementwise builtins. See the [declarations](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/headers).

## Reproduction

From an export of a971d14ad, use this Bash to build the main drivers
with pinned Clang. Use the same resource path as in the
[original build](https://github.com/buster14a/buster-performance/tree/df5c8fbe9f/docs/measurements/c-compat-6739-2026-12-29/README.md).

```bash
set -euo pipefail
OUT=$(mktemp -d)
mapfile -d '' -t arch < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
for app in cc opt; do
    read -ra cf <<<"$(awk -v d="buster-$app" '$1==d && $2=="compile"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    read -ra lf <<<"$(awk -v d="buster-$app" '$1==d && $2=="link"{ $1=$2=""; print }' src/buster/app/drivers.flags)"
    clang "${arch[@]}" "${cf[@]}" -Isrc -c "src/buster/app/$app.c" -o "$OUT/$app.o"
    clang "${arch[@]}" "$OUT/$app.o" "${lf[@]}" -o "$OUT/buster-$app"
done
(cd "$OUT" && sha256sum buster-cc buster-opt)
```

For each of the four other source folders use a fresh copy. Set NEW to
the directory containing the indicated candidate drivers, ORACLE to the
pinned GCC and use Clang 23.1.4 on PATH. Use a second clean copy of
`cstatic` for the keyword branch and rename that table to `keywords.tsv`.

```bash
SRC="${PWD##*/}.c"
case "$SRC" in
    cminmax.c|cmul.c) MODES=gnu17 ;;
    cstatic.c|cvaopt.c) MODES="c23 gnu23" ;;
    *) exit 2 ;;
esac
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

From the parent directory after compiling `cminmax` and `cmul` run this Bash.

```bash
set -euo pipefail
export LC_ALL=C
printf 'name\tcase\tdriver\tcompile\tlink\trun\tmain_insns\n' > operations.tsv
declare -a op=(_mm_min_epi16 _mm_max_epi16 _mm_min_epu8 _mm_max_epu8 _mm_mullo_epi16 _mm_mulhi_epi16 _mm_mulhi_epu16 _mm_mul_epu32)
for group in cminmax cmul; do
    offset=0
    if [[ $group == cmul ]];then offset=4;fi
    while IFS=$'\t' read -r k tag mode build link run rest;do
        if [[ $k == case ]]; then continue;fi
        o="$group/$k.$tag.$mode.o"
        insns=-
        if [[ $build == 0 ]];then
            test -s "$o"
            insns=$(objdump -d --disassemble=main --no-show-raw-insn "$o" | awk '/^[ ]*[0-9a-f]+:/ && $2~/^v?p(mul|min|max)/{print $2}'|sort -u|paste -sd , -)
            insns=${insns:-none}
        fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${op[$(((k-1)/4+offset))]}" "$k" "$tag" "$build" "$link" "$run" "$insns" >>operations.tsv
    done < "$group/results.tsv"
done
test "$(wc -l < operations.tsv)" -eq 161
```
