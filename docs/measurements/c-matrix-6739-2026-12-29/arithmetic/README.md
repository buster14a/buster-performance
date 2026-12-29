# SSE2 arithmetic, pack and unpack

[Candidate d2b5f3ee1](https://github.com/buster14a/buster/commit/d2b5f3ee1958e9ddf6cc4cb593749b3085747073)
on Linux x86-64 · [build and hashes](https://github.com/buster14a/buster-performance/tree/98ba02e30f/docs/measurements/c-compat-6739-2026-12-29/gates/6787/review-d2b5f3ee1)
· [320 observations](operations.tsv) · [isolated disassembly](apply.txt)

## Header calls

Each operation has four input sets. See the per-file results below for
diagnostics and optimizer listings. `main_insns` records selected packed
instruction names in main only. Loads, helper calls, inlining and other
scalar code need separate inspection. All 64 cases pass GCC 16.2.0 and
Clang 23.1.4. The Wavefront results use Clang's public emmintrin.h.

| Source | Cases | Operation | Wavefront result |
| --- | --- | --- | --- |
| csatadd | 1–16 | Signed byte, signed word, unsigned byte and unsigned word saturating add | All refuse __builtin_elementwise_add_sat |
| csatsub | 1–16 | Same order for saturating subtract | All refuse __builtin_elementwise_sub_sat |
| cavg | 1–8 | Unsigned byte and word rounded average | All refuse pavgb128 or pavgw128 |
| cavg | 9–12 | Sum of absolute byte differences | All refuse psadbw128 |
| cavg | 13–16 | Pairwise signed word products summed into dwords | All refuse pmaddwd128 |
| cpackv | 1–12 | Narrow signed words to signed bytes, signed dwords to signed words, signed words to unsigned bytes | All refuse packsswb128, packssdw128 or packuswb128 |
| cpackv | 13–16 | Interleave low bytes | 4/4 correct in cc and opt with main at O0, strict refuses all four |

The abbreviated x86 names above take the `__builtin_ia32_` prefix.
Check the [profile-specific header mappings](../index/README.md) for
other implementations of each public function. These observations cover
dynamic values. Immediate checking, static initialization and other ISA
profiles require independent controls.

## Isolating the fallback

* In cunpack, all five configurations pass the isolated intrinsic.
  The optimizing driver emits `punpcklbw` inside apply with and without
  strict mode. The ordinary driver calls the header helper.
* cpackmini passes all 20 checks with five explicit initializer elements.
  In cpackiso, all eight even-numbered cases optimize successfully. The
  eight odd cases use the 32-element initializer. They all fall back,
  including the four that replace the intrinsic with a scalar loop.
* cpackhdr uses **no intrinsic**. Only case 3 combines the full list and
  the header. It reaches the same unsupported B1 sink token in C17 and
  GNU17. With identical arithmetic, cases 1, 2 and 4 optimize. This is
  relevant to the packed initializer investigation in #6593. It does
  not by itself prove the same internal token is responsible.
* ctab, cbyte and cplain probe array lengths, unsigned byte values,
  initializer lengths and interleaving without that header. All 480
  checks pass. These controls narrow what to investigate before crediting
  strict optimization on the full public-call sample.

## Fixtures and reproduction

The case count links to a TSV of compile, link and process statuses.
The job field identifies the DeepSeek Flash fixture or the coordinator's
reduction. Each source runs independently. Use a fresh copy of the
source directory, set `NEW` to the candidate gate binary directory and
`ORACLE` to pinned GCC, with pinned Clang first in PATH. Set `SRC` to
the group name plus .c, `LAST` to the case count, and `MODES` to the
space-separated modes from the row.

| Group | Cases | Modes | Job |
| --- | --- | --- | --- |
| [csatadd](csatadd/csatadd.c) | [16](csatadd/results.tsv) | gnu17 | 261229-054950-1bd3 |
| [csatsub](csatsub/csatsub.c) | [16](csatsub/results.tsv) | gnu17 | 261229-054958-f21c |
| [cavg](cavg/cavg.c) | [16](cavg/results.tsv) | gnu17 | 261229-055003-5b3d |
| [cpackv](cpackv/cpackv.c) | [16](cpackv/results.tsv) | gnu17 | 261229-055008-f29d |
| [cunpack](cunpack/cunpack.c) | [1](cunpack/results.tsv) | gnu17 | coordinator |
| [cpackmini](cpackmini/cpackmini.c) | [4](cpackmini/results.tsv) | gnu17 | coordinator |
| [cpackiso](cpackiso/cpackiso.c) | [16](cpackiso/results.tsv) | gnu17 | coordinator |
| [cpackhdr](cpackhdr/cpackhdr.c) | [4](cpackhdr/results.tsv) | c17 gnu17 | coordinator |
| [ctab](ctab/ctab.c) | [16](ctab/results.tsv) | c17 gnu17 | coordinator |
| [cbyte](cbyte/cbyte.c) | [16](cbyte/results.tsv) | c17 gnu17 | coordinator |
| [cplain](cplain/cplain.c) | [16](cplain/results.tsv) | c17 gnu17 | coordinator |

```bash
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

With those objects present, run in the directory containing the groups.

```bash
set -euo pipefail
export LC_ALL=C
printf 'name\tcase\tdriver\tcompile\tlink\trun\tmain_insns\n' > operations.tsv
declare -a op=(_mm_adds_epi8 _mm_adds_epi16 _mm_adds_epu8 _mm_adds_epu16 _mm_subs_epi8 _mm_subs_epi16 _mm_subs_epu8 _mm_subs_epu16 _mm_avg_epu8 _mm_avg_epu16 _mm_sad_epu8 _mm_madd_epi16 _mm_packs_epi16 _mm_packs_epi32 _mm_packus_epi16 _mm_unpacklo_epi8)
offset=0
for group in csatadd csatsub cavg cpackv; do
    while IFS=$'\t' read -r k tag mode build link run rest;do
        if [[ $k == case ]]; then continue;fi
        o="$group/$k.$tag.$mode.o"
        insns=-
        if [[ $build == 0 ]];then
            test -s "$o"
            insns=$(objdump -d --disassemble=main --no-show-raw-insn "$o" | awk '/^[ ]*[0-9a-f]+:/ && $2~/^v?p(add|sub|avg|sad|madd|ack|unpck)/{print $2}'|sort -u|paste -sd , -)
            insns=${insns:-none}
        fi
        printf '%s\t%s\t%s\t%s\t%s\t%s\t%s\n' "${op[$(((k-1)/4+offset))]}" "$k" "$tag" "$build" "$link" "$run" "$insns" >>operations.tsv
    done < "$group/results.tsv"
    offset=$((offset+4))
done
test "$(wc -l < operations.tsv)" -eq 321
set -euo pipefail
export LC_ALL=C
(
    cd cunpack
    for tag in gcc clang cc opt strict; do
        objdump -d --no-show-raw-insn --disassemble=apply "1.$tag.gnu17.o"
    done
) > apply.txt
```
