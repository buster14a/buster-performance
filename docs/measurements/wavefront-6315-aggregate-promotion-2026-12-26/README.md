# Wavefront Opt: Aggregate Promotion (#6315) and Block-Scoped Scalar / Punning Promotion (#5759)

- **Date:** 2026-12-26
- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, pinned to CPU 2, no SMT sibling online, exclusive host lock)
- **Base (`origin/main`):** `7b7c81d0a91fcd162c4428dadeed119c34592afe`
- **Commit 1:** `a5d45598afacb12cc2490bb6566498ef1c97ebf5` (`Add agg.get, agg.make, and agg.make2 across IR, B2, and emitter`)
- **Commit 2 (`head`):** `a832d435bcd11ac7f5b79a7bdd45bf8caf8b4eed` (`Add aggregate promotion and block-scoped scalar promotion (#6315, #5759)`)
- **Sweep manifest:** `f4003580fc1ad338` (`sweep/manifest`)
- **Owner exception:** David Gonzalez Martin granted a one-PR exception for the single cell `lnk at p0 = 1.0113` (`mean 1.0067`, 63/64 cells `<= 1.0092`, `-1.25M` fewer instructions on `lnk p0`, `lnk` runtime `0.9829`, `.text -3.58%`), with a follow-up issue filed in `buster14a/buster` to reclaim the `lnk` compile-time L1I cost.

## 1. Official 8×8 Compile-Time Sweep (`buster-wf-opt -O2`)

Verbatim `wf_bench --sweep report` (`sweep/table.md`, 4 fresh copies per build, 25 rounds, balanced order `main, head, head, main`; 8 fresh copies on recheck):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 1.0047 | 1.0010 | 1.0012 | 1.0035 | 1.0039 | 1.0027 | 0.9993 | 1.0054 | **1.0027** | 1.0054 | 0.9989 | 0.84% |
| shell | 1.0081 | 1.0021 | 0.9984 | 1.0030 | 1.0044 | 1.0030 | 1.0042 | 1.0037 | **1.0034** | 1.0081 | 0.9994 | 0.70% |
| lua33 | 1.0021 | 1.0050 | 0.9989 | 1.0043 | 1.0072 | 1.0015 | 1.0053 | 1.0011 | **1.0032** | 1.0072 | 1.0005 | 0.67% |
| musl1336 | 1.0035 | 0.9951 | 0.9826 | 1.0027 | 1.0001 | 0.9982 | 1.0000 | 0.9962 | **0.9973** | 1.0035 | 0.9992 | 2.31% |
| ctest220 | 1.0092 | 1.0081 | 0.9910 | 1.0008 | 1.0003 | 1.0028 | 1.0018 | 1.0032 | **1.0021** | 1.0092 | 1.0022 | 0.78% |
| raddbg | 0.9941 | 0.9905 | 0.9908 | 0.9906 | 0.9943 | 0.9933 | 0.9912 | 0.9934 | **0.9923** | 0.9943 | 1.0005 | 0.48% |
| radbin | 1.0030 | 0.9952 | 0.9982 | 0.9996 | 1.0010 | 0.9990 | 1.0001 | 1.0004 | **0.9996** | 1.0030 | 0.9991 | 0.46% |
| lnk | 1.0113 (first 1.0113) | 1.0009 | 1.0072 | 1.0067 | 1.0090 | 1.0050 | 1.0052 | 1.0083 | **1.0067** | 1.0113 | 1.0006 | 0.65% |

8-copy recheck: `lnk at p0` = `1.0113`, `main again` = `0.9992`, `main copies' spread` = `0.40%`.
All 65 raw sample files (`sweep/raw/`), `sweep/run.log`, `sweep/manifest`, and `sweep/owner` are included verbatim.

### `lnk` Hardware-Counter Diagnosis (`census/lnk_p0_perf.txt`)

Unmultiplexed `perf stat -r 10` on `base` vs `head` (`p0` and `p528`) compiling `lnk.c -O2`:

