# Stage 0 Frozen Build Commands, Driver Identity, Tools, and Inputs

**Scope:** Non-timing functional baseline only (no 9700X runs, no `perf`, no layout edits, no compiler edits).

## Path Placeholders

- `<BUSTER_ROOT>`: clean `buster` worktree at commit `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`)
- `<TOOLCHAIN>`: staged pinned upstream LLVM 23.1.4 directory (`session-toolchain stage`, matching `src/buster/tools/ci/hosted-tools.lock`)
- `<INPUTS>`: verified wavefront inputs root
- `<WORK>`: local gitignored scratch/evidence directory (`<BUSTER_ROOT>/build/evidence-7195`)

## Exact Tool Versions

- `clang`: `clang version 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5)`, Target `x86_64-unknown-linux-gnu`
- `ld.lld`: `LLD 23.1.4 (https://github.com/llvm/llvm-project 7a941dfb2877a0b8cf30323fefa85ad019e0b0f5) (compatible with GNU linkers)`
- `llvm-nm`: bundled in the same LLVM 23.1.4 toolchain
- `readelf`: `GNU readelf (GNU Binutils) 2.47`
- `objdump`: `GNU objdump (GNU Binutils) 2.47`
- `cmp`: `cmp (GNU diffutils) 3.12`
- `python3`: `Python 3.14.10`
- Build/comparison host kernel & CPU: `Linux 7.4.0-6-cachyos x86_64 GNU/Linux`, AMD Ryzen 9 7940HS (Zen 4, AVX-512 incl. `avx512_vbmi2`, `gfni`, `vaes`, `avx512_vnni`, `avx512_bitalg`, `avx512_vpopcntdq`; functional host only, never timed).
- Host static libc/libgcc toolchain observed in binary `.comment`: `GCC: (GNU) 16.2.1 20261122`.

## Exact Frozen Build Commands (Verbatim From Session Log, Paths Sanitized)

Executed from `<BUSTER_ROOT>` at unmodified commit `f52284f6477a5f5e152c898d10e7bf29f80410f1`, wrapped under physical-core queue `cores -n 3`:

```sh
# Resolved flags (exact values from `BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`
# and `src/buster/app/drivers.flags` at f52284f6477a5f5e152c898d10e7bf29f80410f1):
#
# zen5 host flags:
#   -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2
#   -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5
#
# buster-cc compile:
#   -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror
#   -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8
#   -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement
#   -mllvm -inline-threshold=100 -fno-pie -gline-tables-only -fdebug-info-for-profiling
#   -mllvm -enable-npm-pgo-inline-deferral=false -mllvm -enable-fs-discriminator
#   -mllvm -profile-isfs -mllvm -disable-ra-fsprofile-loader
#   -mllvm -fs-profile-file=src/buster/app/cc.layout -DBUSTER_WF_ORDERED=1
#   -ffunction-sections -fdata-sections
#
# buster-cc link:
#   -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info
#   -Wl,-e,wf_cc_start -Wl,--strip-debug -fuse-ld=lld
#   -Wl,--symbol-ordering-file=src/buster/app/cc.order -Wl,--no-warn-symbol-ordering
#   -Wl,-T,src/buster/app/cc.ld -Wl,-z,norelro -Wl,-z,separate-loadable-segments
#   -Wl,-z,max-page-size=65536 -Wl,--image-base=0x400000
#
# buster-opt compile:
#   -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -fno-pie
#
# buster-opt link:
#   -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info
#   -Wl,-e,wf_cc_start

export PATH="<TOOLCHAIN>/bin:$PATH"
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
read -r -a cc_compile < <(sed -n 's/^buster-cc compile //p' src/buster/app/drivers.flags)
read -r -a cc_link < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags)
read -r -a opt_compile < <(sed -n 's/^buster-opt compile //p' src/buster/app/drivers.flags)
read -r -a opt_link < <(sed -n 's/^buster-opt link //p' src/buster/app/drivers.flags)

clang "${zen5[@]}" "${cc_compile[@]}" -Isrc -c src/buster/app/cc.c -o <WORK>/bin/buster-cc.o
clang <WORK>/bin/buster-cc.o -o <WORK>/bin/buster-cc "${cc_link[@]}"

clang "${zen5[@]}" "${opt_compile[@]}" -Isrc -c src/buster/app/opt.c -o <WORK>/bin/buster-opt.o
clang <WORK>/bin/buster-opt.o -o <WORK>/bin/buster-opt "${opt_link[@]}"

clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o <WORK>/bin/wf_bench -lm
```

