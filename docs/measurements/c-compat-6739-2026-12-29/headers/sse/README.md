# SSE2 integer API calls at ddd68523f

[Independent lane tests](sse.c) · [All 120 results](results.tsv) ·
[Undefined symbols and observed mnemonics](lowering.tsv) · [Header index](../README.md)

GNU17, Linux x86-64, default target. GCC 16.2.0 and Clang 23.1.4 ran all
24 cases successfully. Each Buster configuration ran 21, including the
strict optimizer. All 111 objects had no undefined symbols. A mnemonic
in the table can come from the checks around the intrinsic. An optimizer
can also fold the entire operation. Verify dedicated lowering separately
before making instruction selection claims.

| Case | Public intrinsic | Operands | Each Buster configuration |
| ---: | --- | --- | --- |
| 1 | `_mm_add_epi32` | `(a.v, b.v)` | pass |
| 2 | `_mm_sub_epi32` | `(a.v, b.v)` | pass |
| 3 | `_mm_and_si128` | `(a.v, b.v)` | pass |
| 4 | `_mm_or_si128` | `(a.v, b.v)` | pass |
| 5 | `_mm_xor_si128` | `(a.v, b.v)` | pass |
| 6 | `_mm_andnot_si128` | `(a.v, b.v)` | pass |
| 7 | `_mm_cmpeq_epi32` | `(a.v, b.v)` | pass |
| 8 | `_mm_cmpgt_epi32` | `(a.v, b.v)` | pass |
| 9 | `_mm_cmplt_epi32` | `(a.v, b.v)` | pass |
| 10 | `_mm_shuffle_epi32` | `(a.v, 0x1b)` | pass |
| 11 | `_mm_unpacklo_epi32` | `(a.v, b.v)` | pass |
| 12 | `_mm_unpackhi_epi32` | `(a.v, b.v)` | pass |
| 13 | `_mm_slli_epi32` | `(a.v, 2)` | refused |
| 14 | `_mm_srai_epi32` | `(b.v, 1)` | refused |
| 15 | `_mm_srli_epi32` | `(b.v, 1)` | refused |
| 16 | `_mm_set_epi32` | `(a.i[0], a.i[1], a.i[2], a.i[3])` | pass |
| 17 | `_mm_setr_epi32` | `(a.i[0], a.i[1], a.i[2], a.i[3])` | pass |
| 18 | `_mm_set1_epi32` | `(b.i[2])` | pass |
| 19 | `_mm_setzero_si128` | `()` | pass |
| 20 | `_mm_cvtsi32_si128` | `(b.i[1])` | pass |
| 21 | `_mm_loadu_si128` | `((const __m128i_u *)(const void *)&copy[1])` | pass |
| 22 | `_mm_load_si128` | `(&local.v)` | pass |
| 23 | `_mm_storeu_si128` | `((__m128i_u *)(void *)&copy[1], a.v)` | pass |
| 24 | `_mm_store_si128` | `(&out.v, a.v)` | pass |

The three shifts fail on `__builtin_ia32_pslldi128`,
`__builtin_ia32_psradi128` and `__builtin_ia32_psrldi128` respectively.
See [#6787](https://github.com/buster14a/buster/issues/6787). Include-only
tests of `emmintrin.h` succeeded. These calls cover selected lane inputs.
Edge counts, variable counts, other widths and different target profiles
remain separate work.

## Reproduction

Use the [pinned tools and builds](../../README.md) with the matching files
in a new directory. Set `NEW` to the baseline binaries, `ORACLE` to GCC 16.2.0
and put Clang 23.1.4 on PATH. The final column of each table of raw results
contains the diagnostics and optimizer listings separated by vertical bars.

```bash
SRC=sse.c
LAST=24
TAGS="gcc clang cc opt strict"
MODES="gnu17"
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


```bash
set -euo pipefail
export LC_ALL=C
printf 'case\tdriver\tundefined\tinstructions\n' > lowering.tsv
for k in $(seq 1 24); do
    for tag in gcc clang cc opt strict; do
        obj=$k.$tag.gnu17.o
        if test -s "$obj"; then
            calls=$(nm -u "$obj" | awk '{print $NF}' | sort -u | paste -sd, -)
            ops=$(objdump -d --no-show-raw-insn "$obj" | awk '$1~/^[0-9a-f]+:$/ {print $2}' | sort -u | paste -sd, -)
            printf '%s\t%s\t%s\t%s\n' "$k" "$tag" "${calls:--}" "${ops:--}" >> lowering.tsv
        fi
    done
done
```
