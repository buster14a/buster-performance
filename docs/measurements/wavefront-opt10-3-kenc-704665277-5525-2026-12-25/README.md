# Wavefront Opt-10.3 (`#5525`, PR `#6357`) Final Exact-Head 9700X Record (`704665277` over `ec2e73d7c`)

- **Date:** 2026-12-25 (UTC)
- **Host:** AMD Ryzen 7 9700X 8-Core Processor (`benchpress`, under `exclusive.sh` per short hold)
- **Toolchain:** Official CI Clang 23.1.4 (`tools/ci/hosted-tools.lock`)
- **Base (`origin/main`):** `ec2e73d7c1e29be810615e9cb62f807d2f1a98fd`
- **Head (`antigravity/5525-b4-encoder`):** `7046652775efc8eb53f1fdd77e18a116a28a3b4a` (tree `188b1f492e0ba986e03b56ba203a267b4b839666`)
- **Prior records:**
  - Opt-10.2 bake-off B4 (`f3f925c63`): `docs/measurements/wavefront-opt10-b4-bakeoff-5525-2026-12-24/`
  - Preceding `05f9df9bd`/`1ae0203bd` automatic-alignment-enabled record (`607e7252098d`): `docs/measurements/wavefront-opt10-3-kenc-final-5525-2026-12-25/`

## 1. Alignment-Policy 5-Arm Diagnosis (Resolving the +2.93% Lua Regression)

Following the PR `#6357` review request to compare narrower/disabled alignment policies before landing, we tested five arms built from `ec2e73d7c` and `05f9df9bd` on the 9700X (`align_ab.sh`):

- `base`: `ec2e73d7c` (`origin/main`)
- `both`: `05f9df9bd` (`is_sw` 32 B unconditional + small-loop `<= 20` ops 64 B conditional)
- `sw_only`: `is_sw` 32 B only (`tables != 0u`)
- `small_only`: small-loop 64 B conditional only
- `off`: K-Enc alignment engine (`WfOptEncAlign`) and tests retained, automatic `-O2` emission deferred to `#6228`

### Key findings (`align_ab.sh`, `mux=0`)

1. **`is_sw` never fired once** in `sqlite3.c`, `shell.c`, or `lua/lvm.c`: `sw_only` produced byte-for-byte identical `.o` files to `base` and `off` across all four workloads (`sqlite3.o`, `shell.o`, `lua/lvm.o`, `loop6228.o`).
2. **`both` == `small_only` byte-for-byte** across all four workloads:
   - In `lua/lvm.c`, `luaV_execute` uses computed goto (`disptab`), not `BR_TABLE`. Two tiny inner loops inside the 27,784 B `luaV_execute` function (`0x2d35`: +11 B, `0x2de7`: +25 B) triggered the 64 B heuristic, shifting the rest of `luaV_execute` by +36 B and raising `lvm.o`'s `.text` `sh_addralign` to 64, pinning all 8 placements to an unfavorable 64 B offset (+2.93% Lua regression).
3. **Compile-time `p0` cycles (`6` symmetric rounds, `mux=0`, `sqlite3.c` / `shell.c`):**
   - `base`: `200,664,410` cyc (`1.0000`) / `57,487,900` cyc (`1.0000`)
   - `both`: `201,219,852` cyc (`1.0028`) / `57,685,437` cyc (`1.0034`)
   - `small_only`: `201,468,100` cyc (`1.0040`) / `57,774,168` cyc (`1.0050`)
   - `off`: `198,344,910` cyc (`0.9884`) / `56,828,220` cyc (`0.9885`)
4. **Resolution (`704665277`):** Keep K-Enc's full coupled `rel8`/`rel32` + Zen 5 canonical multi-byte NOP alignment engine and unit tests (`c_wavefront_opt_enc.{h,c}`, `wf_opt_enc_test.c`), defer automatic `-O2` loop-alignment emission to dedicated issue `#6228`, and revert the `tests/wavefront/opt_exec/inline_sizes.c` alignment workaround.

## 2. Official Matched `wf_bench --sweep` (`704665277` over `ec2e73d7c`, receipt `3abad63f9a9e6635`)