## Built Binary Identity (SHA-256 & Mode Probe)

| Artifact | Size (bytes) | SHA-256 | Notes |
| --- | ---: | --- | --- |
| `<WORK>/bin/buster-cc` | 3,414,112 | `ca27ba35f9dd40c396203e99af89af0f25d84b2d169336d369b39eaae55812a2` | Unpadded (no `wf_text_pad` symbol); linked with LLD 23.1.4 (`-fuse-ld=lld`, `-Wl,--strip-debug`) |
| `<WORK>/bin/buster-cc.o` | 7,114,504 | `ce41a6b0b216a8da14e36309e3bead4182eafeb66cd29e67220fcac8974941ce` | Compiled with `-gline-tables-only` for sample profile block placement |
| `<WORK>/bin/buster-opt` | 4,747,040 | `ca9317d3a937aa6d95ce2ee1facc541dd98268a790bbd89a9279334c71c6b8c5` | Unpadded (no `wf_text_pad` symbol); linked with host default linker per `drivers.flags` |
| `<WORK>/bin/buster-opt.o` | 4,617,632 | `6f8546c08b47ebd93d0171e927b2388e8748fde0bf9f733a38e5cfaaea10f27b` | Contains `wf_eval_expr`, `wf_eval_expr_base`, `wf_sink_walk_expr`, `wf_sink_walk_body` |
| `<WORK>/bin/wf_bench` | 607,328 | `174b9379312800bc0e9eb108a789a111a81bb9955f56cc96a30772477b2e4cbe` | Built for `--corpora check` input verification only |

Mode probe verification on these exact binaries (`baseline/mode-probe.log`):
- `mode_probe.c` (`6734fb0cd3708644d1ff3e56a79efd50635292ab88d6d7167a4ed63d11eab975`)
- `buster-cc -O0`, `buster-cc -O2`, and `buster-opt -O0` all emit byte-identical `1392 B` objects (`277837d10e0a9f8874dc868f86fed5290e4afd26d34bda9fe31b939f0dbf7118`) defining `wf_opt_no`.
- `buster-opt -O2` and `buster-opt -O2 --opt-list` emit byte-identical `1384 B` objects (`44d349ea363cda1eaabb56d5a5450e1f2e322e632600946db12c0d241dbd2588`) defining `wf_opt_yes`; `--opt-list` prints `wf_opt_fn: 0 wf_opt_yes optimized`.

## Why Unpadded Stage 0 Binary Hashes May Differ From `wf_bench --sweep` Pad-0 (`p0`) Binaries

Even at identical source commit `f52284f6477a5f5e152c898d10e7bf29f80410f1` and pinned Clang 23.1.4, an unpadded build (`clang ... cc.c`) and a `wf_bench --sweep build` pad-0 (`p0`) build (`src/buster/tools/dev/bench_sweep.c:1104-1108`) are **not** expected to have identical SHA-256:

1. **Extra linked `pad.o` object and `wf_text_pad` symbol:** `wf_bench --sweep build` always compiles `src/buster/tools/dev/pad.c` with `-DWF_PAD_BYTES=0` into `buster-cc-pad.o` and links it **first** (`clang buster-cc-pad.o buster-cc.o -o buster-cc ...`). That adds the global symbol `wf_text_pad` (listed first in `src/buster/app/cc.order:1`) plus an extra input object's sections/symtab entries. Verified via `llvm-nm`: `wf_text_pad` is absent from our unpadded `<WORK>/bin/buster-cc` and `<WORK>/bin/buster-opt`.
2. **Command-line `-DBUSTER_WF_HOT_PAD_BYTES=0` and working-directory/object paths:** `wf_bench --sweep build` exports `git archive` into a fresh `src-base/`/`src-head/` tree, compiles with `-DBUSTER_WF_HOT_PAD_BYTES=0` and `-o ../base/p0/buster-cc.o` (affecting debug compilation directory in `.o` before `--strip-debug` and `STT_FILE` / object path metadata in `.symtab`/`.strtab`).
3. **Host static libc/libgcc and default linker (especially `buster-opt`):** `buster-cc` passes `-fuse-ld=lld`, whereas `buster-opt` in `drivers.flags` uses the host default linker; static linking embeds the build host's `libc.a`/`libgcc.a` (`GCC: (GNU) 16.2.1 20261122` on this host, visible in `readelf -p .comment`), which differs across hosts (e.g. build host vs `benchpress`).

