# Wavefront #5315 — Local Stack-Slot Zero-Fill (`rep stosq` Threshold, Verification, and 9700X A/B)

- **Issue:** [buster14a/buster#5315](https://github.com/buster14a/buster/issues/5315) (Part of [#4961](https://github.com/buster14a/buster/issues/4961); slot-size census shared with [#5275](https://github.com/buster14a/buster/issues/5275))
- **Base commit:** `972214c8` (`buster14a/buster` `main`)
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, CPU 2, SMT sibling offline, pinned Clang 23.1.4, all runs under per-run `exclusive.sh`)
- **Chosen threshold:** `BUSTER_WF_ZERO_REP_THRESHOLD = 512u` bytes (64 qwords)

## 1. Phase A.2 — 9-Target Zero-Fill Slot-Size & Initializer-Form Census

Instrumented `wf_expr_compound_lit_cold` (`c_wavefront_lower.c:6474`) and `wf_lower_local_decl_loop_cold` (`c_wavefront_lower.c:12230`) on stock `main` (`972214c8`); full table in [`census/summary.txt`](census/summary.txt).

| Target | Total | Decl | Clit | Max `zsz` | `{0}` | Designated | `str` | `>=512 B` hits | `.text` saved at 512 B |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` (`-DSQLITE_THREADSAFE=0`) | 11 | 11 | 0 | 192 B | 0 | 0 | 0 | 0 | 0 B (byte-identical) |
| `sqlite3.c` (default) | 11 | 11 | 0 | 192 B | 0 | 0 | 0 | 0 | 0 B (byte-identical) |
| `shell.c` | 9 | 9 | 0 | 144 B | 1 | 0 | 2 | 0 | 0 B (byte-identical) |
| `raddbg_main.c` | 2,695 | 1,902 | 793 | 8,192 B | 1,411 | 813 | 1 | 328 (309 clit) | -190,081 B (-3.47%) |
| `radbin_main.c` | 421 | 387 | 34 | 6,976 B | 322 | 33 | 0 | 9 (0 clit) | -14,246 B (-1.11%) |
| `lnk.c` | 848 | 685 | 163 | 4,096 B | 533 | 184 | 0 | 10 (0 clit) | -12,892 B (-0.68%) |
| `Lua 33` | 0 | 0 | 0 | 0 B | 0 | 0 | 0 | 0 | 0 B (byte-identical) |
| `musl 1,336` | 706 | 194 | 512 | 336 B | 55 | 215 | 5 | 0 | 0 B (byte-identical) |
| `tests/arena/resources.c` | 97 | 54 | 43 | 65,536 B | 28 | 50 | 1 | 12 (3 clit) | -216,859 B (-64.49%) |
| `tests/ci/campaign.c` | 150 | 113 | 37 | 28,688 B | 71 | 55 | 2 | 6 (1 clit) | -38,594 B (-19.21%) |

## 2. Phase A.3 — Zen 5 `rep stosq` vs Unrolled 8-Byte Stores Microbenchmark

Exact Wavefront machine code sequences (`xor eax, eax` + `N/8` × 7-byte `mov %rax, disp32(%rbp)` vs `lea disp32(%rbp), %rdi; mov $(N/8), %ecx; xor %eax, %eax; rep stosq`, 20 B), CPU 2, 15 medians × 100K–200K calls ([`microbench/zen5_rep_stosq.txt`](microbench/zen5_rep_stosq.txt)):

| Bytes | Qwords | Unrolled net (ns) | `rep stosq` net (ns) | Ratio (`rep / unroll`) | Unrolled `.text` | `rep stosq` `.text` |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 32 | 4 | 0.359 | 2.341 | 6.53× | 31 B | 20 B |
| 64 | 8 | 0.359 | 2.342 | 6.53× | 59 B | 20 B |
| 96 | 12 | 0.539 | 2.342 | 4.34× | 87 B | 20 B |
| 128 | 16 | 1.169 | 8.478 | 7.25× | 115 B | 20 B |
| 192 | 24 | 1.731 | 8.656 | 5.00× | 171 B | 20 B |
| 256 | 32 | 2.427 | 8.655 | 3.57× | 227 B | 20 B |
| 384 | 48 | 3.791 | 8.838 | 2.33× | 339 B | 20 B |
| **512** | **64** | **5.228** | **9.018** | **1.72×** | **451 B** | **20 B** |
| 1024 | 128 | 11.001 | 9.735 | 0.88× | 899 B | 20 B |
| 4096 | 512 | 45.619 | 14.643 | 0.32× | 3,587 B | 20 B |

Zen 5 ERMS startup jumps at 128 B (~8.5 ns) and crosses over unrolled stores near ~850 B. Threshold `512 B` avoids the 2.3×–7.3× ERMS penalty on `128..384 B` slots, keeps `sqlite3.o` / `shell.o` / `Lua` / `musl` 100% byte-identical, and captures `raddbg`'s 308 × 560 B compound literals plus every multi-KB / multi-MB local.

## 3. Phase C.1 — Object Verification, `zerofill.py 64`, 64 MiB Ladder & `wf_gates`

Full logs: [`verify/object_diff.txt`](verify/object_diff.txt), [`verify/wf_gates.log`](verify/wf_gates.log), [`verify/wf_gates_tail.log`](verify/wf_gates_tail.log), [`verify/call_graph.log`](verify/call_graph.log).

- **Byte-identical controls:** `sqlite3.o` (both `-DSQLITE_THREADSAFE=0` and default), `shell.o`, `Lua 33` (33/33), `musl 1,336` (1,336/1,336).
- **`.text` reductions:** `resources.o` `-64.49%` (`336,289 -> 119,430 B`), `campaign.o` `-19.21%` (`200,946 -> 162,352 B`), `raddbg.o` `-3.47%` (`5,477,636 -> 5,287,555 B`), `radbin.o` `-1.11%` (`1,284,921 -> 1,270,675 B`), `lnk.o` `-0.68%` (`1,892,769 -> 1,879,877 B`).
- **`zerofill.py 64`:** **0 runs** `>= 64` stores across all 7 corpora + `resources.o` + `campaign.o`.
- **64 MiB ladder:** `char b[67108864] = { 0 };` compiles to **60 B** `.text` (previously failed with `text section overflow`). `char b[2147483640] = { 0 };` cleanly fails with `stack frame size overflow`.
- **Correctness gates:** `wf_gates` **9/9 PASS** (`build`, `self` with new `zero_fill.c` 9/9 vs Clang & 390/390 tile builds, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u×3×5, `musl` 1336u+run, `rad` 5/5+8/8, `san` ASan+UBSan+label check), `single_return check` = 0, `./build.sh check-call-graph --config Release` = 0 cycles (15 allowed, 0 split variables).

## 4. Phase C.2 — Runtime A/B (`<= 2%` Gate, After-Itself `#5266`, CPU 2)

