# Full array suite with the corrected zero-origin guard

The same parent and candidate as the [fixed-address conversion test](../) compiled 25 kernels for each of x86-64 and znver5. Each of eight executables includes the parent and candidate, each with rolled default code and with unrolling enabled. Every kernel entry moves by the requested 0, 16, 32 or 48 bytes modulo 64 between executables. Within one executable, the four implementations can have different alignments. The separately linked conversion test matches those alignments exactly.

All 4,000 timed output digests matched Clang 23 for the target. Measurements used CPU 2 of the Ryzen 7 9700X under the shared lock. Each kernel and implementation ran five interleaved rounds per placement. They used strict Tier 1, certification, `-O2 -ffp-contract=off`, and `--tier1-passes=+vectorize,+unroll` for the unrolled modes. The candidate and parent default objects matched byte for byte.

| Group | New unroller vs rolled, time | New unroller vs rolled, cycles | New vs old unroller, time | New vs old unroller, cycles |
| --- | ---: | ---: | ---: | ---: |
| Zen 5, 19 vectorizable | −25.10% | −25.08% | −0.52% | −0.52% |
| Zen 5, six scalar controls | −5.29% | −5.30% | −0.01% | 0.00% |
| x86-64, 19 vectorizable | −29.19% | −29.20% | −0.43% | −0.44% |
| x86-64, six scalar controls | −4.86% | −4.88% | −0.04% | −0.05% |

The table takes median ratios within each cell, then the geometric mean across kernels and four placements. `groups.tsv` preserves individual placements and all control comparisons. `per-kernel.tsv` includes each kernel's ns, cycles and instructions per element, and whether its emitted function bytes matched.

**Conversion.** Against rolled code, the corrected conversion used 3.00–15.48% fewer cycles at znver5 and 34.19–41.86% fewer at x86-64. Against the previous unroller, the ranges were 4.58–11.76% and 6.61–8.75% fewer cycles.

**Other kernels.** On znver5, `matmul_f32` remained 1.59–1.81% slower than rolled code. With the previous unroller its median penalty was 5.70%. The fixed `add_i32` ranged from 21.17% faster to 11.60% slower than rolled code. Its median change was +8.83%, compared with +8.93% for the previous unroller. Against the previous unroller, `saxpy_f32` used a median 2.58% more cycles at znver5 and 2.82% more at x86-64. The x86-64 `max_i32` comparison changed sign with placement (−6.25% to +16.54%). The six control kernels as a group stayed within 0.32% of the previous unroller at every placement. These comparisons support retaining an explicit opt-in while evaluating the default.

Extract `raw.tar.gz`, run `sha256sum -c images.sha256`, and invoke `bash run.sh` on Benchpress to repeat the hardware run. Run `python3 summarize.py 2755 receipts objects .` to reproduce the saved tables.
