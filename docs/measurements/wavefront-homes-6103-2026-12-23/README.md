# Homes IR (#6103): whole compiles, the generated programs' speed, and #5601's gates

[buster#6103](https://github.com/buster14a/buster/pull/6103) gives each variable that several blocks use one home for life, instead of phis. Its
[first record](../wavefront-opt-b1-5601-2026-12-23/README.md) timed B1 alone. This one has what its review asked for: complete `buster-wf-opt -O2`
compiles, the speed of the programs that it makes, and #5601's gates again, all from the PR's last source.

| | Result |
| --- | --- |
| Compile time at `-O2` | 0.88 of `main`'s for `sqlite3.c` and `radbin_main.c`, 0.91 for `lnk.c`, 0.42 for Lua |
| Compile time at `-O0` | The same: `buster-wf-cc` is `main`'s byte for byte |
| Whole programs | 0.94 of `main`'s cycles in the geometric mean, and none more than 1% slower in the median |
| Loop kernels | 0.95 in the geometric mean of 42. Byte search is slower, by 10 to 24%, and compaction by 2% ([why](#why-two-kernels-are-slower)) |
| #5601's gates | All hold in the median. Capture and B1 take 46.80 M cycles as landed, right at the limit of 47.0 M |
| B1 alone on Lua, `raddbg` and musl | 0.63 to 0.71 of `main`'s cycles, and 0.31 to 0.56 of the kernel cycles that it adds |

## What was compared

- **Whole compiles:** the compilers of `main` `81b11189a` and of the PR's `31013b690`.
- **#5601's gates and the other corpora:** `wf_opt_b1_test` of the PR's head `4a744c37d` and its `main` `534f42d6f`. Between `31013b690` and the head there are
  one line of docs and a merge of `main` with buster#6211, which changes how B1 reads and writes the bit-fields of packed records. So the compilers of the two
  differ. The whole compiles weren't timed again.
- **The programs:** built by the compilers of `main` `a6659d601` and of `33255e73c`. The compilers of `main` at `81b11189a` and `534f42d6f`, and of the PR at
  its last merges, generate the same 38 objects byte for byte, so the programs' times hold for the head.
- **Host:** the Ryzen 7 9700X, CPU 2 (the positions: CPU 5), under the lock, each hold below two minutes. Its log is `queue.log`, and `sums.txt` has the
  hashes of the compilers and tests.
- **Placements:** the first record's padding didn't move B1's code
  ([found](https://github.com/buster14a/buster/pull/6103#issuecomment-8006932137) by the session on #6089). Here both of the guide's knobs,
  `BUSTER_WF_HOT_PAD_BYTES` and `WF_PAD_BYTES`, have the same value in steps of 528 bytes, and `nm` shows each of B1's hot functions at all four 16-byte
  positions in a cache line.

## Whole compiles

`wf_bench --pair`, eight rounds, arms main, head, head, main, each from three fresh copies. `scripts/compile-hold.sh`, raw in `compile/`.

| Input | main | Head | Ratio | At each placement | After another program | main over main |
| --- | ---: | ---: | ---: | --- | ---: | ---: |
| `sqlite3.c`, `-O2` | 45.98 ms | 40.28 ms | **0.877** | 0.878, 0.881, 0.873, 0.880, 0.875, 0.876, 0.874, 0.878 | 0.887 | 1.000 to 1.002 |
| Lua's 33 units, `-O2` | 66.53 ms | 27.64 ms | **0.416** | 0.417, 0.416, 0.417, 0.414, 0.417, 0.416, 0.414, 0.416 | 0.425 | 0.996 to 1.001 |
| `radbin_main.c`, `-O2` | 34.31 ms | 30.16 ms | **0.880** | 0.872, 0.880, 0.877, 0.885, 0.877, 0.880, 0.880, 0.882 | 0.891 | 0.995 to 1.003 |
| `lnk.c`, `-O2` | 48.84 ms | 44.55 ms | **0.911** | 0.903, 0.910, 0.910, 0.916, 0.910, 0.911, 0.913, 0.912 | 0.919 | 0.998 to 1.002 |
| `sqlite3.c`, `-O0` | 9.01 ms | 8.99 ms | **0.998** | 0.995, 0.992, 0.990, 0.998, 0.998, 1.005, 0.999, 0.999 | 0.998 | 0.990 to 1.002 |
| `radbin_main.c`, `-O0` | 9.80 ms | 9.77 ms | **0.998** | 0.996, 0.996, 0.997, 0.998, 0.998, 0.994, 1.000, 0.999 | 0.997 | 0.996 to 1.001 |

## The programs' speed

User cycles over `main`'s build, medians of 12 (speedtest1), 8 (Lua's scripts) and 6 rounds (`radbin`) in the order main, head, head, main, at four
placements by a pad object in front of the program's code. All builds print the same. clang `-O2` and our own `-O0` ran one round each and are for scale
only. `scripts/programs-hold.sh`, raw in `programs/`.

| Program | Cycles, median | At each placement | Instructions | Mispredicts | clang `-O2` | Our `-O0` |
| --- | ---: | --- | ---: | ---: | ---: | ---: |
| speedtest1 | **0.935** | 0.923, 0.938, 0.932, 0.940 | 0.880 | 1.001 | 0.64 | 1.15 |
| Lua, arithmetic | **0.876** | 0.882, 0.869, 0.876, 0.875 | 0.811 | 1.000 | 0.61 | 1.12 |
| Lua, calls | **0.857** | 0.861, 0.857, 0.854, 0.857 | 0.833 | 1.000 | 0.64 | 1.21 |
| Lua, closures | **0.989** | 0.970, 0.970, 1.008, 1.010 | 0.927 | 1.005 | 0.58 | 1.25 |
| Lua, strings | **0.983** | 0.968, 0.998, 0.967, 1.003 | 0.947 | 0.982 | 0.64 | 1.12 |
| Lua, tables | **0.953** | 0.929, 0.950, 0.970, 0.956 | 0.927 | 1.004 | 0.54 | 1.14 |
| `radbin` | **1.003** | 1.008, 1.012, 0.995, 0.998 | 0.964 | 1.003 | 0.16 | 0.61 |
| Geometric mean | **0.941** | | | | | |

## The loop kernels

`tests/wavefront/opt_bench`, 16 placements in steps of 16 bytes: these loops repeat their times every 64 bytes, and one placement can be twice another
([buster#6228](https://github.com/buster14a/buster/issues/6228)). Each number is the median at one position in the line, the ratio that of the means over
the four. Nanoseconds for an element, or for a run where the name starts with `t`.

| Kernel | Ratio | main, at byte 0, 16, 32, 48 | Head |
| --- | ---: | --- | --- |
| `cond_sum_i32` | 0.410 | 0.3627, 0.3487, 0.3787, 2.368 | 0.303, 0.3624, 0.3625, 0.3917 |
| `t1_matmul_f32_480` | 0.755 | 8.097e+07, 4.806e+07, 4.508e+07, 8.085e+07 | 4.271e+07, 6.114e+07, 4.362e+07, 4.497e+07 |
| `blend_u8` | 0.756 | 0.3958, 0.9028, 0.394, 0.3961 | 0.394, 0.3956, 0.3951, 0.3938 |
| `t1_matmul_f64_480` | 0.765 | 4.864e+07, 4.585e+07, 8.101e+07, 8.1e+07 | 4.426e+07, 6.161e+07, 4.499e+07, 4.545e+07 |
| `fill_u32` | 0.840 | 0.3659, 0.1888, 0.1888, 0.3659 | 0.1894, 0.1887, 0.3651, 0.1883 |
| `i32_to_f32` | 0.863 | 0.2772, 0.2772, 0.3657, 0.3651 | 0.3655, 0.3652, 0.189, 0.189 |
| `prefix_sum_i32` | 0.888 | 0.3659, 0.3652, 0.2778, 0.2782 | 0.3666, 0.205, 0.2053, 0.3656 |
| `scale_u8` | 0.934 | 0.3621, 0.3621, 0.2723, 0.3621 | 0.2725, 0.3619, 0.3618, 0.2725 |
| `saxpy_f32` | 0.934 | 0.3664, 0.3667, 0.2777, 0.3667 | 0.3658, 0.3652, 0.2777, 0.2776 |
| `daxpy_f64` | 0.939 | 0.372, 0.3727, 0.2835, 0.3707 | 0.3726, 0.3725, 0.2846, 0.2835 |
| `count_eq_u8` | 0.954 | 0.3167, 0.3616, 0.3617, 0.3617 | 0.3071, 0.307, 0.3617, 0.3618 |
| `t1_fir_f32_taps64` | 0.975 | 1.161e+05, 1.067e+05, 9.543e+04, 9.29e+04 | 9.547e+04, 1.158e+05, 1.06e+05, 8.35e+04 |
| `dot_i16` | 0.976 | 0.3052, 0.3634, 0.3635, 0.3052 | 0.2896, 0.363, 0.3635, 0.2896 |
| `t2_compact_u8_50` | 0.987 | 1.593e+05, 1.53e+05, 1.551e+05, 1.562e+05 | 1.561e+05, 1.559e+05, 1.493e+05, 1.542e+05 |
| `stencil3_u8` | 0.987 | 0.4692, 0.4703, 0.9031, 0.4663 | 0.4573, 0.9027, 0.4573, 0.4621 |
| `t1_matvec_f32_480` | 0.990 | 8.638e+04, 8.622e+04, 8.552e+04, 8.555e+04 | 8.609e+04, 8.565e+04, 8.158e+04, 8.702e+04 |
| `dot_f64` | 0.990 | 0.3705, 0.3605, 0.3575, 0.3725 | 0.3598, 0.3699, 0.3578, 0.3597 |
| `popcount_u64` | 0.991 | 0.9232, 0.9263, 0.9113, 0.9435 | 0.9074, 0.9242, 0.926, 0.9152 |
| `aos_sum` | 0.992 | 0.3775, 0.3868, 0.3774, 0.3766 | 0.3752, 0.3742, 0.3768, 0.3795 |
| `t4_lut256_4096` | 0.996 | 745, 634.4, 601.4, 595.6 | 597.5, 745.1, 622.5, 600.5 |
| `dot_f32` | 0.996 | 0.3662, 0.3607, 0.3591, 0.3664 | 0.3607, 0.3594, 0.3659, 0.3605 |
| `sum_f64` | 0.998 | 0.3599, 0.3569, 0.357, 0.3718 | 0.3572, 0.3589, 0.3572, 0.3702 |
| `histogram_u8` | 0.999 | 0.1992, 0.3623, 0.3622, 0.1993 | 0.3621, 0.3623, 0.1988, 0.1989 |
| `sum_i32` | 0.999 | 0.3639, 0.192, 0.1885, 0.1883 | 0.3657, 0.1885, 0.1895, 0.1883 |
| `max_i32` | 0.999 | 0.3876, 0.3862, 0.4223, 0.3872 | 0.3873, 0.3866, 0.4214, 0.3871 |
| `copy_u8` | 1.000 | 0.362, 0.3619, 0.1825, 0.1824 | 0.3617, 0.1825, 0.1825, 0.3618 |
| `crc32_table` | 1.000 | 1.441, 1.442, 1.441, 1.441 | 1.441, 1.441, 1.441, 1.441 |
| `t5_crc_runtime_4096` | 1.000 | 5909, 5910, 5910, 5910 | 5910, 5910, 5909, 5910 |
| `t5_crc_const_4096` | 1.000 | 5909, 5909, 5909, 5909 | 5909, 5910, 5910, 5910 |
| `t4_lut16_4096` | 1.000 | 1484, 1484, 1484, 1118 | 1484, 1484, 1118, 1484 |
| `fnv1a` | 1.000 | 0.7194, 0.7198, 0.7196, 0.7193 | 0.7199, 0.7197, 0.7196, 0.7193 |
| `sum_u8` | 1.000 | 0.1826, 0.3619, 0.1824, 0.1824 | 0.1825, 0.362, 0.1826, 0.1825 |
| `t4_lut64_4096` | 1.001 | 633.4, 745.3, 634.8, 632.9 | 634, 634.1, 745.1, 634.8 |
| `add_i32` | 1.002 | 0.3665, 0.189, 0.1908, 0.3661 | 0.3651, 0.1923, 0.1913, 0.3659 |
| `matmul_f32` | 1.003 | 0.3751, 0.3772, 0.9178, 0.383 | 0.3772, 0.9237, 0.3828, 0.3751 |
| `clamp_i32` | 1.008 | 0.4797, 0.4885, 0.4175, 0.4854 | 0.4174, 0.4853, 0.4792, 0.5039 |
| `rgb_to_gray` | 1.009 | 0.9062, 0.8068, 0.8065, 0.9053 | 0.8212, 0.8217, 0.9051, 0.9064 |
| `t2_compact_u32_50` | 1.018 | 1.608e+05, 1.602e+05, 1.552e+05, 1.596e+05 | 1.542e+05, 1.607e+05, 1.666e+05, 1.66e+05 |
| `t2_compact_u64_50` | 1.024 | 1.616e+05, 1.527e+05, 1.555e+05, 1.654e+05 | 1.695e+05, 1.693e+05, 1.541e+05, 1.574e+05 |
| `find_u8` | 1.095 | 0.1829, 0.183, 0.201, 0.1834 | 0.183, 0.2722, 0.1832, 0.1831 |
| `t3_find_u8_1023` | 1.117 | 204.9, 204.5, 203.9, 205.6 | 204.2, 301.2, 205.2, 204.2 |
| `t3_find_u8_4095` | 1.239 | 758.5, 758.7, 758.8, 764.8 | 758.4, 1491, 761.1, 758.3 |
| Geometric mean of 42 | **0.952** | | |

### Why two kernels are slower

Homes take a `mov` out of each loop: `lea rcx,[rax+1]; mov rax,rcx` becomes `lea rax,[rax+1]`. The rest is the same code. So the loops are shorter, and their
branches lie closer together. To separate the code from its place, `scripts/positions.c` copies five functions' bytes to all 64 offsets of a line, four lines
each, three runs. The third version is the head's with a 3-byte `nop` where the `mov` was.

```text
ns an element          main     head          head and nop          offsets over 1.5 times the best
k_find_u8            0.1970   0.2443  1.240         0.2038  1.034   main 2, head 19, head and nop 4
k_clamp_i32          0.5575   0.6078  1.090         0.5572  0.999   main 0, head 0, head and nop 0
k_rgb_to_gray        0.8508   0.8513  1.001         0.8519  1.001   main 0, head 0, head and nop 0
naive_compact        0.4321   0.4418  1.022         0.4458  1.032   main 2, head 6, head and nop 2
plain_compact_u64    0.4259   0.4223  0.992         0.4391  1.031   main 2, head 2, head and nop 2
```

With the `nop`, `clamp_i32` is as fast as on `main`, and the byte search nearly so. So the places of the branches cost the time, not the work in the loop. The byte
search takes two cycles instead of one at 19 offsets in a row, all of which put the end of a line inside the loop. Placing small loops is a change of its own,
buster#6228. `positions/by-offset.tsv` has every offset.

The slow state isn't fixed to an offset. In a first run, without the third version (`by-offset-first-run.tsv`), `main`'s byte search was slow at 15 offsets of the
same range, and the head's took 1.10 of its time instead of 1.24. `clamp_i32` took 1.10 there, and the two compactions 1.00 and 0.98.

## #5601's gates

`wf_opt_b1_test` on `sqlite3.c`, `perf stat -r 5`, three rounds, `scripts/gates5601.sh`, raw in `gates5601-head/`. "Opt-1 and B1" is all user cycles less #5523's
fixed 22.35 M for the front end. This is `4a744c37d`, [before the last fix](#what-landed); `31013b690` gave 7.46, 46.99 and 3.82 M in the medians, raw in `gates5601/`.

| Arm, pad | full | without finalize | front end | Finalize | Opt-1 and B1 | Kernel, added | Instructions | Mispredicts |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main, 0 | 107.15 M | 74.40 M | 27.02 M | 32.75 M | 84.80 M | 11.31 M | 233.22 M | 1395 K |
| main, 528 | 107.01 M | 74.25 M | 26.71 M | 32.76 M | 84.66 M | 11.50 M | 233.22 M | 1401 K |
| main, 1056 | 107.12 M | 74.15 M | 26.88 M | 32.97 M | 84.77 M | 11.53 M | 233.22 M | 1394 K |
| main, 1584 | 107.33 M | 74.51 M | 26.81 M | 32.82 M | 84.98 M | 11.48 M | 233.22 M | 1392 K |
| **main, median** | 107.13 M | 74.32 M | 26.85 M | 32.79 M | 84.78 M | 11.49 M | 233.22 M | 1394 K |
| head, 0 | 69.42 M | 62.05 M | 25.65 M | 7.37 M | 47.07 M | 3.80 M | 159.44 M | 816 K |
| head, 528 | 69.29 M | 61.80 M | 25.48 M | 7.49 M | 46.94 M | 3.91 M | 159.44 M | 818 K |
| head, 1056 | 69.22 M | 61.71 M | 25.49 M | 7.51 M | 46.87 M | 3.82 M | 159.44 M | 815 K |
| head, 1584 | 69.32 M | 61.57 M | 25.38 M | 7.75 M | 46.97 M | 3.91 M | 159.44 M | 814 K |
| **head, median** | 69.30 M | 61.75 M | 25.49 M | 7.50 M | 46.95 M | 3.86 M | 159.44 M | 815 K |

| Gate | Limit | main | Head |
| --- | ---: | ---: | ---: |
| Finalize | 8.0 M | 32.79 M | **7.50 M** |
| Capture and B1 | 47.0 M | 84.78 M | **46.95 M**; placement 0 is over it, at 47.07 M |
| Kernel cycles that B1 adds | 4.0 M | 11.49 M | **3.86 M** |
| `.text.wf_opt_b1` in `buster-wf-opt` | 24 KiB, no `vzeroupper` | 38,211 bytes, 33 | **22,552 bytes, none** |

Weighted spills and edge moves of K-RA (`wf_opt_b2_test --dump X.wfir --verify`), which may not grow:

| Dump | Spills | Edge moves | Both |
| --- | ---: | ---: | ---: |
| `sqlite3` | 950,467 → 647,830 (-31.8%) | 943,385 → 189,884 (-79.9%) | **-55.8%** |
| `lvm` | 877,285 → 381,892 (-56.5%) | 870,621 → 169,700 (-80.5%) | **-68.4%** |
| `raddbg` | 81,942,165 → 82,805,317 (+1.1%) | 61,048,913 → 29,971,373 (-50.9%) | **-21.1%** |

`raddbg`'s spills alone grow by 1.1%. Its edge moves fall by 36 times as much.

### What landed

The merge queue found one more mistake, whose fix (`2a4c18732`) is in B1's code. So here is `4e250adfd`, the commit that landed, against `main` at
`b9bac09e6` and against itself without the fix. The same script, one hold, raw in `gates5601-landed/`.

| Arm, pad | full | without finalize | front end | Finalize | Opt-1 and B1 | Kernel, added | Instructions | Mispredicts |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| main, 0 | 107.17 M | 74.50 M | 27.12 M | 32.67 M | 84.82 M | 11.50 M | 233.77 M | 1395 K |
| main, 528 | 107.22 M | 74.54 M | 27.02 M | 32.68 M | 84.87 M | 11.59 M | 233.77 M | 1397 K |
| main, 1056 | 107.33 M | 74.53 M | 26.82 M | 32.79 M | 84.98 M | 11.62 M | 233.77 M | 1399 K |
| main, 1584 | 107.11 M | 74.36 M | 26.75 M | 32.74 M | 84.76 M | 11.58 M | 233.77 M | 1395 K |
| **main, median** | 107.20 M | 74.52 M | 26.92 M | 32.71 M | 84.85 M | 11.59 M | 233.77 M | 1396 K |
| head without the fix, 0 | 69.68 M | 62.17 M | 25.50 M | 7.52 M | 47.33 M | 3.80 M | 159.98 M | 815 K |
| head without the fix, 528 | 69.53 M | 62.13 M | 25.22 M | 7.40 M | 47.18 M | 3.84 M | 159.99 M | 816 K |
| head without the fix, 1056 | 69.42 M | 61.95 M | 25.19 M | 7.47 M | 47.07 M | 3.75 M | 159.99 M | 815 K |
| head without the fix, 1584 | 69.40 M | 61.75 M | 25.26 M | 7.65 M | 47.05 M | 3.86 M | 159.99 M | 816 K |
| **head without the fix, median** | 69.47 M | 62.04 M | 25.24 M | 7.49 M | 47.12 M | 3.82 M | 159.99 M | 815 K |
| head, 0 | 69.04 M | 61.77 M | 25.44 M | 7.28 M | 46.69 M | 3.82 M | 160.06 M | 813 K |
| head, 528 | 69.56 M | 62.28 M | 25.61 M | 7.28 M | 47.21 M | 3.79 M | 160.06 M | 814 K |
| head, 1056 | 69.02 M | 61.75 M | 25.39 M | 7.26 M | 46.67 M | 3.70 M | 160.06 M | 814 K |
| head, 1584 | 69.26 M | 61.80 M | 25.40 M | 7.46 M | 46.91 M | 3.82 M | 160.06 M | 813 K |
| **head, median** | 69.15 M | 61.78 M | 25.42 M | 7.28 M | 46.80 M | 3.80 M | 160.06 M | 814 K |

**All three limits hold in the median:** 7.28 M, 46.80 M and 3.80 M. One of the four placements is over 47.0 M, at 47.21 M.

**The fix adds 0.08 M instructions,** 0.05%. Without it the median is 0.32 M cycles higher, which can't be its doing: the head's placements alone differ
by 0.54 M. So the limit of 47.0 M is met, but not by more than a placement can take away.

## B1 on three more corpora

The same test on what else #5601 names, user cycles and kernel cycles in passes of their own, `perf stat -r 3`, medians of the four placements.
`scripts/corpora.sh`, raw in `corpora/`. All arms cover the same functions: Lua's 1,092, 3,401 of `raddbg`'s 3,424, and 2,281 of musl's 2,888. musl's `iconv.c` fails
in batches on both sides, since its data exceeds the test's buffer.

| Corpus | Arm | All | Finalize | B1 with finalize | Kernel, added | Instructions | Mispredicts |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Lua, 33 units | `main` | 120.46 M | 8.77 M | 32.32 M | 8.22 M | 256.24 M | 1.55 M |
| | Head | 110.34 M | 2.38 M | 23.03 M | 4.20 M | 238.25 M | 1.40 M |
| | Ratio | **0.916** | **0.271** | **0.713** | **0.511** | **0.930** | **0.901** |
| `raddbg_main.c` | `main` | 343.35 M | 59.14 M | 224.96 M | 24.99 M | 931.30 M | 2.66 M |
| | Head | 254.96 M | 17.42 M | 142.04 M | 13.96 M | 750.96 M | 1.77 M |
| | Ratio | **0.743** | **0.295** | **0.631** | **0.559** | **0.806** | **0.666** |
| musl, 1,336 units | `main` | 759.91 M | 26.88 M | 116.22 M | 72.25 M | 2187.54 M | 5.11 M |
| | Head | 679.90 M | 7.97 M | 78.66 M | 22.71 M | 1988.75 M | 4.27 M |
| | Ratio | **0.895** | **0.296** | **0.677** | **0.314** | **0.909** | **0.835** |

## Files

- `scripts/`: how the compilers and programs were built, the holds, the tables above. `WORK` stands for a local directory.
- `scripts/genloop.py`, `genscope.py`, `one.sh`, `many.sh`: the random C programs of the PR's tests, against clang.
- `compile/`, `programs/`, `gates5601/`, `gates5601-head/`, `gates5601-landed/`, `corpora/`, `positions/`: the raw data.
