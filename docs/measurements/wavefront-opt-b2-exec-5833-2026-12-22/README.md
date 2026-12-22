# buster#5833: B2's machine operations run beside the IR

[buster#5833](https://github.com/buster14a/buster/issues/5833) adds an interpreter for B2's allocated operations. This holds the
two checks that the gates don't repeat, and the programs behind
[buster#5946](https://github.com/buster14a/buster/issues/5946).

**Nothing ran on the 9700X.** All of it is from a 4-CPU cloud container (Xeon with AVX-512, clang 23.1.8). The counts don't
depend on the host, and the times are only good for a rough comparison.

## 20,000 random functions, judged twice

Each function has a loop, up to 96 live values, and a switch in one of four. `b2x_fuzz.c` gives it to B2's checker
(`wf_opt_b2_test --verify`'s K-RA part, buster#5834) and also runs its operations beside the IR, on 24 inputs. The two share no
code but the formats.

| | Result right | Result wrong | Not compiled |
| --- | ---: | ---: | ---: |
| Checker accepts | 18,363 | **0** | |
| Checker rejects | 677 | 798 | |
| B2 gives up | | | 162 |

So on these functions the checker has no hole that running them shows, and all 798 wrong results are K-RA's (buster#5946):
a third borrowed register that is not saved, or a restore behind a switch. Most of the 677 have only a restore behind `RET`, which
does nothing (221 of 225 in an earlier sample of 10,000).

`fuzz.log` has the four runs: `b2x_fuzz 1 10` to `b2x_fuzz 4 10`, at the pull request's first head (`a0c2225f6`). The build
line is in the file.

## buster#5946's programs

`store.c` returns 3 and `switch.c` returns 2, as clang's programs and as B1's IR. As B2's operations they return 80 and 109.

## Faults put into the producer

Each in a copy of `c_wavefront_opt_b2.h` or `c_wavefront_opt_b2_soa.c`, first on the include path. `--exec` failed for all
seven, the last one only since `355d99eb8`:

| Fault | First function that differs |
| --- | --- |
| `slt` as condition `b` | `icmp_slt_i8` |
| Constants up to 2^32 - 1 taken as 32-bit immediates | `add_i64_big_0xffffffff` |
| `select`'s operands swapped beside a folded comparison | `icmp_eq_i8_select` |
| `andn`'s operands swapped | `andn_i32_right` |
| Callee-saved registers left out of `callee_saved_mask` | `call_ints` |
| A folded `sext` load selected as `ZEXT_RM` | `sext_i8_i16_rm_base` |
| Both registers that K-RA borrows saved in one slot (`wf_b2_soa_emit_save_scratch`) | `crowded_i16` |

The last one shows what the review of `a0c2225f6` found. There, a random function could go wrong in any way as long as B2's
checker rejected it, for buster#5946. With this fault 138 functions differ, and `--exec` passed. `355d99eb8` lists
buster#5946's 12 functions one by one with the fault that each shows, and fails on 70 functions with it.

## Host time in `wf_gates`

`main` at `890cd6b78` against the pull request's first head, `--arch vector`, one run each. `gates.tsv` has the same figures.

| Gate | `main` | #5833 |
| --- | ---: | ---: |
| `ctest`, alone | 15.11 s | 21.28 s |
| `self`, beside `ctest`, `rad` and `san` | 59.59 s | 60.58 s |
| `sqlite`, the same | 8.02 s | 7.56 s |
| `lua`, the same | 9.33 s | 9.52 s |
| `san`, the same | 17.23 s | 22.68 s |
| `rad`, the same | 24.20 s | 26.59 s |

`00040.c` interprets 840 million IR steps, 99.6% of c-testsuite's, and 726 million machine operations beside them.