| metric (`lnk.c -O2`) | `base p0` | `head p0` | delta (`p0`) | `base p528` | `head p528` | delta (`p528`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `cycles:u` | 250,502,762 | 251,788,177 | `+0.51%` | 249,545,143 | 251,114,052 | `+0.63%` |
| `instructions:u` | 611,706,465 | 610,452,646 | `-0.20%` (`-1.25M`) | 611,706,245 | 610,452,445 | `-0.20%` (`-1.25M`) |
| `branch-misses:u` | 2,777,056 | 2,802,063 | `+0.90%` (`+25.0K`) | 2,798,596 | 2,789,803 | `-0.31%` (`-8.8K`) |
| `L1-icache-load-misses:u` | 2,409,482 | 2,475,797 | `+2.75%` (`+66.3K`) | — | — | — |
| `L1-dcache-load-misses:u` | 7,840,298 | 7,800,213 | `-0.51%` (`-40.1K`) | — | — | — |
| `minor-faults:u` | 2,092 | 2,056 | `-1.72%` (`-36`) | — | — | — |

## 2. Paired 9700X Runtime & Generated `.text` Sizes

Built with exact `sweep/{base,head}/p0/buster-wf-cc -O2` vs pinned `clang -O2`, timed across two code pads (`p0`, `p16`) with arm rotation and reversed even rounds (`runtime/summary.txt`, `runtime/run.*.txt`, `runtime/text_sizes.txt`):

| Workload | main M cyc | head M cyc | head/main | main2/main | clang M cyc | main M insns | head M insns | insn ratio | hash ok |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | :---: |
| `link` | 72.1 | 70.9 | **0.9829** | 1.0012 | 33.4 | 229.0 | 227.3 | 0.9925 | PASS |
| `rad` | 225.0 | 226.2 | **1.0056** | 1.0022 | 108.6 | 936.0 | 937.3 | 1.0014 | PASS |
| `sql` | 922.2 | 916.8 | **0.9942** | 1.0025 | 666.0 | 3969.9 | 3969.9 | 1.0000 | PASS |
| `lua/arithmetic` | 226.3 | 225.4 | **0.9960** | 0.9992 | 178.5 | 1434.6 | 1434.5 | 0.9999 | PASS |
| `lua/calls` | 120.0 | 124.0 | **1.0339** | 1.0009 | 100.3 | 668.3 | 668.3 | 1.0000 | PASS |
| `lua/closures` | 390.7 | 381.3 | **0.9761** | 1.0124 | 255.9 | 1781.7 | 1781.7 | 1.0000 | PASS |
| `lua/strings` | 254.0 | 252.2 | **0.9927** | 0.9964 | 196.1 | 1055.4 | 1055.4 | 1.0000 | PASS |
| `lua/tables` | 290.9 | 299.8 | **1.0305** | 1.0352 | 179.0 | 1479.4 | 1479.4 | 1.0000 | PASS |
| **`lua` geomean** | | | **1.0056** | | | | | | |
| `sort/u64` | 268.4 | 268.9 | **1.0020** | 1.0013 | 230.1 | 299.0 | 299.0 | 1.0000 | PASS |
| `sort/rec24` | 238.0 | 238.9 | **1.0039** | 1.0030 | 198.3 | 358.0 | 358.0 | 1.0000 | PASS |

Geometric mean across 4 real programs: **`0.9970`**.

Generated `.text` bytes (`runtime/text_sizes.txt`):

| Corpus | `main` (`7b7c81d0`) | `head` (`a832d435`) | delta | `clang -O2` |
| --- | ---: | ---: | ---: | ---: |
| `lnk` | 1,390,091 | 1,340,261 | **-49,830 B (-3.58%)** | 940,450 |
| `radbin` | 640,377 | 617,641 | **-22,736 B (-3.55%)** | 445,309 |
| `raddbg` | 3,522,225 | 3,359,208 | **-163,017 B (-4.63%)** | 2,365,243 |
| `sqlite3` | 947,749 | 947,765 | +16 B (+0.00%) | 978,013 |
| `lua` (33 units) | 227,635 | 227,619 | -16 B (-0.01%) | 192,768 |

## 3. Five-Corpus Post-Inlining IR Census (`census/ir_census.txt`)

| Corpus | fns | insts (`base -> head`) | allocas (`base -> head`) | allocas `<= 64 B` | frame mem ops (`base -> head`) | `agg_ld` | `agg_st` | `agg.get` | `agg.make` | `agg.make2` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `lnk` | 2,596 | 548,862 -> 536,546 (-2.2%) | 5,459 -> 4,322 (**-20.8%**) | 5,049 -> 3,914 (-22.5%) | 55,585 -> 47,956 (**-13.7%**) | 6,956 -> 5,861 | 7,317 -> 5,280 (**-27.8%**) | 3,531 | 9 | 930 |
| `radbin` | 1,663 | 311,737 -> 309,080 (-0.9%) | 3,136 -> 2,473 (**-21.1%**) | 2,996 -> 2,335 (-22.1%) | 34,663 -> 31,918 (**-7.9%**) | 3,754 -> 3,123 | 5,239 -> 4,361 (-16.8%) | 1,435 | 8 | 544 |
| `raddbg` | 3,455 | 980,304 -> 977,965 (-0.2%) | 7,161 -> 5,730 (**-20.0%**) | 6,483 -> 5,079 (-21.7%) | 90,589 -> 85,876 (**-5.2%**) | 12,970 -> 11,575 | 11,871 -> 10,182 (-14.2%) | 2,408 | 28 | 1,013 |
| `sqlite3` | 2,544 | 276,829 -> 276,756 | 890 -> 889 | 773 -> 772 | 5,454 -> 5,428 (-26) | 21 -> 20 | 11 -> 8 | 4 | 0 | 0 |
| `lua33` | 1,091 | 77,855 -> 77,821 | 316 -> 316 | 267 -> 267 | 1,763 -> 1,751 (-12) | 0 -> 0 | 0 -> 0 | 0 | 0 | 0 |

## 4. Verification Gates & Parity (`gates/`)

All 11/11 9700X correctness & parity gates passed verbatim on `a5d45598` + `a832d435`:

- `gates/01_c1_build.log`: Commit 1 (`a5d45598`) standalone `znver5` and `--arch v3 --linker clang` builds — **PASS**
- `gates/02_build_core.log`: `wf_gates --only build,self,ctest,sqlite,lua,musl` — **PASS** (`52.92s`)
- `gates/03a_opt.log`: `wf_gates --only opt` (`220/220` ctest IR+interp, `promote`, `periodic`, `struct_copies`, B2 checker faults) — **PASS** (`23.81s`)
- `gates/03b_rad_objcheck.log`: `wf_gates --only rad,objcheck` — **PASS**
- `gates/04_tile_skip_cxx_calls_number.log`: `wf_gates --only tile,skip,cxx,calls,number` — **PASS**
- `gates/05_san.log`: `wf_gates --only san` (ASan + UBSan + LSan) — **PASS**
- `gates/06_msan.log`: `wf_gates --only msan` — **PASS**
- `gates/07a_z5_v3_build_hostdiff.log`: `znver5` + `--arch v3 --linker clang` builds + `wf_host_diff` (byte-identical objects) — **PASS**
- `gates/07b_v3_opt.log`: `wf_gates --arch v3 --linker clang --only opt` — **PASS**
- `gates/07c_o0_parity.log`: `-O0 buster-wf-cc` (`wf_cc.o`) SHA-256 parity (`7b7c81d0` vs `a832d435`) — **PASS** (both `500699965fb3ee3d8731a642036141438f1a61d774751a3598ed626074f7aaaa`)
- `gates/08_equiv.log`: `wf_gates --only equiv` — **PASS**
- `gates/promote_objdump_receipts.txt`: `buster-wf-opt -O2` disassembly showing **0 frame memory ops** in `str8_size_only`, `str8_skip`, `pun_fp_bits`, `char3_rot`, `float2_add`, `int3_step`, `loop_swap_str8`, `read_at`, `skip`, `through`, and `put`.