Full logs: [`runtime_ab/c2.log`](runtime_ab/c2.log), [`runtime_ab/objs.sha256`](runtime_ab/objs.sha256), and per-suite `.raw`/`.txt`.

| Benchmark | Output check | Base med (ms) | Head med (ms) | After-itself ratio | After-other ratio | Gate (`<= 1.02`) |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| SQLite `speedtest1 --size 15 --memdb` (n=11) | `sqlite3.o` + `speedtest1.o` byte-identical | 423.587 | 423.385 | **0.9995** | 0.9988 | PASS |
| Lua 5.4.8 5-script suite ×8 (n=15) | 33/33 `.o` byte-identical, stdout equal | 9.446 | 9.495 | **1.0053** | 1.0010 | PASS |
| `radbin --rdi` on `radbin` ELF (n=15) | `-14,246 B` `.text`, 1,788,744 B `.rdi` equal | 79.862 | 80.396 | **1.0067** | 1.0067 | PASS |
| `radlink /BREPRO` 24 COFF objs (n=15) | `-12,892 B` `.text`, PE+RDI equal | 2.780 | 2.784 | **1.0015** | 0.9946 | PASS |

## 5. Phase C.3 — Compile-Time A/B (3 Placements `#5237` × After-Itself `#5266`, CPU 2)

Full logs: [`compile_ab/summary.txt`](compile_ab/summary.txt), [`compile_ab/placements.sha256`](compile_ab/placements.sha256), `compile_ab/nm_*.txt`, and per-corpus `.raw`/`.txt`.

| Corpus | `p0` ratio | `p1040` ratio | `p2080` ratio | **Med-3 ratio** | Med-3 base (ms) | Med-3 head (ms) | `.text` delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` (n=15) | 0.9995 | 0.9999 | 1.0024 | **0.9999** | 8.353 | 8.349 | +0 B (byte-identical) |
| `shell` (n=15) | 0.9992 | 1.0007 | 1.0021 | **1.0007** | 3.156 | 3.154 | +0 B (byte-identical) |
| `raddbg` (n=11) | 0.9980 | 0.9988 | 1.0007 | **0.9988** | 34.408 | 34.368 | -190,081 B (-3.47%) |
| `radbin` (n=15) | 1.0000 | 0.9987 | 1.0017 | **1.0000** | 9.596 | 9.600 | -14,246 B (-1.11%) |
| `lnk` (n=15) | 1.0000 | 1.0011 | 1.0007 | **1.0007** | 12.053 | 12.054 | -12,892 B (-0.68%) |
| `lua33` (n=15) | 0.9933 | 0.9997 | 1.0046 | **0.9997** | 7.865 | 7.816 | +0 B (byte-identical) |
| `musl1336` (n=11) | 0.9984 | 0.9998 | 1.0032 | **0.9998** | 25.152 | 25.155 | +0 B (byte-identical) |
