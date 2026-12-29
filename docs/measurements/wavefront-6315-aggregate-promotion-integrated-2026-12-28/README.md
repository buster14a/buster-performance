# Wavefront Opt aggregate and scalar promotion (`#6315`, `#5759`) — integrated `21345d6044` qualification (2026-12-28)

Measurement record for [buster14a/buster#6525](https://github.com/buster14a/buster/pull/6525)
comparing integrated branch head `21345d6044157a44444db96c7e8b9b62bd014863` (tree
`d830c118f4a9e2232a9b746fe208dfe483e3d4c3`, after the `62c05a6c0f20` hot-path trims and
`#5349` dense-front merge) against merge base `1bdb438aa7c05f66800de37a23d589bd9cc3a8b2`
(tree `70bf4393951fd5be11a5fb63fb966db1c98494a4`) on the AMD Ryzen 7 9700X (`benchpress`,
pinned Clang 23.1.4). PR `#6525` was subsequently refreshed through `27181d93ea` (dead-code
removal and later `main` merges) and merged to `main` as `7f2bd8511d` on 2026-12-29, closing
`#6315` and leaving `#5759` open for remaining large-function/multi-block scalars.

## 1. Compile-time sweeps (`buster-opt -O2`, 9700X)

Base `1bdb438aa7` had a placement collision between `p0` and `p1584` (`wf_handle_directive`
`0xeb0`, `wf_warp_inactive_if` `0x280`), so both sweeps substitute `p1648` (`+64 B`,
preserving `addr & 0x3f == 0x30`, `check-placements: PASS` 8/8 distinct page offsets and
min 4 line offsets on both arms), following the `#6521` precedent.

### Full 8-corpora 8x8 sweep (`e52fc333c9f88d5d`)

Raw samples, manifest, and verbatim `wf_bench --sweep report` output:
[`sweep_full8/`](sweep_full8/).

| corpus | p0 | p528 | p1056 | p1648 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 1.0031 (17r) | 1.0062 (23r) | 1.0055 (19r) | 1.0042 (17r) | 1.0053 (17r) | 1.0037 (15r) | 1.0088 | 1.0074 | **1.0055** | 1.0088 | 1.0003 | 0.80% |
| shell | 1.0064 (23r) | 1.0060 (21r) | 1.0054 (21r) | 1.0082 | 1.0037 (19r) | 1.0029 (15r) | 1.0097 | 1.0037 (17r) | **1.0057** | 1.0097 | 0.9984 | 1.37% |
| lua33 | 1.0038 (15r) | 1.0067 (21r) | 1.0087 | 1.0057 (19r) | 1.0028 (15r) | 1.0010 (15r) | 1.0066 (21r) | 1.0069 (23r) | **1.0053** | 1.0087 | 0.9998 | 1.16% |
| musl1336 | 0.9908 (17r) | 1.0076 | 1.0020 (17r) | 0.9949 (17r) | 1.0015 (15r) | 1.0014 (17r) | 0.9924 (17r) | 1.0008 (15r) | **0.9989** | 1.0076 | 0.9999 | 3.46% |
| ctest220 | 1.0005 (19r) | 1.0016 (17r) | 1.0091 | 0.9991 (17r) | 1.0078 | 1.0036 (19r) | 1.0073 | 1.0079 | **1.0046** | 1.0091 | 1.0022 | 2.83% |
| raddbg | 0.9914 (17r) | 0.9924 (15r) | 0.9956 (17r) | 0.9933 (17r) | 0.9931 (17r) | 0.9888 (15r) | 0.9935 (15r) | 0.9922 (17r) | **0.9925** | 0.9956 | 0.9995 | 0.63% |
| radbin | 1.0074 | 1.0074 | 1.0067 (1st 1.0115) | 1.0153 (1st 1.0144) | 1.0076 | 1.0054 (17r) | 1.0087 | 1.0123 (1st 1.0142) | **1.0088** | 1.0153 | 0.9990 | 0.57% |
| lnk | 1.0089 | 1.0058 (19r) | 1.0085 | 1.0094 | 1.0071 (23r) | 1.0049 (17r) | 1.0083 | 1.0107 (1st 1.0107) | **1.0080** | 1.0107 | 0.9991 | 0.50% |

All 8 corpus means are `<= 1.0088` (`raddbg` `-0.75%`, `musl1336` `-0.11%`) and 61/64 cells
are `<= 1.0097`; three placement tails (`radbin@p1648` `1.0153`, `radbin@p3696` `1.0123`,
`lnk@p3696` `1.0107`) remained above `1.0100` on 8-copy retest.

### Default `sqlite3,shell` 2x8 sweep (`7fac9b2733215e29`)

Passed 16/16 cells on first pass (`exit 0`, zero retests): `sqlite3` mean `1.0064` (slowest
`1.0088`, `main again` `1.0002`), `shell` mean `1.0058` (slowest `1.0077`, `main again`
`0.9994`). Files: [`sweep_sqlite_shell/`](sweep_sqlite_shell/).

## 2. Correctness, sanitizer, host-parity, and `same-code` gates

- **Strict `same-code` on `buster-cc`:** identical (`dde6639d4cfd742a` on both `1bdb438aa7`
  and `21345d6044`, [`same_code_buster_cc.log`](same_code_buster_cc.log)).
- **Native Zen 5 `wf_gates`:** `san` (ASan+UBSan), `msan`, `self`, `equiv`, `opt`,
  `ctest,sqlite`, `lua,musl`, `rad,objcheck`, `tile,skip,cxx,calls`, `number,gen` — all PASS
  ([`gates/`](gates/)).
- **`x86-64-v3` + `wf_host_diff`:** `v3_self`, `v3_opt`, `v3_cxx`, and `host_diff` byte-identical
  across 56 `-O0` objects, 29 `-O2` objects, 16 diagnostics, 20 `cxx --tokens`, 7 `cxx --declarations`,
  and 3 `--host-tier=zen5` refusals ([`gates/host_diff.log`](gates/host_diff.log)).
- **`msf_raw_stream_table_from_data` baseline `wf_equiv` control:** verified on exact
  `1bdb438aa7` vs `21345d6044` ([`msf_baseline_equiv_control.log`](msf_baseline_equiv_control.log)).
  Unmodified base at `--steps 300000` stops at `undecided: out of steps` (`299,707` steps in
  `run 5`); raising to `--steps 2000000` reproduces the identical `run 6: differs argument 2 of mmap`
  (`60,219` steps) seen on head at both `300,000` and `2,000,000` steps.
- **Exact-HEAD local differential fuzzing (`2,700` programs, O1/O2/O3, `0` wrong-code):**
  1,300 Csmith (`csmith_inline` 1–300, `csmith` 1–1000) and 1,400 YARPGen (1–1400); see
  [`fuzz/`](fuzz/). Pre-existing `origin/main` `-O0` fallback crashes on Csmith seeds 393,
  459, 483, 897 and seed 803 (fixed separately in PR `#6602`) are documented in the logs.

## 3. 5-corpus `-O2` IR and `#5759` private-scalar census

Full outputs: [`census/ir_census.txt`](census/ir_census.txt) and
[`census/private_scalar_5759.txt`](census/private_scalar_5759.txt).

| Corpus (`-O2`) | Allocas (base -> head) | Frame mem ops (base -> head) | Total IR insts (base -> head) | `#5759` whole-obj private scalars (base -> head) | `#5759` whole-obj scalar loads (base -> head) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `lnk.c` | 7,937 -> 5,776 (-27.2%) | 76,147 -> 51,787 (-32.0%) | 624,745 -> 578,784 (-7.4%) | 223 -> 140 (-37.2%) | 1,401 -> 576 (-58.9%) |
| `radbin_main.c` | 4,906 -> 3,411 (-30.5%) | 49,933 -> 33,598 (-32.7%) | 360,394 -> 330,137 (-8.4%) | 313 -> 170 (-45.7%) | 1,691 -> 680 (-59.8%) |
| `raddbg_main.c` | 12,879 -> 10,257 (-20.4%) | 137,158 -> 101,186 (-26.2%) | 1,180,468 -> 1,107,691 (-6.2%) | 523 -> 375 (-28.3%) | 2,812 -> 1,770 (-37.1%) |
| `sqlite3.c` | 1,014 -> 972 (-4.1%) | 6,402 -> 6,087 (-4.9%) | 321,962 -> 322,001 (+0.0%) | 59 -> 23 (-61.0%) | 265 -> 146 (-44.9%) |
| `lua` (33 TUs) | 372 -> 335 (-9.9%) | 1,898 -> 1,635 (-13.9%) | 89,502 -> 89,508 (+0.0%) | 43 -> 7 (-83.7%) | 340 -> 156 (-54.1%) |
| `lua/lvm.c` | — | — | — | 9 -> 1 (-88.9%) | 200 -> 150 (-25.0%) |

The single remaining whole-object private scalar in `lua/lvm.c` is inside giant dispatcher
`luaV_execute`, intentionally capped by the function-size/local-count gate. Zen 5 `-O2`
disassembly of 14 functions in `src/samples/compiler/opt/exec/promote.c` confirms zero
frame stores on register aggregate returns (`str8_size_only`, `str8_skip`, `char3_rot`,
`float2_add`, `int3_step`, `loop_swap_str8`), `#5759` punning (`pun_fp_bits`, `union_fp_bits`,
`pun_u32_to_i32`), the non-escaping second `x` in `scoped_same_name`, and the non-escaping
cases in `test_scope_addr_scan`, while keeping escaping and overlapping >16 B returns
(`test_inlined_overlap_48`) safely in memory:
[`gates/promote_objdump_receipts.txt`](gates/promote_objdump_receipts.txt).

## 4. Generated `.text` size and paired 9700X runtime benchmarks

Full logs: [`runtime/`](runtime/).

### `.text` bytes (`-O2`)

| Unit | Base (`1bdb438aa7`) | Head (`21345d6044`) | Delta | Clang `-O2` |
| --- | ---: | ---: | ---: | ---: |
| `lnk.o` | 1,313,504 | 1,262,771 | **-3.86%** | 940,170 |
| `radbin.o` | 609,785 | 584,153 | **-4.20%** | 445,309 |
| `raddbg.o` | 3,405,746 | 3,242,628 | **-4.79%** | 2,365,213 |
| `sqlite3.o` | 941,876 | 941,924 | +0.01% | 1,018,171 |
| `lua` (33 `.o`) | 216,031 | 215,814 | -0.10% | 192,216 |
| `sort.o` | 2,930 | 2,961 | +1.06% | 2,051 |

### Paired 9700X runtime (CPU 2, `p0`+`p16` interleaved, 10/10 `hash=PASS`)

| Workload | `main` (M cyc) | `head` (M cyc) | `head/main` | `main2/main` | `clang` (M cyc) | `ins` ratio | Output hash |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| `link` | 2252.82 | 2297.85 | 1.0200 | 1.0197 | 1331.41 | 1.0031 | PASS |
| `rad` | 753.33 | 739.10 | **0.9811** | 1.0046 | 378.93 | 1.0015 | PASS |
| `sort/u64` | 87.49 | 87.97 | 1.0055 | 1.0035 | 77.89 | 1.0223 | PASS |
| `sort/rec24` | 116.09 | 115.17 | **0.9921** | 1.0007 | 100.06 | 1.0194 | PASS |
| `sql` | 1470.75 | 1476.06 | 1.0036 | 0.9993 | 1222.46 | 0.9994 | PASS |
| `lua/arithmetic` | 200.00 | 191.09 | **0.9555** | 0.9780 | 177.69 | 1.0001 | PASS |
| `lua/calls` | 115.57 | 115.22 | 0.9970 | 1.0004 | 99.88 | 1.0000 | PASS |
| `lua/closures` | 344.66 | 346.32 | 1.0048 | 1.0028 | 254.30 | 0.9991 | PASS |
| `lua/strings` | 251.28 | 251.59 | 1.0012 | 1.0006 | 192.47 | 0.9999 | PASS |
| `lua/tables` | 260.87 | 257.39 | **0.9867** | 1.0001 | 174.13 | 1.0003 | PASS |

On `link`, per-pad medians match `main2` within noise (`p0`: `head/main2 = 1.0024`; `p16`:
`head/main2 = 0.9980`).
