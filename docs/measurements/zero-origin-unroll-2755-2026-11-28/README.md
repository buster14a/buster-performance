# Unrolling the integer-to-float loop on Zen 5

In the original 25-kernel suite, unrolling `i32_to_f32` increased cycles by 6.2% across four placements. For an unsigned loop starting at zero, the number of iterations available for a chunk is the bound itself. Testing that bound on the original entry edge lets the register allocator load the output pointer before the main unrolled loop. The former loop reloaded this pointer on every iteration. [Original result](https://github.com/buster14a/buster-performance/tree/9799f023d1467831095141b0fb5ab3ed4f8d199d/docs/measurements/guarded-unrolling-pr3633-2026-11-26) · [Compiler PR 3714](https://github.com/buster14a/buster/pull/3714)

## Conversion kernel

| Entry address modulo 64 | Rolled cycles/element | Previous unroller | Fixed unroller | Fixed vs rolled | Fixed vs previous unroller |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 0.07641 | 0.07977 | 0.06843 | −10.62% | −14.31% |
| 16 | 0.07248 | 0.08024 | 0.06903 | −4.84% | −13.94% |
| 32 | 0.07262 | 0.08363 | 0.06893 | −5.30% | −17.58% |
| 48 | 0.07615 | 0.07684 | 0.06830 | −10.25% | −11.15% |

The compiled kernels ran on CPU 2 of the Ryzen 7 9700X. Each executable contains all four implementations at the indicated modulo-64 address. Each placement ran six rounds in alternating order. A cell executes 262,144 calls on 2,048 signed integers, checks all 2,048 output values and records user cycles and retired instructions. The table gives median cycles per element and median within-round ratios after the first round. All outputs had digest `ae24474f35a4b2e7`.

The rolled and previous unrolled objects came from parent `5fec6ced502b4f171ed31d6ca8817e842239b818`. The fixed unroller came from `15907a3a636cde0ecd2cba799487d58f8ad8fc57`. Head `537a72ed7` updates the printed-IR fixture for the same production change. All three used strict Tier 1, `-O2 -march=znver5 -ffp-contract=off`. The unrolled builds also used `--tier1-passes=+vectorize,+unroll`. A fourth experimental image combines floating memory folds with earlier vector guard changes and is identified as `combined` in the raw data.

The checked-in IR test exercises both orientations of the conditional predecessor. The optimizer passed 384,684 checks, the default-seed unroller passed 5,949 and the alternate seed passed 5,948. On Zen 5 the 25-kernel unrolled text shrank by 409 bytes. The full array suite and the original compile-time and code-growth study determine the broader policy.

For the fixed-address test, extract `conversion/raw.tar.gz` in `conversion/`, check `sha256sum -c images.sha256`, then run `bash run.sh` on Benchpress. Run `python3 summarize.py` in that directory to regenerate the table from the saved counters.
