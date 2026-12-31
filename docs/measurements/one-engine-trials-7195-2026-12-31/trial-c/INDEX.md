# Trial C Prototype & Functional Validation Review Index (`buster#7195`, Step 1 of `#7187`)

**Status:** Trial C v2 zero-copy prototype, independent fault-sensitivity proofs & functional validation on `minipc` ONLY — **no timings, no 9700X runs, no `benchpress` access, no pushes to `buster`, no PRs/issues touched, no Trial D code.**
- Frozen `buster` commit: `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- Parent worktree branch: `neon/astra-7187-7195` (clean, `0` dirty entries, `build/dco audit` clean)
- Starting point `C0 = A4R`: verified signed branch `trial-a/a4r` (`91486dbd556d2d5ac32e53f1d38d5bed1f7db50e`, binary `feffd3bf035d75b45b0b9121023c70fa7764de8458db80d35cea617029612837`), rebuilt bit-for-bit identically (`bins/c0_rebuild_verify/buster-cc`) to confirm exact toolchain/flag reproducibility.
- Toolchain & layout: pinned upstream Clang `23.1.4` + LLD `23.1.4`, `BUSTER_HOST_ARCH=znver5`, `A4R`'s frozen `drivers.flags` (`cb6de0c0...`), `cc.ld`, and fixed same-day `cc.layout` (`b5db8f47...`) / `cc.order` (`c517a094...`).
- **v2 zero-copy dispatch (`C1` and `C2`):** Eliminated v1's 2,048-byte `stack_argv[256]` copy in `wf_cc_main` by forwarding `(argc - 1, argv + 1)` directly to `wf_cc_run_inner` / `wf_cc_run_ld_inproc_cold` (`cc.c`, `cli.c`, `opt/cli.c` never read `argv[0]`; `buster-ld` receives `"ld"` in `argv[0]`). Disassembly proves `wf_cc_main` allocates `sub $0xd8,%rsp` (`216 B`, exact match to `C0=A4R`, vs `sub $0x8e8,%rsp` `2,280 B` in legacy v1). Legacy v1 branches, patches, probes, and binary SHA-256s are preserved separately under `legacy-v1-stack-copy/` (`a3dfa2ba451a` / `44359f5b60e2`).
- Unavoidable `C2`-only build additions (explicitly disclosed): `#7014` `src/buster/unity/buster-ld.c` (unchanged) compiles as a separate object `buster_ld.o` with `buster-ld`'s own production Release flags (`-O3 -fno-pie -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_STATIC=1 -DBUSTER_TRIAL_C2_INPROC_LD=1 -ffunction-sections -fdata-sections`) and links with `-Wl,--push-state,--as-needed -lm -Wl,--pop-state -ldl`. `src/buster/unity/buster-ld.c`, `cc.ld` (all assertions pass), `cc.layout`, `cc.order`, and `drivers.flags` are UNCHANGED.
- All paths below are relative to `build/evidence-7195/trial-c/`.

## Trial C Signed Branches, ELF Footprint & Verification Summary (`repo/`, DCO + `git diff --check` Clean)

| Arm | Description | Signed Commit (Tree) | Pad-0 Binary SHA-256 (`file` / `.text`) | `PT_LOAD` / File 4K / Mem 4K Pages | `wf_cc_main` Stack Sub | 8-Pad Placements (`0..3696`) | Hardened Per-Process `ctest220` (`-w -c`, `-w -O0 -c`, `-c`) + `int x;` (`-c`, `-O0 -c`) | Patch |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `C0=A4R` | Verified cc-first `A4R` (no prefix, in-process opt behind `--wf-opt`) | `91486dbd556d` (`a629309528e9`) | `feffd3bf035d...` (`4,709,624 B` / `3,398,198 B`) | `3` / `1,076` / `85,874` | `sub $0xd8,%rsp` (`216 B`) | verified in Trial A | **`220/220 × 3` + `1/1 × 2`** exact + valid ELF | *(Trial A)* |
| `C1` (v2) | `A4R` + zero-copy literal `argv[1]="cc"` forwarding `(argc - 1, argv + 1)` | `3c844923130e` (`4c5ed23f888d`) | `7f70cc38dae8...` (`4,709,624 B` / `3,398,262 B`, `+64 B`) | `3` / `1,076` / `85,874` | `sub $0xd8,%rsp` (`216 B`) | **`10/10` PASS** (`min line=4`) | **`220/220 × 3` + `1/1 × 2`** exact + valid ELF | `patches/c1-from-a4r.patch` |
| `C2` (v2) | `C1` + linked-in `#7014` `buster-ld` via `"ld"` after CPU check + late glibc | `9dbee9e10ce5` (`b4751e451d99`) | `21808bc7679c...` (`6,659,752 B` / `5,049,846 B`, `+1,651,648 B`) | `3` / `1,528` / `86,383` | `sub $0xd8,%rsp` (`216 B`) | **`10/10` opt + `8/8` ld PASS** (`min line=4`) | **`220/220 × 3` + `1/1 × 2`** exact + valid ELF | `patches/c2-from-c1.patch` |
| `C1` (v1 legacy) | Preserved untimed `stack_argv[256]` prototype (retired before timing) | `a3dfa2ba451a` (`f0301cb0b893`) | `b3af9b7c...` (`4,709,624 B` / `3,398,454 B`) | `3` / `1,076` / `85,874` | `sub $0x8e8,%rsp` (`2,280 B`) | archived | archived | `legacy-v1-stack-copy/patches/` |
| `C2` (v1 legacy) | Preserved untimed `stack_argv[256]` prototype (retired before timing) | `44359f5b60e2` (`6033c7942334`) | `24c08f40...` (`6,659,752 B` / `5,050,102 B`) | `3` / `1,528` / `86,383` | `sub $0x8e8,%rsp` (`2,280 B`) | archived | archived | `legacy-v1-stack-copy/patches/` |