## Verified Inputs & Selection

### Corpus & Git Pin Verification

- `fetch-pinned corpus --verify <INPUTS>/corpus`: **PASS**
- `wf_bench --corpora check` (all 8 pinned corpora): **PASS**
  - `sqlite3`: `14a3058d7a4e2831`
  - `shell`: `3c93cce10b411fd2`
  - `lua33`: `ae759aa057977678`
  - `musl1336`: `704cedacf9b758d1`
  - `ctest220`: `0b1828ccf6750458`
  - `raddbg`: `d2f96b15e8485a8f`
  - `radbin`: `a214c91250be11b5`
  - `lnk`: `cbbd8ebb0ad9d42b`

### Input Trees (Clean, `dirty=0` for all Git Checkouts)

| Input Tree | Pin / Revision | File Count (excl. `.git`) | Deterministic Tree SHA-256 |
| --- | --- | ---: | --- |
| `<INPUTS>/corpus` | `fetch-pinned` verified tarball (`CI-INPUTS.txt` `e86fd304...`, `MANIFESTS.sha256` `391e729a...`) | 12,848 | `467819655ce9ea4b13eb07a728f3de93830e5106a7fe359b74e2ca2f96040069` |
| `<INPUTS>/c-testsuite` | git `5c7275656d751de0e68b2d340a95b5681858ed07` | 910 | `19e6e89f1cde52dc79bacf88f41822ae7b5c230f3fd7e2152154c99b121e5428` |
| `<INPUTS>/lua` | Lua 5.4.8 tarball | 75 | `32872debb4380501a1e7e9890ad64d76d3b52bd4b949b97b64506b9b6e333f30` |
| `<INPUTS>/zlib` | git `51b7f2abdade71cd9bb0e7a373ef2610ec6f9daf` | 257 | `59ffb737564bc3e4dc29915cfe9ce1ecfdbdf2258e59893214707502dd6a2a79` |
| `<INPUTS>/libpng` | git `cd952f49f95bb27154ae77dbb103032d95f6e580` | 614 | `97dd44f1406f383410cd7d1e41111bfa265763815fc5d4395df741d0bf11a3b1` |
| `<INPUTS>/pcre2` | git `0553d50c83f3862d5100518110f83ff7f7fe3e49` | 786 | `a6eae83d74a67eb870208f328dbcc139dfed25b13a1956f607ceaf34d41a581f` |
| `<INPUTS>/raddebugger` | git `5b0d5f67a46af5fffa52322e95a116dabf393103` | 629 | `8f132d469d2cf2034f8a3f219ad59224de884fce4dc43f0dfed5b4a718ec52ee` |

Generated / copied prebuilt headers & chartables in `<WORK>/compare_o0/prep/`:
- `libpng/pnglibconf.h` (`8,090 B`): `4172045bef3f4032089a697f18758e24e02a3873851108409f00dadf6deb2530`
- `pcre2/config.h` (`19,546 B`): `e142e8ec258e859cb071a0c53b87ba3f795ace578f87b1f8e29d552799b939dd`
- `pcre2/pcre2.h` (`72,443 B`): `f8c5187bc3abd8e0478bf29e812355b3e3b2c6bfdaa4d7c4c044ac7ddac8636f`
- `pcre2/pcre2_chartables.c` (`7,745 B`): `7a17600b28abec3f04daba6bf6293684696a69dcd7301ccc944b0f54b838124c`

### Plain `-O0` Comparison Command (Verbatim From Session Log, Paths Sanitized)

```sh
python3 <WORK>/compare_o0.py \
  --repo <BUSTER_ROOT> \
  --inputs <INPUTS> \
  --cc <WORK>/bin/buster-cc \
  --opt <WORK>/bin/buster-opt \
  --out <WORK>/compare_o0 \
  --jobs 4 \
  2>&1 | tee <WORK>/compare_o0.log
```

