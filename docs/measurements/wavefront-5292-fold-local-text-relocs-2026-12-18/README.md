# Wavefront `#5292` (`wf_fold_local_text_relocs`) — Stacked `#5394 + #5292` 9700X Verification & 3-Placement Paired A/B (2026-12-18)

Implementation verification record for [buster14a/buster#5292](https://github.com/buster14a/buster/issues/5292) (Part of [#4961](https://github.com/buster14a/buster/issues/4961), PR [#5408](https://github.com/buster14a/buster/pull/5408)), implementing Step 1 of the locked post-census plan (`buster-performance@934b015ba`, `wavefront-5253-5255-5292-link-jit-census-2026-12-17`) stacked on top of merged Wave 1 (`#5304` + `#5394`):

- Adds `__attribute__((noinline)) static void wf_fold_local_text_relocs(WfEngine* eng)` in `src/buster/compiler/c_wavefront_encode.c`, invoked once from `wf_build_elf` after alias materialization and before ELF section layout (`wf_flush_and_patch_tile` is untouched; census `934b015ba` proved tile-hot scalar folding is 2.7×–4.1× slower on Zen 5).
- Folds ONLY direct PC-relative `.text -> .text` relocations (`R_X86_64_PLT32` / `R_X86_64_PC32`) targeting `STB_LOCAL` symbols defined in `.text` (`shndx == BUSTER_WF_SH_TEXT`) whose exact 64-bit signed displacement fits `int32_t`, compacting surviving 16 B `WfObjReloc` entries in order via AVX-512 register `vpcompressq`.
- Fast-path skips units with zero relocations, zero local symbols, or zero `STB_LOCAL` `.text` symbols, skips untouched prefixes and zero-survivor chunks, and disables Clang auto-vectorization and unrolling on the short scalar patch loop (`#pragma clang loop vectorize(disable) interleave(disable) unroll(disable)`) so Clang emits a 6-instruction scalar loop instead of 88-uop `vpscatterqd` or an 8×-unroll `n_fold >= 8` branch.
- Preserves all `STB_GLOBAL`, `STB_WEAK`, weak aliases, `SHN_UNDEF`, cross-section (`.rodata`/`.data`/`.bss`), section-symbol (`0x80000000|shndx`), non-`PC32`/`PLT32`, and `.rela.data` relocations.

## Provenance & Hygiene

- **Base (`origin/main`, post-`#5394`):** `f025b7263be185d4dfd6ea104876fb6ba065c216`
- **Head (`wf-5292-fold-local-text-relocs`):** `1a8885ed1e8af96d0ec892c770173c1fda762d6a`
- **Host:** `benchpress` (AMD Ryzen 7 9700X, kernel `6.18.50-2-lts`, CPU 2 pinned, `cpu10/online=0`, `governor=performance`), Clang `23.1.4` (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror`), every command serialized under per-command `exclusive.sh` (`0` busy/settle warnings).
- **`wf_bench --self-test`:** `7/7` JSON reader checks + `2/2` `--pair` state checks PASS (`raw/out/wf_bench_selftest.txt`).
- **PMC hygiene:** `40/40` `perf stat -j -r 9` events across `10` `buster-ld` captures (`<= 4` events: `cycles:u,cycles:k,instructions:u,branches:u`) at **`100.00%` running share** (`event-runtime > 0`), and `10/10` `--perf-stages 5` captures at **`100.00%` running share** (`min_running=100.00%`).
- **Binary SHA-256 manifest:** `raw/out/bin_sha256.txt`; symbol placements across `WF_PAD_BYTES={0,1040,2096}` in `raw/out/nm/`.

## Correctness, Gates, Relocation Census & Parity

- **All `9/9` `wf_gates` PASS** (`raw/out/gates/`): `build` (30.09s), `self` (6.85s, including `static_linkage` + `fold_reloc` + `readelf -Wr` + tile `16..80`), `tile` (0.19s), `ctest` (220/220, 0.34s), `sqlite` (1.30s), `lua` (0.47s), `musl` (1,336/1,336, 0.10s), `rad` (5/5 + 8/8, 6.20s), `san` (ASan+UBSan + `BUSTER_WF_CHECK_LABELS=1` across 18 value fixtures + corpora, 0.51s).
- **Linked-executable `PT_LOAD` & `.text` byte-identity (`wf_elf_load_cmp`):** **`238/238` PASS (`PT_LOAD_EQ=YES TEXT_EQ=YES diff_bytes=0`)** across `buster-ld`, `ld.bfd`, and `lld` (`sqlite3_shell`, `lua33`, `radbin`, `lnk`, `raddbg`, `musl_run`, `c-testsuite` 220; `raw/out/parity/elf_load_cmp.tsv`).
- **Runtime parity:** **`15/15` byte-equal** vs `base` linked with `ld.bfd` (`sqlite3_shell` 3 SQL workloads, `lua33` 6 scripts, `musl_run`, `radbin --rdi`/`--breakpad`, `lnk /BREPRO` `windows.exe` + `windows.rdi`, `raddbg --bin --rdi`) + **`220/220` `c-testsuite`** PASS (`raw/out/parity/runtime_parity.tsv`).
- **`fold_reloc` `readelf -Wr` receipt:** `raw/out/parity/fold_reloc_readelf.txt` (`58 -> 29` `.rela.text` entries, `2/2` `.rela.data` retained).

### Stacked `#5394 + #5292` Relocation Census (`1,594` Objects Across 8 Corpora)

Every corpus folds **`100.00%`** of foldable `.rela.text` entries (`0` remaining on `head`), with `0` non-foldable or `.rela.data` entries touched (`raw/out/parity/reloc_census.tsv`):

| Corpus | Objs | `.rela.text` base -> head | Folded | Cut | `.o` bytes saved | `surv_glob_text` | Emptied objs |
|---|---:|---:|---:|---:|---:|---:|---:|
| **`lnk`** | 1 | `14,665 -> 2,892` | `11,773` | **`-80.28%`** | `-282.6 KB` (`-12.59%`) | `29` | 0 |
| **`sqlite3`** | 1 | `15,090 -> 3,983` | `11,107` | **`-73.61%`** | `-266.6 KB` (`-12.58%`) | `1,267` | 0 |
| **`radbin`** | 1 | `9,685 -> 2,895` | `6,790` | **`-70.11%`** | `-163.0 KB` (`-11.49%`) | `3` | 0 |
| **`raddbg`** | 1 | `66,937 -> 34,625` | `32,312` | **`-48.27%`** | `-775.5 KB` (`-8.31%`) | `81` | 0 |
| `lua33` | 33 | `5,238 -> 3,720` | `1,518` | `-28.98%` | `-36.4 KB` (`-5.37%`) | `314` | 0 |
| `shell` | 1 | `7,555 -> 5,414` | `2,141` | `-28.34%` | `-51.4 KB` (`-6.92%`) | `86` | 0 |
| `musl1336` | 1,336 | `9,376 -> 7,089` | `2,287` | `-24.39%` | `-54.9 KB` (`-1.56%`) | `160` | **57** |
| `ctest220` | 220 | `2,299 -> 2,120` | `179` | `-7.79%` | `-4.3 KB` (`-0.97%`) | `355` | 0 |

## 3-Placement Paired Cold Compile-Only A/B (`wf_bench --cpu 2 --reps 19 --repeat 2 --pair`)

Placements: `WF_PAD_BYTES={0, 1040, 2096}` (`summary/ab_compile_3place.tsv`). At `p0` and `p2096`, `wf_lower_function` and `wf_encode_flush` land on identical 4 KiB pages in `base` and `head`; at `p1040`, the `0x7b4`-byte `wf_fold_local_text_relocs` shifts those two symbols across a 4 KiB boundary in `head` only (`raw/out/nm/`).

| Corpus | `p0` ratio | `p1040` ratio | `p2096` ratio | `med3` base (ms) | `med3` head (ms) | `med3` delta (after itself) | `med3` ratio (after other) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `1.0001` | `1.0240` | `0.9982` | `8.348` | `8.348` | **`+0.01%`** | `1.0011` |
| `musl1336` | `0.9977` | `1.0003` | `1.0126` | `25.423` | `25.496` | **`+0.03%`** | `1.0151` |
| `lua33` | `0.9971` | `1.0018` | `1.0009` | `7.828` | `7.823` | **`+0.09%`** | `1.0073` |
| `shell` | `1.0012` | `1.0178` | `0.9993` | `3.160` | `3.164` | **`+0.12%`** | `1.0013` |
| `radbin` | `1.0024` | `1.0082` | `1.0005` | `8.962` | `8.992` | **`+0.24%`** | `0.9995` |
| `lnk` | `1.0045` | `1.0099` | `1.0003` | `11.520` | `11.572` | **`+0.45%`** | `0.9996` |
| `raddbg` | `1.0076` | `1.0141` | `1.0054` | `33.999` | `34.258` | `+0.76%` | **`0.9981`** |

## Hardware-Counter `--perf-stages 5` (`ELF_WRITE`, `100.00%` Running Share)

Exact per-stage cost (`summary/perf_stages_elf_write.tsv`): `ELF_WRITE` adds only **`+0.10%` to `+0.37%`** of total compile cycles while retiring fewer instructions on `sqlite3`, `radbin`, and `lnk`.

| Corpus | `ELF_WRITE` cyc base -> head (M) | `Δ` cyc (M) | `%` of total compile cyc | `ELF_WRITE` insns base -> head (M) | `Δ` insns (K) | `ELF_WRITE` bmiss base -> head (K) |
|---|---:|---:|---:|---:|---:|---:|
| `sqlite3` | `0.212 -> 0.292` | `+0.080` | `+0.188%` | `0.650 -> 0.618` | **`-32.0`** | `2.69 -> 3.43` |
| `shell` | `0.142 -> 0.195` | `+0.053` | `+0.368%` | `0.254 -> 0.286` | `+32.0` | `2.82 -> 3.11` |
| `radbin` | `0.106 -> 0.146` | `+0.040` | `+0.097%` | `0.333 -> 0.312` | **`-21.0`** | `1.28 -> 1.44` |
| `lnk` | `0.194 -> 0.248` | `+0.054` | `+0.100%` | `0.544 -> 0.494` | **`-50.0`** | `2.59 -> 2.55` |
| `raddbg` | `1.278 -> 1.777` | `+0.499` | `+0.323%` | `1.964 -> 2.021` | `+57.0` | `6.77 -> 9.03` |

## `buster-ld` Link Paired Cold A/B, PMC (`100.00%` Running) & End-to-End (`compile + buster-ld`)

Every single workload (**5/5**) wins in `buster-ld` wall, `buster-ld` user cycles, and combined `compile (med3) + buster-ld` end-to-end wall (`summary/ab_link_and_e2e.tsv`; `buster-ld --time` internal time in `raw/out/ab/bld_time/`):

| Workload | `buster-ld` wall base -> head (ms) | `buster-ld` wall `Δ` | `buster-ld` `cycles:u` base -> head (M) | `cycles:u` `Δ` | `compile + buster-ld` base -> head (ms) | End-to-end `Δ` |
|---|---:|---:|---:|---:|---:|---:|
| **`raddbg`** | `2.945 -> 2.573` | **`-12.63%`** | `9.189 -> 7.248` | **`-21.12%`** | `36.944 -> 36.831` | **`-0.113 ms` (`-0.31%`)** |
| **`lnk`** | `0.888 -> 0.807` | **`-9.12%`** | `2.959 -> 2.427` | **`-17.98%`** | `12.408 -> 12.379` | **`-0.029 ms` (`-0.23%`)** |
| **`sqlite3_shell`** | `1.211 -> 1.125` | **`-7.16%`** | `3.805 -> 3.266` | **`-14.15%`** | `12.719 -> 12.637` | **`-0.082 ms` (`-0.64%`)** |
| **`radbin`** | `0.888 -> 0.850` | **`-4.32%`** | `2.311 -> 2.029` | **`-12.17%`** | `9.850 -> 9.842` | **`-0.008 ms` (`-0.08%`)** |
| **`lua33`** | `0.983 -> 0.974` | **`-0.99%`** | `2.762 -> 2.632` | **`-4.72%`** | `8.811 -> 8.797` | **`-0.014 ms` (`-0.16%`)** |

### External Linkers (`clang -no-pie` `ld.bfd` and `lld`, `summary/ab_ext_linkers.tsv`)

| Linker | Workload | Base (ms) | Head (ms) | Ratio | Delta |
|---|---|---:|---:|---:|---:|
| `ld.bfd` | `raddbg` | `22.660` | `18.688` | `0.8247` | **`-17.53%` (`-3.972 ms`)** |
| `ld.bfd` | `sqlite3_shell` | `13.811` | `12.090` | `0.8753` | **`-12.47%` (`-1.721 ms`)** |
| `lld` | `raddbg` | `9.352` | `8.816` | `0.9427` | **`-5.73%` (`-0.536 ms`)** |
| `lld` | `sqlite3_shell` | `6.644` | `6.385` | `0.9611` | **`-3.89%` (`-0.259 ms`)** |

## Directory Contents

- `summary/`: `ab_compile_3place.tsv`, `perf_stages_elf_write.tsv`, `ab_link_and_e2e.tsv`, `ab_ext_linkers.tsv`.
- `scripts/`: `run_final_5292.sh`, `summarize_5292.py`.
- `raw/out/gates/`: all 9 `wf_gates` logs.
- `raw/out/parity/`: `reloc_census.tsv`, `elf_load_cmp.tsv` (`238/238`), `runtime_parity.tsv` (`15/15` + `220/220`), `fold_reloc_readelf.txt`.
- `raw/out/ab/`: raw `wf_bench` `.txt` + `.raw` traces (`pair_compile/`, `pair_link/`), `--perf-stages 5` (`stages/`), `perf stat -j` JSONs (`pmc/`), `buster-ld --time` (`bld_time/`).
- `raw/out/nm/`: symbol addresses across all 3 placements for `base` and `head`.
- `raw/out/{host_env.txt,bin_sha256.txt,wf_bench_selftest.txt}`: host environment, binary hashes, harness self-test.
- `raw/locks/`: per-command `exclusive.sh` host load/process snapshots, command scripts, and stderr logs.
- `SHA256SUMS`: SHA-256 manifest of every file in this record.

---
Agent session: ec602902-03d1-4bfc-bf3c-c43d7d1f1558 (Google Antigravity conversation ID; no share URL is exposed)
Model: Google Antigravity (exact model identifier not exposed to the session)