## Independent Sensitivity Fault Proofs (`faults/`, `probes/trial-c-fault-sensitivity-proofs.txt`)

All 4 faults planted on disposable throwaways BEFORE tightening checks, preserving BEFORE misses, AFTER rejections, and honest restorations:
1. **Fault C-(i) (`faults/c2-fault-eager-glibc.patch`, binary `3869104d...`):** Eagerly initializes glibc on plain `"cc"` entry. `tiny_int_x.o` stays byte-identical (`1321aaf3...`), proving byte checks alone miss it; `probe_sym_hits` catches `wf_cc_start_glibc=1, wf_cc_enter_glibc=1, __libc_start_main=1` (honest `C2`: `0/0/0`).
2. **Fault C-(ii) (duplicate unit in 220-line list `00220.c -> 00001.c`, count still 220):** **BEFORE:** `trial_c_perproc_ctest220_v1` exited `0` (MISSED). **AFTER:** hardened launcher v2 (FIPS 180-4 SHA-256 + pairwise uniqueness + pinned `--expect-inputs-sha256 c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948`) rejects duplicate list (`rc=1`) AND swapped-order unique list (`SHA-256 mismatch`), and hardened `compare_ctest220_and_tiny.py` rejects duplicate list (`rc=2`); honest restored list passes (`rc=0`).
3. **Fault C-(iii) (fake-success exit `0` no object / 0-byte object / identical exit `1`):** **BEFORE:** launcher v1 exited `0` on fake exit `0` without object (MISSED). **AFTER:** hardened launcher v2 (`lstat ENOENT` pre-spawn + regular `st_size >= 64` + `\x7fELF` post-spawn) rejects missing & 0-byte objects (`rc=1`), and hardened comparator rejects missing, 0-byte, and identical-exit-`1` failures (`rc=2`, `HARNESS_FAIL_INVALID_OR_REJECTED`).
4. **Fault C-(iv) (`faults/c2-fault-noop-ld.patch`, binary `18dfcac6...`):** `C2 ld` exits `0` without calling `buster_ld_inproc_main` or linking anything. Caught by isolated link proof (`out_exists=False, buster_ld_inproc_main_hits=0`); restored honest `C2` passes (`out_exists=True, exec_rc=42, hits=1`).

## Key v2 Functional, Isolation & Launcher Proofs (`probes/trial-c-functional-and-elf-probes.txt`, `probes/launcher-functional-check.txt`)

- **Isolated `C2 ld` smoke links (standalone empty temp dir, ZERO siblings, `strace -f -e trace=execve`):**
  - Freestanding multi-object static link: `rc=0`, **`execve_count=1`**, linked binary exits `42`, `stdout='C2_LD_FREESTANDING_OK\n'`.
  - Dynamic glibc `main()` link: `rc=0`, **`execve_count=1`**, linked binary exits `0`, `stdout='C2_LD_GLIBC_OK 42\n'`.
  - Honest `ld` errors (missing `.o`, unknown flag): `rc=1`, `execve=1`, no stray output, genuine `link-foreign:` diagnostic.