**Script-version provenance:**
- The initial full `424 × 2` corpus run (`baseline/compare-o0-run1.log`) ran the first version of `compare_o0.py`, in which `I1b_stale_wrong_valid_elf_despite_exit0` still used `c-testsuite/00002.c` and failed (`10/11` controls). That first-run log is preserved unmodified (path-sanitized) in `baseline/compare-o0-run1.log`.
- `I1b` was then edited in place from `c-testsuite/00002.c` to `c-testsuite/00003.c`, producing the `11/11` controls-only run preserved in `baseline/controls-run2-11of11.log`. The archived `baseline/scripts/compare_o0_pre_hardening.py` corresponds to this later `11/11` (`00003.c`) version, captured immediately before post-review hardening.
- The saved `results_no_w.tsv`, `results_with_w.tsv`, and raw `.o` files under `<WORK>/compare_o0/` from the initial run were never overwritten; they were re-verified read-only via the hardened `baseline/scripts/compare_o0.py --reaggregate` (exiting `1` `UNIT_MISMATCH` with `17/17` controls passing, logged in `baseline/reaggregate-saved.log`).

## Reconstructed Equivalent Reproduction Steps (Saved Tables & Existing Local ELF Outputs)

The commands below are **reconstructed equivalent recipes** (path placeholders substituted for local directories) to re-run the saved-table check and the ELF64 verification against existing saved outputs without rebuilding or re-running the 424-unit compiler sweep.

### 1. Re-verify Saved Plain `-O0` Tables (`--reaggregate`)

Set `<INPUTS>` to the verified wavefront inputs directory (containing `c-testsuite/`, `corpus/`, `lua/`, `zlib/`, `libpng/`, `pcre2/`, `raddebugger/`) and `<WORK>` to the existing local evidence directory holding `<WORK>/compare_o0/results_{no_w,with_w}.tsv` and the frozen `<WORK>/bin/{buster-cc,buster-opt}` binaries. Always pass a **separate** `--out` directory (e.g. `<WORK>/reaggregate_out`, **not** `<WORK>/compare_o0`) so saved corpus tables and raw objects are never modified:

```sh
# Reconstructed equivalent command (reads saved results_no_w.tsv & results_with_w.tsv read-only;
# runs the 17/17 comparator self-controls against the frozen drivers in a separate --out directory):
python3 baseline/scripts/compare_o0.py \
  --reaggregate <WORK>/compare_o0 \
  --out <WORK>/reaggregate_out \
  --inputs <INPUTS> \
  --cc <WORK>/bin/buster-cc \
  --opt <WORK>/bin/buster-opt
# Expected exit status: 1 (UNIT_MISMATCH: controls_ok=True, harness_errors=0,
# 86 unit-mode mismatches = 43 no_w + 43 with_w across 848 saved rows)
```

Notes:
- `--reaggregate <DIR>` reads `<DIR>/results_no_w.tsv` and `<DIR>/results_with_w.tsv` without re-compiling any of the 424 corpus units.
- The 17 self-controls (`V1`–`V3`, `I1a`–`I12`) **still require** the frozen `--cc` and `--opt` driver binaries and `--inputs` (`c-testsuite/00001.c`, `00003.c`).
- Passing `--skip-controls` performs a strictly table-only aggregation check without invoking either driver binary (the script's `argparse` interface still requires `--inputs`, `--cc`, `--opt`, and `--out` to be supplied on the command line, though none are executed when `--skip-controls` is set).

### 2. Re-verify All 43 Mismatched ELF64 Objects & Relocation Descriptors

Uses the existing raw local compiler outputs under `<WORK>/compare_o0/raw/{no_w,with_w}/<id>/{cc,opt}.o` and saved `<WORK>/compare_o0/results_{no_w,with_w}.tsv` (no compiler rebuild or re-run; no saved `.o` file is modified):

```sh
# Reconstructed equivalent command (synthetic ELF64 validator self-tests only; touches no saved .o):
python3 baseline/scripts/analyze_43_elfs.py --self-test
# Expected: 7/7 PASS, exit 0 (matches baseline/elf-analyzer-selftest.log)

# Reconstructed equivalent command (runs synthetic self-tests, verifies SHA-256 of every saved
# no_w and with_w cc.o/opt.o pair against both saved TSVs, compares every ELF64 section, and
# validates full resolved symbol descriptors across all 35,602 .rela.text entries):
python3 baseline/scripts/analyze_43_elfs.py \
  --work <WORK> \
  --skip-rep-diffs
# Writes <WORK>/elf_43_summary.txt, <WORK>/elf_43_per_unit.tsv, and <WORK>/elf_43_sections.tsv.
# Omit --skip-rep-diffs to also regenerate <WORK>/shell_rodata_plus20_proof.txt and <WORK>/elf_representative_diffs.txt.
# Expected exit status: 0 (43/43 .text byte-identical, 0 error entries across 35,602 .rela.text entries;
# the 43 actual plain -O0 object mismatches remain unresolved with no waiver).
```