`buster-wf-opt -O2`, head `704665277` over its base `ec2e73d7c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `3abad63f9a9e6635`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds (`check-placements: PASS`, 8/8 symbols with 8 distinct `addr & 0xfff`, min distinct `addr & 0x3f = 4`):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9923 | 0.9955 | 0.9937 | 1.0022 | 1.0001 | 0.9969 | 0.9976 | 0.9973 | **0.9970** | 1.0022 | 1.0005 | 0.99% |
| shell | 0.9961 | 0.9990 | 0.9935 | 0.9963 | 0.9965 | 0.9947 | 0.9982 | 0.9974 | **0.9965** | 0.9990 | 1.0011 | 0.82% |

Verdict: **Within the 1% gate: the slowest placement reads 1.0022** (faster than `main` on mean for both corpora: `-0.30%` on `sqlite3`, `-0.35%` on `shell`, faster on 8/8 `shell` placements).

## 3. Exact `-O2` & `-O0` Object Byte-for-Byte Identity (`704665277` vs `ec2e73d7c`)

Verified using the exact `p0` `buster-wf-opt` binaries from sweep `3abad63f9a9e6635`:

- `sqlite3.o` (`-O2`): `a1b7b780fa31119e49862b25d689c9fab3aa7f676d08a46b0fed3afe5b6fcf63` (**byte-identical**, `+0 B`)
- `shell.o` (`-O2`): `100240f1b20418b832f0c283f8f3f55fe0184e67f7f58e44bcf77a452546667d` (**byte-identical**, `+0 B`)
- `lua/*.o` (all 33 units, `-O2`, incl. `lvm.o` `393543184bc692d632b39492a8593626a4d2da967e1d93fbefbb4c00091c623b`): **all 33 units byte-identical** (`diff -qr` clean, `+0 B`, **0.00% Lua regression**)
- `wf_cc.o` (`-O0`, Zen 5 CI Clang 23.1.4): `6a129c65f4da2ab0b2b4c00563d14da3ec945a3639f381b694cd162f9f5e65e9` (**byte-identical**, `+0 B`)

## 4. Exact-Head 9700X `wf_gates` + Merge-Queue Sanitizer/Equiv & Host-ISA Verification (`704665277`)

- **Hold 1 (`h1_build_opt.log`, `h1_isa_test.log`):** `build`, `opt` (live Zen 5 AVX-512 silicon + `vbmi2` + `vpclmulqdq`, alignment/relaxation/nested-loop tests, ISA gates, B2 native 39,242 fns / 3,127,480 inputs) — **PASS (22.49s)**; `wf_host_isa_test --repo . --require-avx512` — **PASS (`246 ops, 246 header ops, 72 source files audited, 4,081,248 checks, mode=v3-vs-avx512-silicon`)**.
- **Hold 2 (`h2_san.log`):** `san` (ASan+UBSan+LSan + `#6142` arena reuse + `#6396`/`#6441` forced-small-table sanitizer build + `wf_opt_enc_test_san` + SQLite14/Lua/RAD/musl/c-testsuite) — **PASS (66.60s)**.
- **Hold 3 (`h3_msan_equiv.log`):** `build` (B1 hot code `23524 / 24576 B`, 0 `vzeroupper`), `msan` (MSan with origins), `equiv` (`wf_equiv` self-test + 20,576 `-O0` + 16,649 `-O2` functions) — **PASS (57.05s)**.
- **Hold 4 (`h4_rest.log`):** `tsan`, `calls`, `cxx`, `ctest`, `sqlite`, `lua`, `objcheck` — **PASS (81.57s)**.

## 5. Final Combined-Head Verification after Merging `#6461` (`7a9710f90` over `586e92546`, receipt `b88672133e0d955b`)

- **Base (`origin/main` with `#6461`):** `586e92546b18ac2051cd9f9f75eb6a481da5bb50`
- **Head (`antigravity/5525-b4-encoder`):** `7a9710f90d5dcd6c428a23916ec95ae74e318e36` (same tree as pushed head; `docs/commands/wavefront{,-optimizer}.md` updated to split K-Enc alignment capability from deferred `-O2` loop-alignment policy `#6228`).
- **Official `wf_bench --sweep` (`b88672133e0d955b`, `sweep_586e92546_report.txt`, `sweep_586e92546_manifest.txt`):**

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9993 | 0.9968 | 0.9923 | 1.0011 | 1.0017 | 0.9978 | 0.9983 | 0.9951 | **0.9978** | 1.0017 | 1.0010 | 0.96% |
| shell | 1.0002 | 0.9988 | 0.9955 | 0.9975 | 1.0009 | 0.9937 | 0.9962 | 0.9965 | **0.9974** | 1.0009 | 1.0003 | 0.66% |

- **Verdict:** **Within the 1% gate: the slowest placement reads `1.0017`**.
- **Exact `-O2` & `-O0` object identity over `586e92546` (`o2_sha_586e92546.txt`, `o0_sha_586e92546.txt`):**
  - `sqlite3.o` (`-O2`): `a1b7b780fa31119e49862b25d689c9fab3aa7f676d08a46b0fed3afe5b6fcf63` (**byte-identical**, `+0 B`)
  - `shell.o` (`-O2`): `100240f1b20418b832f0c283f8f3f55fe0184e67f7f58e44bcf77a452546667d` (**byte-identical**, `+0 B`)
  - `lua/*.o` (all 33 units, `-O2`, incl. `lvm.o` `393543184bc692d632b39492a8593626a4d2da967e1d93fbefbb4c00091c623b`): **all 33 units byte-identical** (`+0 B`, **0.00% Lua regression**)
  - `loop6228.o` (`-O2`): `e7b9911920d01ade2af54dc63ab4b02b555b456ce10f4006b29b69799a3b6bd2` (**byte-identical**, `+0 B`)
  - `wf_cc.o` (`-O0`): `091059be02d07b44fe5a97a41221e8a97e1d63e33f940f0342e2b52e9b6fa8e8` (**byte-identical**, `+0 B`)
- **`wf_gates --only build,opt,equiv` (`m1_build_opt_equiv.log`):** **PASS (55.83s)** (`B1` hot code `23524 / 24576 B`, `equiv` 1,834 units / 20,979 `-O0` & 17,052 `-O2` functions with `#6461`'s new `slots` check).