- **Preserved `--wf-opt -O2 --opt-list` & `-o --wf-opt` operand safety (`C1` and `C2` v2, isolated copies):**
  - `cc --wf-opt -O2 --opt-list`: `rc=0`, `execve=1`, `44d349ea...` matching `A4R`; `cc -O2` & `cc -c ... -o --wf-opt` stay on plain `cc` (`277837d1...`).
- **Ptrace zero-touch proof (`probe_sym_hits`) on plain `tiny_int_x.c` & `mode_probe.c`:**
  - `C0`, `C1 cc`, `C2 cc`: **`0` hits** on `wf_opt_init_cold`, `wf_cc_run_opt_inproc_cold`, `wf_cc_start_glibc`, `wf_cc_enter_glibc`, `__libc_start_main`, AND (on `C2`) **`0` hits** on `wf_cc_run_ld_inproc_cold`, `buster_ld_inproc_main`, `run_foreign_link`, `foreign_link_relocations_range_checked` (`execve=1`).
  - Positive controls: `C1`/`C2 cc --wf-opt -O2` (`wf_cc_run_opt_inproc_cold=1, wf_opt_init_cold=1`); `C2 ld` (`wf_cc_run_ld_inproc_cold=1, wf_cc_start_glibc=1, buster_ld_inproc_main=1, run_foreign_link=1`).
- **ISA host-tier guard (`--host-tier=v3`):** Both `C1` v2 and `C2` v2 exit `1` cleanly with the `#5672` AVX-512 diagnostic (zero `SIGILL`).
- **Deliberate error & stale-object cleanup:** Missing/unknown subcommand exits `1` with usage diagnostic and zero stray object; `cc` syntax error & missing source remove pre-seeded stale `.o` files cleanly.
- **Hardened per-process launcher (`probes/launcher-functional-check.txt`):** Verified 16 distinct copy inodes, exact `wf_bench-00001234-00..15` -> `u00..u15` mapping across all 16 `A1/B1/B2/A2` slots with exact child stack parity (`stack_ptrs=73, stack_bytes=11686` across all 16 `u00..u15` copies; `11768` for equal-length `u00` vs `u01` on full 220-file runs), `strace` `221` total / `220` compiler `execve`s, and `wait4` accumulated child faults (`12,434`, `~56.5`/proc).

## Review File Map (Relative Paths Inside `build/evidence-7195/trial-c/`)

- **Manifests & Hashes:** `branch-manifest.tsv`, `bins/sha256sums.txt`, `faults/sha256sums.txt`, `sha256sums.txt`
- **Source Diffs (v2 zero-copy, all `git diff --check` clean):**
  - `patches/c1-from-a4r.patch`, `patches/c2-from-c1.patch`, `patches/c2-from-a4r.patch`, `patches/c1-source-from-frozen.patch`, `patches/c2-source-from-frozen.patch`
- **Fault Proofs & Preserved v1 Artifacts:**
  - `faults/c2-fault-eager-glibc.patch`, `faults/c2-fault-noop-ld.patch`, `faults/trial_c_perproc_ctest220_v1.c`, `faults/compare_ctest220_and_tiny_v1.py`, `probes/trial-c-fault-sensitivity-proofs.txt`
  - `legacy-v1-stack-copy/` (complete preserved v1 `stack_argv[256]` branch manifest, patches, probes, summary, and binary hashes)
- **v2 Probes, ELF Audits & 8-Pad Placements:**
  - `probes/trial-c-functional-and-elf-probes.txt`, `probes/elf-headers-full.txt`, `probes/check-placements-8pads.txt`, `probes/launcher-functional-check.txt`, `probes/dco-and-hygiene.txt`
- **Hardened Per-Process Correctness Matrices (`3,310` separate compiler processes across 5 drivers):**
  - `matrices/ctest220-and-tiny-summary.txt`, `matrices/ctest220-and-tiny-inputs.sha256`, `matrices/ctest220.list`, `matrices/tiny_int_x.c`
  - `matrices/perproc-ctest220_default.tsv`, `matrices/perproc-ctest220_O0.tsv`, `matrices/perproc-ctest220_now_def.tsv`, `matrices/perproc-tiny_default.tsv`, `matrices/perproc-tiny_O0.tsv`
- **Build Logs:** `logs/build-c0-verify.log`, `logs/build-c1-p0.log`..`p3696.log`, `logs/build-c2-p0.log`..`p3696.log`
- **Fixed 9700X Plan & Tools:** `measurement-plan-c.md`, `tools/apply_trial_c.py`, `tools/verify_trial_c_probes.py`, `tools/compare_ctest220_and_tiny.py`, `tools/run_trial_c_faults.py`, `tools/trial_c_perproc_ctest220.c`
