# `buster#7195` — One-Engine Trials Record (Baseline, Trials A–D Prep, Live Pad-0 Counts & Trials A/B/C/D Timing)

> **STATUS: PREPARATION (BASELINE + TRIALS A–D), LIVE PAD-0 ZEN 5 HARDWARE COUNTS (`42/42` DATASETS, `8,964` SLOTS), TRIAL A EIGHT-PLACEMENT SWEEPS (`8/8` COMPARISONS, `498` CELLS), TRIAL B (`6/6`) + TRIAL D (`2/2`) EIGHT-PLACEMENT SWEEPS (`129` CELLS), AND TRIAL C EIGHT-PLACEMENT UNBATCHED ONE-PROCESS PAIRED TIMING (`5` PAIRS × `8` PADS × `2` WORKLOADS = `80` COMPARISONS, `98` VERIFIED STREAMS) COMPLETE. FINAL CROSS-TRIAL DECISION REPORT PENDING REVIEW.**
> **NO PR SPEED QUALIFICATION, NO EXPRESSION-WALK TRIAL, NO STEP 2+ WORK.**
> Nothing in this record qualifies any `buster` pull request or shipping code change (even where a diagnostic trial comparison returns `rc=0`). All hardware counts in `counts-live/` are at **one placement (`pad 0`) only** (conditional bootstrap CIs do not bound 8-placement layout/BPU variation). Trial A (`sweeps-a/`), Trial B, and Trial D (`sweeps-bd/`) sweeps and Trial C (`sweeps-c/`, pre-declared research paired experiment distinct from `wf_bench --sweep`) are diagnostic research comparisons for [buster14a/buster#7195](https://github.com/buster14a/buster/issues/7195) / [#7187](https://github.com/buster14a/buster/issues/7187); Trial A Sweep `8` (`A1 / A6`) is explicitly **DIAGNOSTIC ONLY (non-byte-equal real forced capture)**. Trial D (`D1v2`) is **byte-equal within each level, hot-set size FAILED (`24,145 B -> 27,668 B`: `+3,523 B` growth, `+3,092 B` over the `24,576 B` B1 limit — unwaived FAIL), and strictly DIAGNOSTIC ONLY** (even though its `-O0` and `-O2` speed ratios pass `1.01`).
> **Owner rulings (2026-12-31 21:52 UTC, `#7195` only):** disposable trial builds allowed with over-limit diagnostics recorded for all four trials; keep the real `A1` baseline, add a separate disposable capture-off control (`A1b`/`A2b`) strictly on non-SPMD inputs, and **qualify only byte-equal comparisons**. No changes to shipping code, no code PRs, original `1.01`/early-stop/retest rules unchanged, and **no waiver** for unmodified `A1`'s 43 plain `-O0` object mismatches.

## Frozen Identity, Toolchain & Path Placeholders

- **Issue:** [buster14a/buster#7195](https://github.com/buster14a/buster/issues/7195) (Step 1 of [#7187](https://github.com/buster14a/buster/issues/7187))
- **Frozen `buster` commit:** `f52284f6477a5f5e152c898d10e7bf29f80410f1` (`Merge PR #7014`, never rebased forward)
- **Frozen `buster` tree:** `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`
- **Pinned compiler toolchain (`src/buster/tools/ci/hosted-tools.lock`):**
  - `clang version 23.1.4` (`https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`, target `x86_64-unknown-linux-gnu`)
  - `LLD 23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`), `llvm-nm`, `llvm-profdata` (same LLVM 23.1.4 bundle)
  - Zen 5 host flags (`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`), exact `src/buster/app/drivers.flags`
- **Non-timing functional build & verification host:** Linux `7.4.0-6-cachyos x86_64` (AMD Ryzen 9 7940HS Zen 4 AVX-512), `GNU readelf/objdump 2.47`, `cmp (GNU diffutils) 3.12`, `Python 3.14.10`, `gdb`, `strace`.
- **9700X (`benchpress`) live hardware counter & Trial A/B/C/D timing host (`counts-live/`, `sweeps-a/`, `sweeps-bd/`, `sweeps-c/`):** AMD Ryzen 7 9700X (Zen 5, `CPUID AuthenticAMD-26-44-0`, `perf 7.2.9-1`, Linux `6.18.50-2-lts`, `GNU libc 2.44`), CPU 2 pinned with SMT sibling CPU 10 offline (`cpu10/online=0`), `nmi_watchdog=1`, `SOURCE_DATE_EPOCH=1700000000`. All 57 individual `exclusive.sh` holds for counts (`54` `rc=0`, `3` preserved failed `$GROUPS=1000` holds) are recorded in `counts-live/live-20270101T004243Z/locks-ledger.tsv`; all 8 Trial A sweeps (`sweeps-a/`, `498` cells) and all 8 Trial B + Trial D sweeps (`sweeps-bd/`, `129` cells) ran sequentially via standard `--sweep --clocks send` (`.wf-turns` line, CI first, `BUSTER_SWEEP_LOCK` unset, `#7192` `order=alternating-sets`); all 80 Trial C unbatched one-process comparisons (`sweeps-c/`, `97` directly recorded live holds + `1` recovered initial `p0` duplicate-control stream = `98` verified streams, `18` mandatory `N=4` retests) ran individually via stock unmodified `wf_bench --pair --both-orders --equalize-stack --core-cycles`.
- **Path placeholders used across sanitized public logs, tables, and scripts** (reproducible; pass real paths on the CLI or set variables when replaying):
  - `<BUSTER_ROOT>`: clean checkout of `buster` at `f52284f6477a5f5e152c898d10e7bf29f80410f1`
  - `<TOOLCHAIN>`: staged pinned upstream LLVM 23.1.4 `bin` parent directory
  - `<INPUTS>`: verified wavefront inputs root (`fetch-pinned corpus --verify` + pinned Git checkouts + Lua 5.4.8)
  - `<WORK>`: local scratch/evidence root outside `buster` Git tracking
  - `<STAGE>`: `benchpress` per-trial staging directory (`<STAGE>/bins`, `<STAGE>/tools`, `<STAGE>/manifests`, `<STAGE>/inputs`, `<STAGE>/runs/...`)

---

## Stage 0 — Baseline (`baseline/`, Preserved)

Unmodified frozen `buster-cc` (`ca27ba35...`, `3,414,112 B`) vs unmodified `buster-opt` (`ca9317d3...`, `4,747,040 B`) at plain `-O0` across `424` unit invocations (`no_w` and `with_w`, zero normalization): `358` byte-equal accepted, **`43` accepted object mismatches**, `23` byte-identical diagnostic rejections, `0` rc/stdout/stderr diffs (`baseline/results_{no_w,with_w}.tsv`).
- Direct ELF64 full-descriptor verification across all `43` mismatches (`baseline/elf-43-summary.txt`, `35,602` `.rela.text` entries, `7/7` synthetic validator self-tests PASS): `43/43` `.text` byte-identical; `40/43` `.rela.text` raw diffs (`23/43` section-relative addend shifts = `7,853` entries; `14/43` moved defined data/rodata/bss objects = `2,221` entries; `0` invalid descriptors); `23/43` `.rodata` (`shell.c` `+20 B` proven in `baseline/shell-rodata-plus20-proof.txt`), `14/43` `.data`, `3/43` `.bss`, `27/43` `.rela.data`, `20/43` `.eh_frame` FDE-order, `43/43` `.symtab`/`.strtab`. Machine-code equality does **not** establish relocation-target or runtime equivalence.
- Population note: `424` (`401` accepted / `23` rejected) vs historical `353` (`310` / `43`) on `00bf30388`; exact historical 353-unit selection is not archived and the reason for differing totals is unknown.
- Comparator history preserved: initial `10/11` `I1b` control failure (`baseline/compare-o0-run1.log`), corrected `11/11` (`00003.c`), and post-review hardened `17/17` (`baseline/scripts/compare_o0.py`, `baseline/hardening-pre-post.log`, `baseline/reaggregate-saved.log`). `baseline/build-and-inputs.md` corrected from `V1..V5` to `V1..V3` (positive controls `V1`–`V3`, negative/invalid controls `I1a`–`I12`).

---

## Trial A Preparation Snapshot (`trial-a/`, Verified — Timed in `sweeps-a/`)

Six attribution arms plus disposable non-SPMD capture-off controls (`A1b`, `A2b`), reverse construction (`A4R`), and untouched committed baseline (`A6_committed`), all built with pad-0 (`wf_text_pad.o` linked first) and fresh same-day `wf_layout_trial` profiles for `A2`, `A2b`, `A3`, `A4`, `A4R`, `A5`, `A6` (`trial-a/branch-manifest.tsv`, `trial-a/bins-sha256sums.txt`, `trial-a/layouts-sha256sums.txt`, `trial-a/probes/dco-and-hygiene.txt`):
- **Unmodified `A1` pair kept visibly distinct:** `A1` (`buster-opt -O0` with `cfg.force_capture=true`) vs `A6_committed` retains all `43` object mismatches (`trial-a/matrices/a6_committed_vs_a1/`, exit `1`, `0/8` corpora byte-equal); `A1` vs `A2` matches `848/848` (`8/8` corpora byte-equal). Exact 14-flag `cli14` capture stats (`trial-a/probes/cli14-exact-matrix-capture-stats.log`) match `baseline/capture-stats.log` (`A1`: `3,759` fns / `5acb0afb...` on `sqlite3`, `666` fns / `19879d6c...` on `shell`; `A1b`: `0` fns, byte-equal to `A6_committed`), while preserving the earlier `sys0`/reduced-flag `probes/a1-a1b-capture-mode-spmd.log` with discrepancy explanation. `trial-a/spmd-input-audit.txt` confirms `0/424` plain-corpus and `0/10,827` benchmark-tree SPMD token hits; SPMD inputs are excluded from capture-off runs.
- **Byte-equality across all qualifying arms (`A1b`, `A2b`, `A3`, `A4`, `A4R`, `A5`, `A6`):** `848/848` exact match (`401` accepted / `23` rejected, `0` diffs vs Stage 0) on the 424×2 plain `-O0` corpus AND `8/8` benchmark corpora (`1,594` units) byte-equal under `SOURCE_DATE_EPOCH=1700000000`.
- **Clock sensitivity proof & fixed-epoch policy (`trial-a/probes/clock-epoch-proof-all8.txt`, preserving `trial-a/matrices/lnk-same-time-check.txt`):** Same-driver tests at `1700000000`, `1700000061`, and `1700086461` prove `raddbg`, `radbin`, and `lnk` embed `__DATE__` and `lnk` embeds `__TIME__` (exact 2-byte `.rodata` delta at `0x14216d`/`0x142170`: `22:13:20` vs `22:14:21`). Every affected corpus uses `SOURCE_DATE_EPOCH=1700000000` on both sides.
- **Data-layout & reachability proofs:** `A5` (`BUSTER_WF_OPT_FIELDS_ONLY=1`) matches `A4`/`A4R` `sizeof`/`offsetof` exactly (`probes/struct-layout-verification.txt`) and emits the exact same instruction count as `A6` (`580/580` in `wf_eval_expr`, `829/829` in `wf_lower_function_body_fast`, `probes/a5-vs-a6-disasm-diff.txt`). `A4` & `A4R` pass `4095/4096/4097` & `65535/65536/65537` byte boundary and multi-file error-batch tests (`probes/a4-a4r-boundary-and-batch-tests.txt`).
- **Independent fault-sensitivity proofs (`trial-a/probes/fault-sensitivity-proofs.txt`):**
  1. Fault 1 (`faults/a3-fault-setup.patch`, forcing `needs_opt=true` at `-O0`): byte check passes; `probe_sym_hits` + GDB reject (`wf_opt_init_cold=1`); restored `A3`/`A4`/`A4R` pass (`0` at `-O0`, `1` at `-O2`/`--wf-opt -O2`).
  2. Fault 2 (`faults/a4r-fault-execve.patch`, delegating `--wf-opt` via `execve`): emits identical `44d349ea...` object when sibling present; caught by `strace` (`execve_count=2`), `probe_sym_hits` (`execs=2, hits=0`), and isolated run; restored honest `A4R` passes isolated (`execve_count=1, hits=1`), and bare `-o --wf-opt` stays plain (`hits=0`).
- **Approved disposable `--sweep` glue (zero timing/threshold edits):** `trial-a/patches/wf_bench_trial_a_glue.patch` (combining `wf_bench_epoch_upload.patch` and `wf_bench_a4r_hotset.patch`), verified via `wf_bench --self-test` and `--check-placements` (`trial-a/probes/wf-bench-glue-selftest.txt`).
- **Comparator `--skip-controls` verdict fix:** Original `trial-a/logs/compare-*.log` outputs from Stage 0 `compare_o0.py --skip-controls` are preserved raw (including their pre-fix `controls_ok=True` label); `trial-a/scripts/compare_o0_v2.py` (`trial-a/matrices/all-424-v2-reaggregate.txt`) and `trial-b/scripts/compare_o0_v3.py` (`trial-b/matrices/all-16-matrices-stage0-crosscheck.txt`) supersede that verdict with explicit `controls=SKIPPED(...)` and Stage 0 cross-checks (zero `.tsv` files contain `controls_ok`).
- **Zen 5 counter plan (`trial-a/counter-plan-zen5.md`):** Non-multiplexed `<= 5` HW-event groups `G1`–`G4` (zero generic `L1-icache-load-misses` / `0x81`, confirmed L2 IC & DC request/hit events) and genuine duplicate control `A6_dup` (`A6` vs `A6_committed` explicitly marked profile-staleness, not identical-arm).

---

## Trial B Preparation Snapshot (`trial-b/`, Verified — Timed in `sweeps-bd/`)

Unchanged `buster-cc` Release flags and untouched frozen `cc.layout` / `cc.order` on both sides (`B0 == A6_committed` bit-for-bit: `7693163a...`, `WfEngine` `+0 B`), opaque always-false runtime flags (`cli->in_count == 77777u` / `77778u`), `7/7` `p0`/`p528` placements PASS (`trial-b/branch-manifest.tsv`, `trial-b/bins-sha256sums.txt`, `trial-b/probes/dco-and-hygiene.txt`):
- **Faithful historical replays vs extended controls (no misleading per-lane coverage claim):**
  - `B1` (`'w'`, faithful): 4 walk switches (`wf_eval_expr` atom/postfix/applied-op + `wf_lower_function_body_fast` direct stmt, `#6998` 64-bit `p`).
  - **`B2p` (`'p'`) & `B3p` (`'wp'`) — PRIMARY FAITHFUL `scripts/proto.py` REPLAYS:** ONLY the original 4 scalar helper insertions in `encode.c` (`1,518` live call sites across `207` fns; plus `B1`'s 4 walk switches for `B3p`).
  - **`B2` (`'p+'`) & `B3` (`'wp+'`) — EXTENDED CONTROLS:** add scalar `lower.c` `wf_em_raw` plus 5 grouped/vector batch store sites (`1,723` live call sites across `263` fns). Each grouped site inserts **one branch per batch/table/prologue store, NOT one branch per individual vector lane or logical micro-op**.
  - `B4` (`'lp'`): 3 live 64-byte SIMD block guards ONLY in `wf_lex_tile_core`, `wf_pp_read_body`, and the inner `wf_pp_expand_raw_to_tile` loop (`src_k + win_base`, 64 token-kind bytes).
- **Observed non-timed active guard encounters on exact timed `sqlite3.c` / `shell.c` (`trial-b/probes/sqlite-shell-guard-encounters.txt`):**
  - Walk (`B1`/`B3p`/`B3`): `265,559` / `76,843`; Faithful 4 scalar `encode.c` (`B2p`/`B3p`/`B2`/`B3`): `236,102` / `70,914`; Scalar `wf_em_raw` (`B2`/`B3`): `74,697` / `24,840`; Grouped batch 1/group (`B2`/`B3`): `16,406` / `3,949`; 64B SIMD blocks (`B4`): `84,061` / `22,208`.
  - *Explicitly unmeasured:* `wf_emit_mop` (site 8) has `0` static callers in `buster-cc`; individual lanes inside grouped stores are not separately instrumented; SPMD excluded.
- **Sensitivity faults BEFORE/AFTER (`trial-b/probes/fault-sensitivity-proofs.txt`):**
  - Fault B-(i) (`faults/b1-fault-nostmt.patch`, dropping direct stmt guard only): naive `bp2` check missed it; disassembly count (`3` vs `4`), per-site probe, caller-checked GDB (`#1 wf_lower_function_body_fast`), and `stmt_only.c` catch it and pass on restored `B1`.
  - Fault B-(ii) (`faults/b4-fault-outer.patch`, moving `wf_pp_expand_raw_to_tile` guard to outer tile loop): naive `hits > 0` AND naive `enclosing_loops >= 1` both missed it; tight inner `vmovdqu64` loop containment AND multi-window single-tile encounter counts (`1` vs `20`/`32`/`32`/`41`) catch it and match `20/20`, `32/32`, `32/32`, `41/41` on restored `B4`.
- **Harness miss on initial `B2p`/`B3p` 424×2 runs preserved & corrected (`trial-b/matrices/all-16-matrices-stage0-crosscheck.txt`, `trial-b/matrices/b2p-b3p-corrected-424-summary.txt`):**
  - Preserved invalid `matrices/cmp-b0-vs-{b2p,b3p}` (`399 acc / 25 rej`): relative `--repo .` broke `libpng__@png_pixels_c` and `zlib__@zlib_round_trip_c` (`cannot open source file`) after `chdir` while reporting `exact_match=True`.
  - Hardened `trial-b/scripts/compare_o0_v3.py` (`19/19` controls PASS incl. `I13`/`I14`, `os.path.abspath`, missing/relative/cannot-open source -> `harness_error` `exit=2`, `--stage0-ref`): rejects preserved broken `cmp-b0-vs-{b2p,b3p}` (`exit=2`), independently confirms all `14` other Trial A & B matrices are unaffected (`401/23`, `848/848` Stage 0 match), and verifies both targeted 2-ID fixes (`422+2` merged) and fresh full `424×2` runs (`cmp-b0-vs-{b2p,b3p}-v3`, `19/19` inline controls on `b2p-v3`) achieve **`401 acc / 23 rej`, `848/848 EXACT MATCH`, `0` diffs vs Stage 0**.
- **Earlier probe/trigger issues preserved (`trial-b/INDEX.md`):** `_exit(0)` anchor, pre-glibc `envp`/`wf_sys_write`, switch table threshold (`>= 48` cases -> 52 cases), `wf_emit_switch_table_cold` symbol name, `-mllvm -enable-ipra` RIP-relative `wf_cc_front` addressing, and `wf_apply_binary_hot` caller check.

---

## Trial C Preparation Snapshot (`trial-c/`, Verified v2 Zero-Copy — Timed in `sweeps-c/`)

Starts from verified `C0 = A4R` (`91486dbd556d`, `feffd3bf035d...`), keeping `A4R`'s fixed `drivers.flags`, `cc.ld`, and same-day `cc.layout`/`cc.order` (`trial-c/branch-manifest.tsv`, `trial-c/bins-sha256sums.txt`, `trial-c/probes/dco-and-hygiene.txt`):
- **v2 zero-copy dispatch (`C1` `3c844923130e` `7f70cc38...`, `C2` `9dbee9e10ce5` `21808bc7...`):** Removed v1's 2,048-byte `stack_argv[256]` copy in `wf_cc_main` by forwarding `(argc - 1, argv + 1)` directly (`cc.c`/`cli.c`/`opt/cli.c` never read `argv[0]`; `buster-ld` receives `"ld"` in `argv[0]`). Disassembly proves `wf_cc_main` allocates `sub $0xd8,%rsp` (`216 B` in `C0`, `C1` v2, and `C2` v2, vs `sub $0x8e8,%rsp` `2,280 B` in preserved `trial-c/legacy-v1-stack-copy/`). `C1` `.text` delta is `+64 B` (`3,398,262 B`, `1,076` file 4K pages); `C2` links unchanged `#7014` `src/buster/unity/buster-ld.c` (`5,049,846 B` `.text`, `1,528` file 4K pages, `PT_LOAD=3`).
- **Functional, isolation & placement proofs (`trial-c/probes/trial-c-functional-and-elf-probes.txt`, `trial-c/probes/check-placements-8pads.txt`):**
  - Isolated `C2 ld` static freestanding (`rc=42`) and glibc dynamic (`rc=0`) smoke links pass with `execve_count=1` and zero sibling binaries; `C1`/`C2 cc --wf-opt -O2 --opt-list` matches `A4R` (`44d349ea...`, `execve=1`); `-o --wf-opt` stays plain.
  - `probe_sym_hits` proves **ALL ZERO** optimizer, linker, and glibc init hits on plain `tiny_int_x.c` and `mode_probe.c` (`execve=1`), while positive controls fire on `--wf-opt -O2` and `ld`.
  - ISA host-tier guard (`--host-tier=v3`) exits `1` cleanly with `#5672` diagnostic (zero `SIGILL`).
  - All 8 pads (`0..3696`) pass placement checks: `C1` `10/10` opt; `C2` `10/10` opt + `8/8` linker (`min line=4`).
- **Independent fault-sensitivity proofs BEFORE/AFTER (`trial-c/probes/trial-c-fault-sensitivity-proofs.txt`):**
  - C-(i) eager glibc init on plain `"cc"` (`faults/c2-fault-eager-glibc.patch`): emits identical `tiny_int_x.o` (`1321aaf3...`), caught by `probe_sym_hits` (`1/1/1` vs honest `0/0/0`).
  - C-(ii) duplicate unit in 220-line list (`00220.c -> 00001.c`): BEFORE launcher v1 exited `0` (MISSED); AFTER hardened launcher v2 (`trial-c/scripts/trial_c_perproc_ctest220.c`: pairwise uniqueness + FIPS 180-4 SHA-256 `--expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948`) and hardened comparator (`trial-c/scripts/compare_ctest220_and_tiny.py`) reject duplicates AND swapped orders.
  - C-(iii) fake-success exit `0` no-object / 0-byte object / identical exit `1`: BEFORE launcher v1 exited `0` (MISSED); AFTER launcher v2 (`lstat ENOENT` pre-spawn + regular `>= 64 B` `\x7fELF` post-spawn) and comparator reject all three.
  - C-(iv) no-op `C2 ld` exiting `0` (`faults/c2-fault-noop-ld.patch`): caught (`out_exists=False, buster_ld_inproc_main_hits=0`; honest `C2`: `True, rc=42, hits=1`).
- **Hardened per-process correctness (`trial-c/matrices/ctest220-and-tiny-summary.txt`):** `3,310` separate compiler processes across 5 drivers (`frozen_cc`, `fresh_cc`, `C0=A4R`, `C1` v2, `C2` v2) enforcing `all5_valid_accept_elf` AND `all5_exact`: `220/220 × 3` modes + `1/1 × 2` (`tiny_int_x.o` `1,024 B`, `1321aaf3...`), `0` mismatches/rejects.
- **Hardened launcher & fixed 9700X plan (`trial-c/probes/launcher-functional-check.txt`, `trial-c/measurement-plan-c.md`):** Verified all 16 `wf_bench-<pid>-00..15` -> `u00..u15` copy mappings with exact child stack parity (`stack_ptrs=73, stack_bytes=11686`), `strace` `220` compiler `execve`s, `A1/B1/B2/A2` uppercase symmetric commands, `-o '{out}'` + `--out-state new`, `--equalize-stack`, equal-length `--prefix no`/`cc`, raw launcher overhead (no `/bin/true` subtraction), and confirmed Trial A Zen 5 `G1..G3` events only (zero `0x81`).

---

## Trial D Preparation Snapshot — Statement Walk Only (`trial-d/`, Disposable Diagnostic, Hot-Set Gate RED — Timed in `sweeps-bd/`)

Unifies the two inclusions of `lower_walk_body.c` (`wf_lower_function_body_base` and `wf_sink_walk_body`) into one shared statement loop (`wf_lower_function_body_fast`, `5,891 B`) in `buster-opt` (`D0 == Trial A A1`, `2a9cb4e7...`; unmodified `drivers.flags`, preserving real `-O0` forced capture, SPMD, and `-O2`; `lower_walk_expr.c` untouched). Final signed disposable candidate **`D1v2` (`093640471bf59ec974a3bda66f748b122a667618`, tree `95875abcd57f`, pad-0 binary `784300c14a3b...`)** (`trial-d/INDEX.md`, `trial-d/branch-manifest.tsv`, `trial-d/bins-sha256sums.txt`):
- **Unwaived hot-set gate failure (diagnostic only, never shippable, ZERO `16/16` pass claim on `D1` or `D1v2`):** Real counted B1 hot total is **`27,668 B`** (`.text.wf_opt_b1` `21,777 B` + `wf_lower_function_body_fast` `5,891 B`; **`+3,092 B` over `24,576 B`**, `0` `vzeroupper`), plus **`259 B`** of mode-specific zero-branch cold helpers outside the hot budget (`14 + 27 + 171 + 47 B`). Unmodified `wf_gates` (`exit=1`), strict hard-failing real hot-set gate (`patches/wf_gates_trial_d_strict.patch`, `exit=1`), and failing diagnostic companion (`patches/wf_gates_trial_d_diag_companion.patch`, `exit=1`) all fail closed; the earlier `patches/wf_gates_trial_d_hotset_only.patch` / `logs/wf-gates-trial-d-full16.log` runner is preserved strictly as **INVALIDATED** (analytical proof of its `strncmp("it has ", 7)` false-accept on `it has a vzeroupper`).
- **Single mode decision & GDB runtime proof (`trial-d/probes/d1v2-runtime-single-dispatch-proof.txt`):** One `dispatch_key` switch (`0x62ec54`) per loop iteration (`0x62ec10..0x62ef24`), `11` hits/mode in GDB (`-O0` direct vs `-O2` IR), zero `wf_place_begin` in loop header, zero mode tests in the 4 preselected cold helpers. Initial `verify_single_walk.py` false negative (`0x62f7e0 -> 0x62ec2b` after `0x62f7d7 call wf_flush_mops_cold`) documented explicitly as a cold-flush return jump, not a second loop latch.
- **Equivalence & hardened comparator fixes (`trial-d/matrices/`, `trial-d/probes/d1v2-corpora-comparator-faults.txt`, `trial-d/probes/d1v2-opt-list-verify-fallback-spmd-run-v2.txt`):**
  - Fresh 424×2 plain corpus (`19/19` inline controls, `compare_opt_v4.py`): `848/848` EXACT MATCH (`401` acc / `23` rej) at BOTH `-O0` (`0` diffs vs Stage 0) and `-O2` (`381/401` distinct from `-O0`).
  - 8 pinned corpora (`1,594` units × 2 levels, `SOURCE_DATE_EPOCH=1700000000`): `8/8` byte-identical at `-O0`; `5/5` genuinely optimized (`sqlite3`, `shell`, `lua33`, `musl1336`, `ctest220`) byte-identical and distinct from `-O0` at `-O2`; `raddbg`/`radbin`/`lnk` explicitly labeled `effective=-O0` (`corpora.h` appends `-O0`, NOT claimed as optimized equivalence). Authoritative `check_8_corpora` regeneration on unchanged `D0` matches preserved v1 `D1` and `D1v2` bit-for-bit (`75018e2e...` / `1d64bb65...`, `937 B`), while `run_trial_d_checks_v2.py` proves pre-fix exit-0 empty/missing/non-ELF escapes (`F1..F3`) and post-fix fail-closed (`F1..F5`), fixes `--opt-capture-stats` parsing (`sqlite3` `2,550` captured / `2,544` fallback; `shell` `552` / `546`), and verifies all 8 pads on `sqlite3`+`shell` at both levels.
  - `[calls]` gate GCC record (no edit to `known.tsv`): host `/usr/bin/gcc` (`16.2.1 20261122`, `logs/d1v2-wf-gates-diag.log`) failed `6` listed-but-now-correct `unnamed-wide-union` cases (`v3:150`, `v4:53,76,113,219,346`); pinned cached `gcc (GCC) 16.2.1 20260810` (`logs/d1v2-wf-gates-diag-calls-gcc20260810.log`) passed `[calls]` (`2,700` signatures, `0` unexpected) while keeping final status `FAILED (exit=1)` for hot-size.
- **Independent throwaway fault proofs & zero-commit placement glue:** Fault (i) split-loop `D0` rejected by `verify_single_walk.py`; Fault (ii) direct-only dangling `else` prints wrong `2 2 0 1` at `-O0` while untouched IR `-O2` optimizes and prints `0 0 2 1`; Fault (iii) tiny assembly fixtures (`exact_limit_24576`, `+1`, `vzeroupper` within & over limit) pass `4/4` after `mkdtemp()` temp-dir ownership fix (`probes/d1v2-fault-iii-mkdtemp-recheck.txt`). Zero-commit `git write-tree` glue (`patches/wf_bench_trial_d_v2_glue.patch` / `wf_bench_trial_d_v2_from_a.patch`) enforces strict `10`-sym (`D0`) vs `9`-sym (`D1v2`) optimizer hot sets (`8/8` pads PASS, `5/5` negative controls rejected).

---

## Reproducing & Verifying Patches in Independent Disposable Archives

Every Trial A, B, C, and D source patch (plus Trial A's `--text` layout/order patches) can be restored and verified from frozen `buster@f52284f6477a5f5e152c898d10e7bf29f80410f1` in an **independent clean `mktemp -d` directory per variant** without creating fake commits (`git init -q && git add -A` on the pristine extracted tree is sufficient for `git apply --check`, `git apply`, and `git diff --check`; verified directly in `trial-d/probes/replay-verification.txt`):

```sh
# Documented equivalent replay helper (set BUSTER_ROOT and RECORD to your local paths):
BUSTER_ROOT="<BUSTER_ROOT>"
RECORD="<RECORD>"
FROZEN="f52284f6477a5f5e152c898d10e7bf29f80410f1"

restore_clean() {
  local label="$1"; shift
  local dst
  dst="$(mktemp -d "/tmp/buster-7195-${label}.XXXXXX")"
  git -C "$BUSTER_ROOT" archive "$FROZEN" | tar -x -C "$dst"
  git -C "$dst" init -q
  git -C "$dst" add -A
  for p in "$@"; do
    git -C "$dst" apply --check "$p"
    git -C "$dst" apply "$p"
  done
  git -C "$dst" diff --check
  printf '%s\n' "$dst"
}

# Each example uses its own independent clean archive (NEVER stacked onto another arm):
A4R_DIR="$(restore_clean a4r "$RECORD/trial-a/patches/a4r-source.patch" "$RECORD/trial-a/patches/a4r-layout.patch")"
B3P_DIR="$(restore_clean b3p "$RECORD/trial-b/patches/b3p-source.patch")"
C2_DIR="$(restore_clean  c2  "$RECORD/trial-c/patches/c2-source-from-frozen.patch" "$RECORD/trial-a/patches/a4r-layout.patch")"
D1V2_DIR="$(restore_clean d1v2 "$RECORD/trial-d/patches/d1v2-source.patch")"
DGLUE_DIR="$(restore_clean dglue "$RECORD/trial-d/patches/wf_bench_trial_d_v2_glue.patch")"
```

- **Command provenance:** Exact recorded commands and bit-for-bit rebuild proofs for `D0` and `D1v2` (`src/buster/tools/dev/pad.c`, `drivers.flags`, and `scripts/` invocations) live in `trial-d/INDEX.md` Section 8 and `trial-d/probes/replay-verification.txt`; reconstructed historical recipes from Stage 0 are labeled explicitly in `baseline/build-and-inputs.md`.

Verify archive integrity per directory:
```sh
(cd <RECORD>/trial-a && sha256sum -c sha256sums.txt)
(cd <RECORD>/trial-b && sha256sum -c sha256sums.txt)
(cd <RECORD>/trial-c && sha256sum -c sha256sums.txt)
(cd <RECORD>/trial-d && sha256sum -c sha256sums.txt)
(cd <RECORD>/counts-prep && sha256sum -c sha256sums.txt)
(cd <RECORD>/counts-live && sed -n '/^## On-main files/,/^## Archived files/p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -)
(cd <RECORD>/sweeps-a && sed -n '/^## On-main files/,/^## Archived files/p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -)
(cd <RECORD>/sweeps-bd && sed -n '/^## On-main files/,/^## Archived files/p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -)
(cd <RECORD>/sweeps-c && sed -n '/^## On-main files/,/^## Archived files/p' sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -)
(cd <RECORD> && sed -n '/^## Archived files/,/^$/p' baseline/sha256sums.txt | grep -E '^[0-9a-f]{64}  ' | sha256sum -c -)
```

---

## Live Pad-0 Zen 5 Hardware Counts & Trials A/B/C/D Eight-Placement Timing (`counts-prep/`, `counts-live/`, `sweeps-a/`, `sweeps-bd/`, `sweeps-c/`, Complete)

- **Hardened counting protocol, C tooling & offline fault proofs (`counts-prep/`):** Synchronized `{...}` hardware brace groups `G1`–`G4` under `perf stat -j --no-scale` (zero `0x81`), exact `l2_diff == 0` check, `O_EXCL` outputs, independent signed binary registry (`manifests/known-arms-registry.tsv`), pre/post fault escapes & rejections (`F1a`–`F3f`), minimal timed C launcher (`tools/wf_c_launch_timed.c`), and parameterized `benchpress` preflight/orchestration scripts.
- **Live 9700X CPU-2 pad-0 counts (`counts-live/INDEX.md`, run `live-20270101T004243Z`):** **`42/42` datasets (`8,964` slots)** verified at **`100.0%` running** (zero multiplexing) and **`2,056/2,056` exact G3 L2 hardware identities (`l2_diff = 0`)**, with independent pre/post verification (`series-c-preflight.tsv == series-c-postflight.tsv`, `81/81` post-run binary/registry SHA matches) and all 3 initial bash `$GROUPS=1000` failed holds preserved honestly in `locks-ledger.tsv`. All 42 untouched `raw-perf-*.jsonl` files (with `# slot cycle=... rot=...` markers) and `aggregates/master-summary.json` (`1.52 MB`) are preserved permanently via `.github/scripts/archive.sh` in `ARCHIVED.tsv`; all 42 untouched `raw-slots-*.tsv` and 42 full unrounded `aggregates/agg-*.txt` reports live directly on `main`.
- **Trial A eight-placement timing sweeps (`sweeps-a/INDEX.md`, `8/8` ordered comparisons, `272` initial + `226` retest = `498` cells, `33` valid short stops, `0` mismatches):**
  - Full-precision verification from untouched raw files (`sweeps-a/all-cells-full-precision.tsv`, hardened `#7192` alternating-sets stream & receipt validator with `6/6` offline fault controls passing in `sweeps-a/fault-controls-proof.txt`), all-pad (`56` deduplicated binaries covering all `128` sweep slots on `minipc`) + target-host `benchpress` `p0` object equivalence corroboration (`sweeps-a/object-equivalence-all-pads.txt`, `sweeps-a/object-equivalence-benchpress-p0.txt`, explicitly distinguished from pre-timing `p0` checks), whitelist-only `SOURCE_DATE_EPOCH=1700000000` controller/child receipts, sanitized 8-column `sweep-clock-v2` logs, and signed sibling-branch ancestry/DCO receipts. All `498` untouched `results/raw/*.raw` files are archived permanently in `ARCHIVED.tsv` via `.github/scripts/archive.sh`.
  - Summary (`head / base`, diagnostic research only — **NOT PR speed evidence**):
    - `1-a4r-vs-a6` (`A4R / A6`, 8 corpora): `rc=1` OVER (`63/64 > 1.01`, mean `1.016885`, worst `1.025575` `ctest220@p1056`).
    - `2-a4-vs-a6` (`A4 / A6`, 8 corpora): `rc=1` OVER (`64/64 > 1.01`, mean `1.020917`, worst `1.033259` `ctest220@p1056`); `A4 - A4R` corpus-mean differences span `+0.074` pp (`raddbg`) to `+0.958` pp (`ctest220`).
    - `3-a4r-vs-a6_committed` (`A4R / A6_committed`, 8 corpora, native ancestry): `rc=1` OVER (`48/64 > 1.01`, mean `1.013445`, worst `1.022384` `lnk@p528`; `raddbg@p0` retest `1.009998913` WITHIN; `musl1336@p0` `15r` valid short stop `upper=1.004816`).
    - `4-a6-vs-a6_committed` (`A6 / A6_committed`, `sqlite3,shell`, native ancestry): `rc=0` WITHIN (`0/16 > 1.01`, mean `0.995612`, worst `1.002005`).
    - `5-a5-vs-a6` (`A5 / A6`, `sqlite3,shell`): `rc=0` WITHIN (`0/16 > 1.01`, mean `0.999217`, worst `1.002155`).
    - `6-a4r-vs-a5` (`A4R / A5`, `sqlite3,shell`): `rc=1` OVER (`15/16 > 1.01`, mean `1.017228`, worst `1.020047`).
    - `7-a2b-vs-a6` (`A2b / A6`, `sqlite3,shell`): `rc=1` OVER (`16/16 > 1.01`, mean `1.032620`, worst `1.041285`).
    - `8-a1-vs-a6` (`A1 / A6`, `sqlite3,shell`, **DIAGNOSTIC ONLY non-byte-equal real forced capture**): `rc=1` OVER (`16/16 > 1.01`, mean `1.117944`, worst `1.132211`).
- **Trial B (6 sweeps) & Trial D (2 sweeps) eight-placement timing sweeps (`sweeps-bd/INDEX.md`, `8/8` ordered comparisons on `sqlite3,shell`, `128` initial + `1` retest = `129` cells, `121` valid short stops, `0` mismatches):**
  - All 8 used native ancestry over frozen `f52284f6477a`, passed `build/dco audit`, passed pre-send all-16-pad object/status/stdout/stderr byte-equality checks (`16/16` per sweep) and side-specific 8-pad placement checks (`7/7` `buster-cc` for B; strict `optimizer-10` vs `optimizer-shared-body-9` via `wf_bench_trial_d_v2` for D), and captured live `SOURCE_DATE_EPOCH=1700000000` receipts down to `--sweep time` / child compilers. All `129` untouched `results/raw/*.raw` files are archived permanently in `ARCHIVED.tsv` via `.github/scripts/archive.sh`.
  - **Trial B (`-O0` both sides, `B0 == f52284f6477a`, byte-equal diagnostic research only — near-one ratios do NOT prove zero overhead, activated hook costs are unknown, no extrapolation beyond `sqlite3`/`shell`):**
    - `1-b1-vs-b0` (`B1 / B0`, `'w'` walk switches): `rc=0`, mean `0.999585`, slowest `1.006980` (`shell@p2112`).
    - `2-b2p-vs-b0` (`B2p / B0`, **primary `scripts/proto.py` 4-helper `p` replay**): `rc=0`, mean `1.002043`, slowest `1.007777` (`shell@p2640`).
    - `3-b3p-vs-b0` (`B3p / B0`, **primary `scripts/proto.py` `wp` replay**): `rc=0`, mean `1.001429`, slowest `1.006438` (`shell@p0`).
    - `4-b4-vs-b0` (`B4 / B0`, 64B SIMD-block lex+PP `'lp'`): `rc=0`, mean `0.998620`, slowest `1.002246` (`shell@p2640`).
    - `5-b2-vs-b0` (`B2 / B0`, extended `'p+'` grouped batch sites, 1/batch not per lane): `rc=0`, mean `1.001347`, slowest `1.005544` (`shell@p0`).
    - `6-b3-vs-b0` (`B3 / B0`, extended `'wp+'` grouped batch sites, 1/batch not per lane): `rc=0`, mean `1.002492`, slowest `1.007685` (`shell@p1056`).
  - **Trial D (`D1v2 = 093640471bf5` vs `D0 = f52284f6477a` — byte-equal within each level, hot-set size FAILED `27,668 B > 24,576 B`, strictly DIAGNOSTIC ONLY, NEVER a full pass):**
    - `7-d1v2-vs-d0-o0` (`-O0`, real forced capture on both): speed `rc=0`, mean `1.003237`, slowest `1.009235` (`shell@p1056`; `sqlite3@p3168` retested `1.0115 -> 1.0052`).
    - `8-d1v2-vs-d0-o2` (`-O2`, genuinely optimized, `--opt-list` & `-O2 != -O0` verified): speed `rc=0`, mean `1.001763`, slowest `1.006048` (`sqlite3@p3696`).
- **Trial C eight-placement unbatched one-process paired timing (`sweeps-c/INDEX.md`, `5` ordered pairs × `8` pads × `2` workloads = `80` comparisons, `97` directly recorded holds + `1` recovered initial `p0` control stream = `98` verified streams, `18` mandatory `N=4` retests, max recorded hold `38.881 s`):**
  - Pre-declared research paired experiment (**distinct from `wf_bench --sweep`'s batched corpora and independent of PR speed evidence**): stock unmodified `wf_bench --pair --both-orders --equalize-stack --core-cycles --out-state new --repeat 2 --reps 25 --copies N --cpu 2` (`N=2`, mandatory `N=4` iff exact wall between-files integer `PB*100^8 > PA*101^8`), reviewed `wf_c_launch_timed` for unbatched `ctest220` (`220` fresh processes, launcher included with zero subtraction), all `32` padded binaries preflighted (`minipc` + `benchpress`) and postflighted (`benchpress`, `7,072/7,072` exact ELF objects), all `98 × 12 = 1,176` printed time+cycles CI numbers matching stock `--read-raw` and live stdout within half-ULP (`<= 5e-7`, worst `4.997e-7`), offline fault & nonconstant-oracle controls `F1`–`F4` PASS (`sweeps-c/fault-controls-proof.txt`), and separate audit of recovered `1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2` (`sweeps-c/AUDIT-NOTE-RECOVERED-P0-TINY.md`, all `80/80` deciding cells directly recorded). All `98` immutable `runs/**/raw.txt` files are archived permanently in `ARCHIVED.tsv`.
  - **Summary (`B / A`; timed page faults are `ru_minflt + ru_majflt` per `bench.c:655`; separate non-timed `RUSAGE` controls record `majflt=0`):**
    - `1-c2v2-vs-c2v2` (`C2v2 / C2v2`, identical duplicate control): `tiny` `0/8` OVER (`p0` retested `1.0133 -> 0.9982`, worst `1.008348`, faults Δ `+0.016` mean / `+0.125` worst); unbatched `ctest220` `0/8` OVER (`0.996500..1.000706`, faults Δ `+0.14` mean / `+1.25` worst = `+0.001/+0.006`/f).
    - `2-c2v2-vs-a6` (`C2v2 / A6_fresh`, overall): `tiny` `0/8` OVER (worst `1.009859` `p3168`, faults `44.00/44.00`, `+0.000` on 8/8); unbatched `ctest220` **FAIL 8/8 OVER** (`1.019848..1.033203`, worst `p1056`, mean `+2.746%`, **`+446.05` mean / `+488.62` worst page faults = `+2.027/+2.221`/f**).
    - `3-c0-vs-a6` (`C0=A4R / A6_fresh`, dormant opt linked in): `tiny` `0/8` OVER (worst `1.006403`, faults `-0.016` / `+0.000`); unbatched `ctest220` **FAIL 8/8 OVER** (`1.014163..1.029962`, **`+383.42` mean / `+423.50` worst page faults = `+1.743/+1.925`/f**).
    - `4-c1v2-vs-c0` (`C1v2 / C0`, zero-copy `'cc'` dispatch): `tiny` `0/8` OVER (worst `1.005419`, faults `-0.016` / `+0.000`); unbatched `ctest220` `0/8` OVER (`0.995077..1.006248`, faults `-2.05` mean, range `-14.00..+1.25`).
    - `5-c2v2-vs-c1v2` (`C2v2 / C1v2`, `#7014 buster-ld` linked in): `tiny` `0/8` OVER (`p2640` retested `1.0119 -> 0.9973`, worst `1.002730`, faults `+0.047` / `+0.250`); unbatched `ctest220` wall `0/8` OVER (`1.002625..1.009136`; `p0` `between-files 1.009136` vs `between-rounds 1.010444`), **extra page faults on 8/8 pads (`+64.22` mean / `+66.88` worst = `+0.292/+0.304`/f)**.
- **Key measurement proofs (`counts-live/shell-path-length-and-env-proof.txt`):** (1) All `25` `minipc` vs `benchpress` `shell.o` differences (`+2,720 B = 85 x 32 B`) are proven bit-for-bit (`unshare -rm` exact SHA match on `A6 -O0`, `A1 -O0`, `D0 -O2`) to come from `85` embedded `__FILE__` strings in `.rodata` (absolute path length `68` vs `36`), not host headers; (2) `perf stat` adds `PREFIX=/usr`, `PERF_BUILDID_DIR=.debug`, and lengthens `PATH` (`+2` env pointers / `+59 B`, `144 B` vs `85 B`) relative to direct warmup, while all counted arms remain length-matched to each other.
- **Honest limitations & what is not yet done:**
  - **Pad-0 counts vs 8-placement timing:** Pad-0 counts in `counts-live/` do **not** qualify speed; duplicate `B0_dup` vs `B0` on `B__sqlite3` was `-0.476%` (`cycles_total`) within copy/position uncertainty. All four timing suites (`sweeps-a/`, `sweeps-bd/`, `sweeps-c/`) are now complete; the final cross-trial decision report for `#7195` is pending review.
  - **Recovered initial Trial C control metadata:** `sweeps-c/runs/1-c2v2-vs-c2v2/tiny/p0/attempt-1-n2` has an independently verified raw stream and live stdout (`q=1.013332`), but its hold duration, start/end UTC, and `cmd` array were not persisted before a pre-fix parser abort (`rc=0` inferred; see `sweeps-c/AUDIT-NOTE-RECOVERED-P0-TINY.md`). Its mandatory `N=4` retest (`attempt-2-n4`, `0.998165`) and all `80/80` deciding cells have directly recorded holds.
  - **Trial D hot-set gate failed (`24,145 B -> 27,668 B`, `+3,523 B` growth, `+3,092 B` over `24,576 B`):** Unwaived diagnostic-only prototype; no expression-walk (`lower_walk_expr.c`) trial started.
  - **SPMD excluded from capture-off controls:** `A1b`/`A2b`/`A3`/`A4` capture-off controls apply strictly to ordinary non-SPMD inputs; unmodified `A1` remains the real baseline with `43` plain `-O0` mismatches.
  - **Trial B coverage limits:** `encode.c` `wf_emit_mop` has `0` static callers in `buster-cc` (unexercisable); extended `B2`/`B3` bulk sites insert 1 branch per batch store, not per individual vector lane.
  - **Program-start & launcher scope (`C-ctest220`):** Includes `wf_c_launch_timed` launcher overhead raw (no subtraction); no `-g` extrapolation; no steps 2..6.
  - **Fatal/usage prefix differences outside measured plain units:** `A1..A4` retain `buster-opt:` usage/fatal prefixes and `@manifest` refusal, and `C1`/`C2` require literal `argv[1]="cc"` (missing/unknown subcommand exits `1` with usage).
  - **No shipping changes:** All variants exist strictly as disposable signed scratch revisions and patches in this measurement record.

## Directory Map

| Path | Contents |
| --- | --- |
| `README.md` | Top-level status summary (prep + pad-0 counts + Trials A/B/C/D timing complete; final decision report pending review), patch-restore procedure, and limitations |
| `ARCHIVED.tsv` | Exact Git commit/blob retrieval manifest (`.github/scripts/archive.sh`) for bulky raw evidence (`42` `counts-live` `raw-perf-*.jsonl` + `master-summary.json`; `498` `sweeps-a`, `129` `sweeps-bd`, and `98` `sweeps-c` raw files) |
| `baseline/` | Stage 0 frozen baseline (`README` summary above, `build-and-inputs.md` `V1..V3`, 424×2 TSVs, 43-unit ELF64 analysis, hardened `17/17` comparator, `sha256sums.txt`) |
| `trial-a/` | Trial A (`INDEX.md`, `branch-manifest.tsv`, source + `--text` layout + approved `--sweep` glue patches, `bins-sha256sums.txt`, `layouts-sha256sums.txt`, fault proofs, 424×2 & 8-corpora tables, `SOURCE_DATE_EPOCH` clock proof, Zen 5 counter plan, C/Python tools, `sha256sums.txt`) |
| `trial-b/` | Trial B (`INDEX.md`, `branch-manifest.tsv`, `B1`/`B2p`/`B3p`/`B2`/`B3`/`B4` patches, fault patches & BEFORE/AFTER proofs, disassembly/loop/encounter proofs, preserved invalid `399/25` & corrected `v3` `401/23` `848/848` Stage 0 cross-check, `bins-sha256sums.txt`, tools, `sha256sums.txt`) |
| `trial-c/` | Trial C (`INDEX.md`, `branch-manifest.tsv`, v2 zero-copy `C1`/`C2` patches, preserved `legacy-v1-stack-copy/`, BEFORE/AFTER fault proofs C-(i)..C-(iv), isolated `ld` / `--wf-opt` / zero-touch / stack-frame / ISA / 8-pad placement proofs, `3,310`-proc `ctest220` + `int x;` matrices, hardened launcher + fixed `measurement-plan-c.md`, `bins-sha256sums.txt`, `sha256sums.txt`) |
| `trial-d/` | Trial D statement-walk disposable diagnostic (`INDEX.md`, `branch-manifest.tsv`, `D1`/`D1v2` & zero-commit `wf_bench` & `wf_gates` patches incl. preserved invalidated runner, `27,668 B > 24,576 B` red hot-set logs, host vs pinned GCC `[calls]` logs, GDB single-dispatch proof, Faults (i)–(iii) + comparator pre/post fault proof, `check_8_corpora` corroboration, 424×2 `-O0`/`-O2` matrices, parameterized scripts, `bins-sha256sums.txt`, `sha256sums.txt`) |
| `counts-prep/` | Hardened v2 Zen 5 counting protocol (`INDEX.md`, C sources `wf_count_driver.c` & `wf_c_launch_timed.c`, Python verifier/aggregator/preflight scripts, `benchpress-counts-invocations.sh`, preserved v1 pre-fix fault sources & BEFORE/AFTER proofs `F1a`–`F3f`, verified denominators, 12 `minipc` preflight manifests & dry runs, `sha256sums.txt`) |
| `counts-live/` | Live 9700X CPU-2 pad-0 counts (`INDEX.md`, `shell-path-length-and-env-proof.txt`, `analyze_live_counts.py`, `build_index.py`, `live-20270101T004243Z/` with 57-hold `locks-ledger.tsv` + lock logs, Phase 0a/0b/0c + Phase 3 postflight receipts, 42 untouched `raw-slots-*.tsv`, 42 `run-meta-*.txt`, 42 full unrounded `aggregates/agg-*.txt`, `sha256sums.txt`; 42 untouched `raw-perf-*.jsonl` + `master-summary.json` archived in `ARCHIVED.tsv`) |
| `sweeps-a/` | Reviewed Trial A eight-placement sweeps (`INDEX.md`, `all-cells-full-precision.tsv`, `object-equivalence-all-pads.txt`, `object-equivalence-benchpress-p0.txt`, `fault-controls-proof.txt`, `branch-ancestry-and-dco-receipt.txt`, `build_sweeps_index.py`, `test_sweeps_index_faults.py`, `check_sweep_corpora.c`, `verify_trial_a_objects.py`, `sweep_a_helper.py`, per-sweep `manifest`/`revisions`/`bins16-sha256.txt`/`build.log`/`send.log`/`report-final.txt`/`clocks.tsv`/`epoch-controller-receipt.txt`/`results/machine`, `sha256sums.txt`; all `498` untouched `results/raw/*.raw` archived in `ARCHIVED.tsv`) |
| `sweeps-bd/` | Reviewed Trial B (`6`) & Trial D (`2`, diagnostic-only hot-set FAIL) eight-placement sweeps (`INDEX.md`, `all-cells-full-precision.tsv`, `fault-controls-proof.txt`, `build_sweeps_bd_index.py`, `sweep_bd_helper.py`, per-sweep `manifest`/`revisions`/`bins16-sha256.txt`/`preflight-all-pads.txt`/`build.log`/`send.log`/`report-final.txt`/`clocks.tsv`/`epoch-controller-receipt.txt`/`results/machine`, `sha256sums.txt`; all `129` untouched `results/raw/*.raw` archived in `ARCHIVED.tsv`) |
| `sweeps-c/` | Reviewed Trial C eight-placement unbatched one-process paired timing (`INDEX.md`, `AUDIT-NOTE-RECOVERED-P0-TINY.md`, `all-comparisons.tsv`, `all-attempts.tsv`, `bins32-manifest.tsv`, `placements-all32.txt`, `preflight-minipc-all32.txt`, `preflight-benchpress-all32.txt`, `preflight-benchpress-hold.log`, `postflight-benchpress-all32.txt`, `postflight-benchpress-hold.log`, `fault-controls-proof.txt` (`F1`–`F4`), `wf_c_analyze.py`, `test_trial_c_faults.py`, `preflight_trial_c.py`, `run_trial_c_benchpress.py`, `build_trial_c_report.py`, `runs/locks-ledger.tsv`, per-attempt `meta.json`/`wf_bench.stdout.txt`/`wf_bench.stderr.txt`/`copy-inodes.json`/`decision.json`, `sha256sums.txt`; all `98` immutable `runs/**/raw.txt` archived in `ARCHIVED.tsv`) |
