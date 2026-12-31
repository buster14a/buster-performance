# `buster#7195` — One-Engine Trials Baseline Record (Stage 0 Only)

> **STATUS: INCOMPLETE — STAGE 0 FUNCTIONAL BASELINE ONLY.**
> **NO TIMING, NO `perf` COUNTS, NO 9700X (`benchpress`) RUNS, NO SPEED QUALIFICATION, NO TRIAL VARIANTS BUILT.**
> Nothing in this record qualifies compile speed, code placement, or any trial arm (A–D) of [buster14a/buster#7195](https://github.com/buster14a/buster/issues/7195) / [#7187](https://github.com/buster14a/buster/issues/7187).
> **There is no waiver for the 43 plain `-O0` object mismatches documented below.**

## Frozen Identity & Environment

- **Issue:** [buster14a/buster#7195](https://github.com/buster14a/buster/issues/7195) (Step 1 of [#7187](https://github.com/buster14a/buster/issues/7187))
- **Frozen `buster` commit:** `f52284f6477a5f5e152c898d10e7bf29f80410f1` (`Merge PR #7014`, matches `origin/main` at freeze)
- **Frozen `buster` tree:** `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`
- **Pinned compiler toolchain (`src/buster/tools/ci/hosted-tools.lock`):**
  - `clang version 23.1.4` (`https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`, target `x86_64-unknown-linux-gnu`)
  - `LLD 23.1.4` (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`)
  - `llvm-nm` (from the same LLVM 23.1.4 bundle)
- **Inspection & harness tools (non-timing functional build host, Linux `7.4.0-6-cachyos x86_64`, AMD Ryzen 9 7940HS Zen 4 AVX-512):**
  - `GNU readelf (GNU Binutils) 2.47`
  - `GNU objdump (GNU Binutils) 2.47`
  - `cmp (GNU diffutils) 3.12`
  - `Python 3.14.10`
- **Path placeholders used in sanitized public logs/tables** (original unredacted files remain preserved locally outside Git):
  - `<BUSTER_ROOT>`: clean checkout of `buster` at `f52284f6477a5f5e152c898d10e7bf29f80410f1`
  - `<TOOLCHAIN>`: staged pinned upstream LLVM 23.1.4 `bin` parent directory
  - `<INPUTS>`: verified wavefront inputs root (`fetch-pinned corpus --verify` + pinned Git checkouts + Lua 5.4.8)
  - `<WORK>`: local scratch/evidence directory

## Stage 0 Summary — Frozen Unmodified `buster-cc` vs `buster-opt` at Plain `-O0`

Built strictly unmodified `src/buster/app/cc.c` and `src/buster/app/opt.c` with Zen 5 host flags (`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`) and exact production lines from `src/buster/app/drivers.flags` (see `baseline/build-and-inputs.md`):

- `buster-cc` (`3,414,112 B`): `ca27ba35f9dd40c396203e99af89af0f25d84b2d169336d369b39eaae55812a2`
- `buster-opt` (`4,747,040 B`): `ca9317d3a937aa6d95ce2ee1facc541dd98268a790bbd89a9279334c71c6b8c5`
- Mode probe on those exact binaries (`baseline/mode-probe.log`): `buster-cc -O0 == buster-cc -O2 == buster-opt -O0` (`wf_opt_no`, `277837d10e0a9f88...`, `1392 B`), while `buster-opt -O2` and `buster-opt -O2 --opt-list` emit identical optimized objects (`wf_opt_yes`, `44d349ea363cda1e...`, `1384 B`) with stderr `wf_opt_fn: 0 wf_opt_yes optimized`.

### Plain `-O0` Corpus Comparison (`424` unit invocations, `no_w` and `with_w`)

Compared at identical `-O0` flags (no `-march`, `-m*`, `-fPIC`, `-fPIE`, `-g`, or unrelated option changes), equal `cwd`, equal `-o out.o`, fresh output directory per invocation, zero diagnostic normalization/stripping, both **without `-w`** (`baseline/results_no_w.tsv`) and **with `-w`** (`baseline/results_with_w.tsv`). Results were identical between `no_w` and `with_w` across all 424 rows:

| Corpus | Tier | Total | Accepted & Byte-Equal | Accepted & **Obj-Diff** | Rejected & Diag-Equal | RC / Stdout / Stderr Diff |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| `c-testsuite` | gate | 220 | 217 | **3** | 0 | 0 |
| `sqlite` (`sqlite3.c`, `shell.c` × `sys0`, `cli14`) | gate | 4 | 0 | **4** | 0 | 0 |
| `lua` | gate | 33 | 21 | **12** | 0 | 0 |
| `lua` | repo-extra | 1 | 1 | 0 | 0 | 0 |
| `zlib` | gate | 17 | 16 | **1** | 0 | 0 |
| `zlib` | repo-extra | 25 | 20 | **3** | 2 | 0 |
| `libpng` | gate | 17 | 12 | **5** | 0 | 0 |
| `libpng` | repo-extra | 61 | 31 | **9** | 21 | 0 |
| `pcre2` | gate | 33 | 30 | **3** | 0 | 0 |
| `pcre2` | repo-extra | 13 | 10 | **3** | 0 | 0 |
| **Gate total** | | **324** | **296** | **28** | **0** | **0** |
| **All total** | | **424** | **358** | **43** | **23** | **0** |

All 23 rejected corpus units failed with `cc_rc=1`, `opt_rc=1`, empty stdout, non-empty byte-identical stderr (`baseline/rejected-diagnostics.log`), and no output file created.

### Population Note (`424` vs Historical `353` = `310 + 43`)

We have **not** reproduced the precise historical `353`-input (`310` accepted / `43` refused) selection reported in `#7195` on `00bf30388`: no script or file list for that `353`-unit run is archived in `buster-performance` (`one-executable-review-2026-12-31@f3f56df70b`). Our `424`-invocation sweep includes all 324 gate invocations (including `sqlite` in both `sys0` and `cli14`, `+pcre2_chartables.c`, `@zlib_round_trip.c`, `@png_pixels.c`) plus all 100 remaining `.c` files across `lua`, `zlib`, `libpng`, and `pcre2` (`baseline/build-and-inputs.md`). **The exact reason for the different accepted/refused totals (`401`/`23` vs `310`/`43`) is unknown** and is not attributed to compiler fixes or any single factor.

### Direct ELF64 Verification of All 43 Mismatched Objects (`baseline/elf-43-*`)

Direct full-buffer ELF64 verification across all 43 mismatched pairs (`baseline/scripts/analyze_43_elfs.py`, synthetic validator self-tests in `baseline/elf-analyzer-selftest.log` — `7/7` PASS, `baseline/elf-43-summary.txt`, `baseline/elf-43-per-unit.tsv`, `baseline/elf-43-sections.tsv`, plus GNU `readelf`/`objdump` diffs in `baseline/elf-representative-diffs.txt`):

- **`.text` bytes:** **43/43 byte-identical** (direct SHA-256 and full-buffer byte compare; 0 diffs) and **43/43** have identical defined `.text` `FUNC` symbol sets `(name, value, size, bind)`.
- **Non-`.text` differences quantified across the 43 units:**
  - Total ELF file size differs: **5/43** (`libpng/contrib/libtests/pnggetset.c` `+16 B`, `sqlite/shell.c [sys0]` `+32 B`, `sqlite/shell.c [cli14]` `+48 B`, `sqlite/sqlite3.c [sys0]` `+32 B`, `sqlite/sqlite3.c [cli14]` `+16 B`).
  - `.rodata` bytes differ: **23/43**; size differs: **2/43** (`shell.c [sys0]` `68,909 -> 68,929` `+20 B`; `shell.c [cli14]` `77,295 -> 77,315` `+20 B`). Exact raw byte, offset, and NUL-terminated string multiset proof (`baseline/shell-rodata-plus20-proof.txt`): in both `sys0` and `cli14`, `buster-opt` emits one extra `b'   Options:\x00'` (`12 B`, count `1 -> 2`) and two extra `b'off\x00'` (`4 B` each, count `23 -> 25`), summing to `+12 + 8 = +20 B`.
  - `.data` bytes differ: **14/43**; size differs: **10/43** (`libpng/pngerror.c` `-5 B`, `pnggetset.c` `+4 B`, `lua/{lbaselib,ldblib,loslib,lutf8lib}.c` `-8 B` each, `shell.c [sys0]` `+6 B`, `shell.c [cli14]` `+22 B`, `sqlite3.c [sys0]` `+32 B`, `sqlite3.c [cli14]` `+8 B`).
  - `.bss` (`NOBITS`) size differs: **3/43** (`libpng/pngvalid.c` `-4 B`, `sqlite3.c [sys0]` `-32 B`, `sqlite3.c [cli14]` `-32 B`).
  - `.rela.text` raw bytes differ: **40/43** (identical entry count on `43/43`: **35,602** entries on `buster-cc`, **35,602** on `buster-opt`; `17,568` raw-equal + `18,034` raw-differing). Validating **both** sides' resolved symbol descriptors `(name, type, bind, other, section, st_value, st_size)` on every entry (never trusting equal literal `sym_idx` alone, since `.symtab` differs on `43/43`):
    - `14,190`: named symbol exact match (same literal `sym_idx` and identical resolved descriptor & `r_addend`).
    - `7,985`: named symbol literal `sym_idx` shift only (different `sym_idx`, identical resolved descriptor & `r_addend`).
    - `2,221` across **14/43** units: named defined `.rodata`/`.data`/`.bss` `OBJECT` whose section offset (`st_value`) moved while `(name, type, bind, other, sec, st_size, r_addend)` matched (**`25`** at the **same** literal `sym_idx` across the 4 `sqlite3.c`/`shell.c` units + **`2,196`** at a different literal `sym_idx`).
    - `3,353`: section-relative (`STT_SECTION`, same section, same `sym_idx`, same `r_addend`; `0` at different `sym_idx`).
    - `7,853` across **23/43** units: section-relative (`STT_SECTION`, same section, same `sym_idx`, **different `r_addend`**; `0` at different `sym_idx`).
    - **`0` errors** across all `35,602` entries (`0` invalid/out-of-bounds/`STN_UNDEF` symbol indices, `0` `r_offset`/`r_type` diffs, `0` same-index different resolved symbol, `0` diff-index different resolved symbol, `0` named `r_addend` diffs, `0` size or non-data/section `st_value` diffs).
  - `.rela.data` differs: **27/43**.
  - `.eh_frame` raw bytes differ: **20/43** (`0/43` size diffs; **43/43** have identical FDE multisets `(pc_begin, pc_len, CFI bytes)`, **20/43** differ in FDE emission order).
  - `.symtab` and `.strtab` raw bytes differ: **43/43**.
- **Machine-code equality vs relocation semantics and runtime equivalence (what is NOT established):** Identical `.text` machine-code bytes and zero `.rela.text` descriptor errors do **not** establish byte-for-byte target-content equivalence at the `7,853` shifted section-relative addends (`23/43` units), do **not** compare per-object initialized payload bytes for the `2,221` moved defined data/rodata/bss objects (`14/43` units), do **not** verify `.rela.data` target semantics (`27/43` diffs) or section-size differences (`2/43` `.rodata`, `10/43` `.data`, `3/43` `.bss`), and do **not** establish link or runtime equivalence. No link+execute differential test was run in Stage 0; runtime equivalence is **not** claimed, and the 43 actual plain `-O0` object mismatches remain unresolved with no waiver.
- **Plausible mechanism (not proven for all 43 by the unmodified pair alone):** Frozen `src/buster/app/opt.c:87` sets `cfg.force_capture = true` (introduced in PR `#6586`), and `wf_opt_captures()` (`src/buster/compiler/opt/capture.c:1154`) enables function-body capture whenever `opt_level != WF_OPT_O0 || force_capture`. Raw `-O0 --opt-capture-stats` readbacks (`baseline/capture-stats.log`, verified byte-identical `.o` to plain `-O0`) confirm `buster-opt -O0` captures `2,550` functions (`3,329,249 B`) on `sqlite3.c [sys0]`, `552` functions (`882,290 B`) on `shell.c [sys0]`, `3,759` functions (`4,719,129 B`) on `sqlite3.c [cli14]`, and `666` functions (`999,422 B`) on `shell.c [cli14]`. Deferred end-of-unit lowering is a plausible explanation for the symbol/data/rodata/FDE ordering and size diffs, **not** proven by the unmodified pair alone to account for all 43 units; no compiler edits were made to test disabling it in Stage 0.

### Separate Extra CLI / Usage / Fatal / Manifest Probes (`baseline/cli-extra-probes.log`)

Kept strictly outside the 424-unit plain corpus:
- Exact match (3 cases): `missing_input_file`, `syntax_error_located`, `pp_error_located`.
- Driver name + usage line diff (3 cases): `no_args`, `unknown_flag`, `missing_output_arg` (`buster-cc:` vs `buster-opt:` and different `usage:` lines).
- Substantive diff (2 cases):
  - `unwritable_output_dir` (line-0 fatal, `cli_diagnostic.c:1030`): `fatal error: wavefront compile failed (...): memory/io` vs `fatal error: wavefront opt compile failed (...): memory/io`.
  - `manifest_flag` (`@<WORK>/diag_probe_tmp/no_manifest`, `cli.c:1646`): `buster-cc` attempts to open the manifest; `buster-opt` refuses with `batch manifest mode is not supported yet`.

### Comparator Controls & Hardening (`baseline/compare-o0-run1.log`, `controls-*`, `hardening-pre-post.log`)

1. **First run (`baseline/compare-o0-run1.log`):** `10/11` controls passed; `I1b_stale_wrong_valid_elf_despite_exit0` **failed** because `c-testsuite/00001.c` (`return 0;`) and `00002.c` (`return 3-3;`) compile to byte-identical `.o` files under `buster-cc -O0`. Preserved verbatim (path-sanitized).
2. **Second run (`baseline/controls-run2-11of11.log`):** `11/11` PASS after changing `I1b`'s substitute unit in place from `00002.c` to `00003.c`. The archived `baseline/scripts/compare_o0_pre_hardening.py` corresponds to this later `11/11` (`00003.c`) state prior to post-review hardening.
3. **Post-review hardening (`baseline/scripts/compare_o0.py` vs preserved `11/11` `compare_o0_pre_hardening.py`):**
   - Demonstrated pre-hardening bugs (`baseline/hardening-pre-post.log`): two wrappers dying via `SIGSEGV` (`rc=-11`) or exiting `139` / silent `1` passed as `exact_match=True`, and `main()` exited `0` on valid-ELF or diagnostic mismatches whenever controls passed.
   - Hardened `compare_o0.py` classifies signal exits (`rc < 0`), shell/exec/signal-encoded exits (`rc >= 126`), abnormal exits (`rc not in {0, 1}`), and silent non-zero exits (empty stdout & stderr) as `harness_error`, fixes the stale `V2` docstring (`bad_missing_hdr.c`, not `libpng/example.c`), separates overall exit codes (`0` exact match, `1` unit mismatch with passing controls and 0 harness faults, `2` harness/signal/control fault), and adds read-only `--reaggregate`.
   - Verified post-hardening: `17/17` controls PASS (`baseline/controls-hardened-17of17.log`), PRE/POST matrix passes (`baseline/hardening-pre-post.log`), and read-only `--reaggregate` on the untouched saved 424×2 baseline tables exits **`1` (`UNIT_MISMATCH`, `controls_ok=True`, `harness_errors=0`, `86` unit-mode mismatches = `43` `no_w` + `43` `with_w`)** (`baseline/reaggregate-saved.log`).

## Files in This Record

| Path | Contents |
| --- | --- |
| `README.md` | This incomplete Stage 0 summary |
| `baseline/build-and-inputs.md` | Verbatim build commands (sanitized placeholders), `drivers.flags`, Zen 5 host flags, tool versions, binary/input SHA-256s, unpadded vs pad-0 hash notes |
| `baseline/mode-probe.log` | Mode probe readback on exact frozen `buster-cc` and `buster-opt` |
| `baseline/capture-stats.log` | Raw `-O0 --opt-capture-stats` on `sqlite3.c` and `shell.c` (`sys0` & `cli14`) + `.o` readback equality |
| `baseline/compare-o0-run1.log` | First 424×2 run log preserving original `10/11` `I1b` control failure |
| `baseline/controls-run2-11of11.log` | Corrected `11/11` control run (`00003.c`) |
| `baseline/controls-hardened-17of17.log` | Hardened `17/17` control run |
| `baseline/hardening-pre-post.log` | PRE vs POST fault demonstrations (same-signal crash, abnormal exit, valid-ELF/diag mismatch overall exits, `--reaggregate`) |
| `baseline/reaggregate-saved.log` | Read-only `--reaggregate` of untouched saved 424×2 tables (exit `1`) |
| `baseline/results_no_w.tsv` | Complete 424-row plain `-O0` comparison table without `-w` |
| `baseline/results_with_w.tsv` | Complete 424-row plain `-O0` comparison table with `-w` |
| `baseline/rejected-diagnostics.log` | Raw un-normalized stderr/stdout for all 23 rejected plain-corpus units |
| `baseline/cli-extra-probes.log` | Separate 8-case plain `-O0` CLI/usage/fatal/`@manifest` probes |
| `baseline/elf-43-summary.txt` | Quantified ELF64 summary and exact `35,602`-entry full-descriptor `.rela.text` totals across all 43 mismatched units |
| `baseline/elf-43-per-unit.tsv` | 43-row per-unit ELF64 section & full-descriptor relocation breakdown |
| `baseline/elf-43-sections.tsv` | Section-by-section ELF64 table across all 43 mismatched pairs |
| `baseline/elf-analyzer-selftest.log` | Raw synthetic ELF64 relocation-validator self-test output (`7/7` PASS) |
| `baseline/shell-rodata-plus20-proof.txt` | Exact raw bytes, offsets, and count math for `shell.c` `.rodata` `+20 B` |
| `baseline/elf-representative-diffs.txt` | Raw GNU `readelf` 2.47 / `objdump` 2.47 excerpts for 6 representative units |
| `baseline/pmu-event-sources.txt` | Zen 5 PMU event provenance from existing repo docs/notes (no remote work, no counts taken) |
| `baseline/scripts/compare_o0_pre_hardening.py` | Preserved pre-hardening `11/11` (`00003.c`) comparator script |
| `baseline/scripts/compare_o0.py` | Hardened one-off comparator script (external record only) |
| `baseline/scripts/analyze_43_elfs.py` | Hardened one-off ELF64 43-unit full-descriptor verification script with synthetic `--self-test` |
| `baseline/sha256sums.txt` | SHA-256 sums of archived files plus frozen binaries, inputs, and unredacted originals |
