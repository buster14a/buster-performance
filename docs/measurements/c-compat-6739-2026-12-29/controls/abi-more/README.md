# Additional System V AMD64 caller and callee controls

[Source at ddd68523f and builds](../../README.md) · [Earlier six cases](../abi/README.md)
· [New caller and callee](abi_more.c) · [Each compilation](compile.tsv)
· [Each pairing](runs.tsv)

Of 80 compilations, 78 succeeded. There were 191 successful links and runs,
including all 32 reference-only pairs. Nine pairings require one or both of
the two unavailable objects. These were never run. Each row crosses GCC 16.2.0,
Clang 23.1.4, buster-cc, buster-opt -O2 and the same optimizer with fallback
forbidden, using separate objects and GNU17. The source came from DeepSeek
job `261229-020416-a995`. The coordinator reviewed and ran the cross-product.

| Case | Boundary | Required observation | Pairs passed |
| ---: | --- | --- | ---: |
| 1 | Scalar long double | Retain the increment of 2⁻⁶⁰ lost in double | 25/25 |
| 2 | Record containing one long double | Size 16, retain both low bits at 2⁻⁶⁰ and 2⁻⁶¹ | 25/25 |
| 3 | 16-byte vector of four floats | Lane differences 0.5, 1.75, 2.25, 2.5 | 25/25 |
| 4 | Five-byte packed record containing an unaligned integer | Return tag 0x12 and value 0x1336597c | 25/25 |
| 5 | Mixed record with integer registers exhausted | Weighted result 355 including two later doubles | 25/25 |
| 6 | Mixed record with SSE registers exhausted | Weighted result 4204 including two later longs | 25/25 |
| 7 | Variadic long double, double, long and mixed record | Weighted result 126 | 25/25 |
| 8 | Complex double arguments and result | Real part 3.5, imaginary part −2.5 | 16/25 |

For case 8, both optimized roles use O0 in the regular profile. Both are refused
under `--opt-strict`. This leaves optimized complex lowering open. Do not count
the nine missing links as ABI failures or successes. These observations concern
the Linux LP64 target with the default ISA. Other vector widths, over-alignment,
homogeneous and heterogeneous unions, bit fields, and foreign calling conventions
require separate tests.

## Reproduction

Set `BASE` to the baseline driver directory and `ORACLE` to GCC 16.2.0, use
the pinned Clang headers and binaries and start in this directory. Set `WORK`
to a fresh scratch directory.

```bash
mkdir "$WORK/abi-more"
cp abi_more.c "$WORK/abi-more/"
set -euo pipefail
cd "$WORK/abi-more"
export LC_ALL=C
printf 'case\tdriver\trole\texit\tdetails\n' > compile.tsv
printf 'case\tcaller\tcallee\tlink\trun\n' > runs.tsv
tags=(gcc clang cc opt strict)
for k in 1 2 3 4 5 6 7 8; do
    for tag in "${tags[@]}"; do
        case "$tag" in
            gcc) args=("$ORACLE" -O2 -Wall -Wextra -Werror) ;;
            clang) args=(clang -O2 -Wall -Wextra -Werror) ;;
            cc) args=("$BASE/buster-cc") ;;
            opt) args=("$BASE/buster-opt" -O2 --opt-list --opt-verify) ;;
            strict) args=("$BASE/buster-opt" -O2 --opt-strict --opt-list --opt-verify) ;;
        esac
        for role in caller callee; do
            flags=(-std=gnu17 "-DBUSTER_CASE=$k")
            if test "$role" = caller; then flags+=(-DBUSTER_CALLER); fi
            obj=$k.$tag.$role.o
            rc=0
            "${args[@]}" "${flags[@]}" -c abi_more.c -o "$obj" > "$obj.log" 2>&1 || rc=$?
            details=$(tr '\t' ' ' < "$obj.log" | paste -sd '|' -)
            printf '%s\t%s\t%s\t%d\t%s\n' "$k" "$tag" "$role" "$rc" "${details:--}" >> compile.tsv
            if test "$rc" = 0; then test -s "$obj"; else test ! -f "$obj"; fi
        done
    done
    for a in "${tags[@]}"; do
        for b in "${tags[@]}"; do
            link=-
            run=-
            if test -f "$k.$a.caller.o" && test -f "$k.$b.callee.o"; then
                link=0
                clang -no-pie "$k.$a.caller.o" "$k.$b.callee.o" -o pair || link=$?
                if test "$link" = 0; then
                    run=0
                    ./pair || run=$?
                fi
            fi
            printf '%s\t%s\t%s\t%s\t%s\n' "$k" "$a" "$b" "$link" "$run" >> runs.tsv
        done
    done
done
```
