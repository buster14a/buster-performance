# Wavefront `#5284` Pre-Build Census: `--src-pack` (`sdk.wfp`) vs Stock & `#5247` (Ryzen 7 9700X)

Measurement-only pre-build VFS ceiling census for [buster14a/buster#5284](https://github.com/buster14a/buster/issues/5284) (single-blob 64 B-aligned, 256 B-zero-padded source/SDK pack `--src-pack sdk.wfp`), explicitly comparing its measured ceiling on `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned) against stock `buster-wf-cc` and [buster14a/buster#5247](https://github.com/buster14a/buster/issues/5247) (zero-relaxation POSIX syscall cuts).

## Verdict: **NO-GO — defer behind `#5247`**

**Decision Gate:** GO iff `--src-pack` saves `>= 1.5 ms` (`>= 5%`) on cold `raddbg` OR `>= 2.5 ms` (`>= 10%`) on cold `musl 1,336` ABOVE what `#5247` can already achieve with standard loose files.

| Corpus | Cold stock (`local_tmpfs`, wall / total cycles) | Gate target | Pack scope (above `#5247`) | Paired `wf_bench` saving (`ms` / `%` stock) | CPU-2 teardown `perf -C 2` saving (`ms` / `M` cyc / `%` stock) | Task `perf stat` saving (`M` cyc / `%` stock) | Gate result |
| --- | ---: | ---: | --- | ---: | ---: | ---: | --- |
| **`raddbg_main.c`** | `34.556 ms` / `186.68 M` | `>= 1.5 ms` & `>= 5%` (`1.73 ms` / `9.33 M`) | **SDK only** (`402` hdrs, `6.31 MB`, `MAP_PRIVATE`) | `0.843 ms` (`2.44%`) | `0.727 ms` / `4.01 M` (`2.15%`) | `3.92 M` (`2.10%`) | **FAIL** |
| **`raddbg_main.c`** | `34.556 ms` / `186.68 M` | `>= 1.5 ms` & `>= 5%` | All `#include`s incl. mutable `src/` (`759` files, `32.61 MB`, `MAP_PRIVATE`) | `1.402 ms` (`4.06%`) | `1.511 ms` / `8.34 M` (`4.46%`) | `7.56 M` (`4.05%`) | **FAIL (`< 5%`)** |
| **`raddbg_main.c`** | `34.556 ms` / `186.68 M` | `>= 1.5 ms` & `>= 5%` | Full tree incl. `raddbg_main.c` (`760` files, `32.65 MB`, `MAP_PRIVATE`) | `1.460 ms` (`4.23%`) | `1.549 ms` / `8.54 M` (`4.58%`) | `7.90 M` (`4.23%`) | **FAIL (`< 5%`)** |
| **`raddbg_main.c`** | `34.556 ms` / `186.68 M` | `>= 1.5 ms` & `>= 5%` | Full tree exact-fit `MAP_POPULATE` (`760` files, `32.65 MB`) | `1.716 ms` (`4.97%`) | `1.606 ms` / `8.86 M` (`4.75%`) | `8.34 M` (`4.47%`) | **FAIL (`< 5%`)** |
| **`musl 1,336`** | `25.482 ms` / `139.52 M` | `>= 2.5 ms` & `>= 10%` (`2.55 ms` / `13.95 M`) | **SDK only** (`/usr/include` + `clang/23/include`) | `0.000 ms` (`0.00%`) | `0.000 ms` / `0.00 M` (`0.00%`) | `0.00 M` (`0.00%`) | **FAIL (0 SDK files)** |
| **`musl 1,336`** | `25.482 ms` / `139.52 M` | `>= 2.5 ms` & `>= 10%` | All musl headers (`244` hdrs, `1.06 MB`, `.c` TUs loose) | `0.294 ms` (`1.15%`) | `0.186 ms` / `1.57 M` (`1.13%`) | `1.71 M` (`1.23%`) | **FAIL (`~9x` short)** |
| **`musl 1,336`** | `25.482 ms` / `139.52 M` | `>= 2.5 ms` & `>= 10%` | Full corpus incl. all `1,336` `.c` TUs (`1,579` files, `3.10 MB`, `MAP_PRIVATE`) | `1.058 ms` (`4.15%`) | `1.021 ms` / `6.15 M` (`4.40%`) | `6.19 M` (`4.44%`) | **FAIL (`>2.3x` short)** |
| `radbin_main.c` | `9.626 ms` / `52.61 M` | non-gate | SDK only (`343` hdrs) / All inputs (`507` files) | `0.364 ms` (`3.78%`) / `0.600 ms` (`6.23%`) | — | `1.87 M` (`3.56%`) / `3.22 M` (`6.13%`) | non-gate |
| `lnk.c` | `12.395 ms` / `66.67 M` | non-gate | SDK only (`343` hdrs) / All inputs (`548` files) | `0.384 ms` (`3.10%`) / `0.636 ms` (`5.13%`) | — | `1.98 M` (`2.96%`) / `3.43 M` (`5.14%`) | non-gate |
| `Lua 33` | `7.787 ms` / `43.46 M` | non-gate | SDK only (`136` hdrs) / All hdrs (`162`) / All inputs (`195`) | `0.100` / `0.136` / `0.173 ms` (`1.28%–2.22%`) | — | `0.58` / `0.79` / `1.02 M` (`1.34%–2.34%`) | non-gate |

### Why `--src-pack` misses both gates

1. **`musl 1,336` batch:** Out of `3,298` `openat` calls and `26.68 M` kernel cycles:
   - **`1,336` `.o` output writes** account for **`9.22 M` kernel cycles (`34.6%` of kernel, `2.06 ms`)** — confirmed directly by `buster-wf` (`28.05 M`) vs `buster-wf --no-write` (`18.83 M`). `--src-pack` touches none of these; `#5247` Part 2 targets them directly.
   - **Anonymous page faults & engine setup** account for **`4.21 M`+ kernel cycles (`15.8%`+)** — untouched by `--src-pack`.
   - **`1,336` `.c` TU inputs** account for `40.5%` of `openat` (`1,336`) and `43.8%` of `fstat` (`1,336`, of which `1,335` are `< 64 KiB` and eliminated by `#5247` Part 1).
   - **Headers** are **0** SDK files (`-nostdinc -ffreestanding`) and only **`244`** unique musl headers (`0.95 MB` total) plus **`134`** repeated header opens (100% eliminated by `#5247` Part 3). Above `#5247`, packing all 244 musl headers saves only **`0.19–0.29 ms` (`1.13%`)**; even unrealistically packing all 1,336 `.c` files saves only **`1.02–1.06 ms` (`4.40%`)**.
2. **`raddbg_main.c`:** Out of `24.85 M` kernel cycles (`34.56 ms` wall):
   - **`10.09 M` (`40.6%`)** is anonymous page zeroing (`clear_page_erms` `34.23%` alone — mostly token tiles, intern tables, AST/IR, and lazy-static bodies, not the `5.37 MB` of `read()` headers).
   - **`26.95 MB` (`83.4%`)** of `raddbg`'s `32.32 MB` input bytes (`47` files `>= 64 KiB`) are **already zero-copy `mmap(MAP_PRIVATE | MAP_FIXED)`'d** by stock `buster-wf-cc` (`c_wavefront_pp.c:10536`). Packing replaces `5.37 MB` of `read()` copies + `760` opens/fstats with `5.7 MB` of extra file-mapping PTE faults.
   - A realistic read-only **SDK pack** (`402` `/usr/include` + `clang/23/include` headers, `6.31 MB` minimal or `28.87 MB` shared C SDK) saves **`0.73–0.84 ms` (`2.15%–2.44%`)** above `#5247` — less than half the `1.5 ms / 5%` gate.
   - Packing all 357 mutable `raddebugger/src/*.c/*.h` project files into a `32.65 MB` blob still stays below `5%` (`4.46%–4.58%` with `MAP_PRIVATE`, `4.75%` with exact-fit `MAP_POPULATE`), while costing **`16.0 ms` to repack** on every source edit (almost half a full `raddbg` compile).
3. **`MAP_POPULATE` hazard confirmed on shared SDK packs:** On a realistic multi-corpus C SDK pack (`c_sdk.wfp`, `28.87 MB`, `1,221` headers; `full_sdk.wfp`, `63.54 MB`, `3,650` headers), `MAP_PRIVATE` (fault-around) matches the minimal pack within `9 µs` (`0.178 ms` vs `0.169 ms` on Lua; `1.948 ms` vs `1.942 ms` on `raddbg`), whereas `MAP_PRIVATE | MAP_POPULATE` makes Lua **`2.35×` (`0.634 ms`) to `4.37×` (`1.179 ms`) slower than loose files** and makes `raddbg` with `full_sdk.wfp` **`1.05×` slower than loose files (`3.047 ms` vs `2.904 ms`)**.

---

## Provenance & Measurement Hygiene

- **Host:** `benchpress`, AMD Ryzen 7 9700X (8C/16T), Linux `6.18.50-2-lts`, `scaling_governor=performance`, `boost=1`, THP `[always]` / defrag `[madvise]`, CPU 2 pinned (`taskset -c 2` outside `perf`), SMT sibling CPU 10 offline (`cpu10/online=0`).
- **Base commit (`buster14a/buster`):** `e994f0063e567c44ce8ab0da8df041ca8ed90134` (`origin/main`, zero production edits).
- **Toolchain:** CI Clang `23.1.4` (`~/.cache/buster/benchpress-clang/efdd1dbd...`), `perf 7.2.9-1`, `strace 7.2`.
- **Locking & caches:** Every build, `strace`, `perf stat`, `perf record`, and `wf_bench` command ran individually under `~/buster-fast-bench/exclusive.sh` (`201` holds logged in `raw/exclusive_holds.log`, **`0` other busy processes** observed). Never altered sysfs or dropped global caches.
- **100.00% `perf` running share:** Verified across all `54` `perf stat -j` JSON files (`216/216` event rows at `pcnt-running = 100.00`, `0` multiplexed rows) and all human `perf stat` files (3 HW events + 1 SW event).
- **Exact corpus invocations:** Official `tools/wavefront/wf_gates.c` flags at `e994f006` (`scripts/corp.sh`, `scripts/corp_modes.sh`).
- Full provenance and SHA-256 digests of binaries and `.wfp` packs: [provenance.txt](provenance.txt).

---

## 1. Stock `buster-wf-cc` VFS & Kernel Cost (All 5 Corpora)

### 1a. End-to-End `perf stat -r 15` Across Local-FS and Tmpfs Paths (`summary_stock_perf.tsv`)

Modes:
- `local_tmpfs`: standard `wf_bench` path — warm local btrfs inputs -> warm `/dev/shm` tmpfs `.o` overwrite.
- `tmpfs_tmpfs`: warm `/dev/shm` tmpfs inputs -> warm `/dev/shm` tmpfs `.o` overwrite (`-nostdinc` pointing to tmpfs copies so zero btrfs opens occur).
- `local_local`: warm local btrfs inputs -> warm local btrfs `.o` overwrite (slab `write()` path instead of tmpfs `MAP_SHARED`).
- `local_tmpfs_fresh1`: single run into an empty `/dev/shm` directory (fresh `.o` creation).
- `devnull` / `wf_write` vs `wf_nowrite`: output-write isolation ablations (`buster-wf --no-write` skips `.o` writes completely).

| Corpus | Mode | Wall (`ms`) | `cycles:u` (`M`) | `cycles:k` (`M`) | Total (`M`) | Kernel `%` | `ins:u` (`M`) | Minor faults |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `local_tmpfs` | `34.556 ±0.57%` | `161.833` | `24.849` | `186.683` | `13.31%` | `493.145` | `1,090` |
| `raddbg` | `tmpfs_tmpfs` | `34.579 ±0.16%` | `161.999` | `24.655` | `186.654` | `13.21%` | `493.089` | `1,090` |
| `raddbg` | `local_local` | `36.435 ±0.14%` | `161.118` | `35.968` | `197.085` | `18.25%` | `493.085` | `1,095` |
| `raddbg` | `local_tmpfs_fresh1` | `33.973` | `163.402` | `34.541` | `197.943` | `17.45%` | `493.150` | `1,091` |
| `radbin` | `local_tmpfs` | `9.626 ±1.78%` | `43.973` | `8.640` | `52.613` | `16.42%` | `130.685` | `290` |
| `radbin` | `tmpfs_tmpfs` | `9.716 ±1.76%` | `44.298` | `8.959` | `53.257` | `16.82%` | `130.661` | `291` |
| `radbin` | `local_local` | `10.019 ±2.25%` | `44.186` | `10.781` | `54.967` | `19.61%` | `130.684` | `291` |
| `lnk` | `local_tmpfs` | `12.395 ±0.31%` | `57.086` | `9.579` | `66.665` | `14.37%` | `157.085` | `299` |
| `lnk` | `tmpfs_tmpfs` | `12.480 ±0.35%` | `57.445` | `9.863` | `67.308` | `14.65%` | `157.050` | `299` |
| `lnk` | `local_local` | `12.847 ±1.21%` | `57.010` | `13.149` | `70.159` | `18.74%` | `157.084` | `302` |
| `lua` | `local_tmpfs` | `7.787 ±1.99%` | `39.338` | `4.118` | `43.456` | `9.48%` | `94.180` | `430` |
| `lua` | `tmpfs_tmpfs` | `7.733 ±1.98%` | `39.259` | `3.896` | `43.155` | `9.03%` | `94.181` | `430` |
| `lua` | `local_local` | `8.126 ±0.54%` | `39.538` | `4.670` | `44.208` | `10.56%` | `94.180` | `430` |
| `lua` | `wf_write` -> `wf_nowrite` | `8.302 -> 7.952` (`-0.350`) | `40.468 -> 40.237` | `4.629 -> 4.063` (`-0.566`) | `-0.795` | `10.26% -> 9.17%` | `94.827 -> 94.806` | `489` |
| `musl` | `local_tmpfs` | `25.482 ±0.10%` | `112.842` | `26.680` | `139.522` | `19.12%` | `302.320` | `652` |
| `musl` | `tmpfs_tmpfs` | `25.208 ±0.10%` | `112.397` | `25.568` | `137.965` | `18.53%` | `302.014` | `652` |
| `musl` | `local_local` | `26.645 ±0.50%` | `114.088` | `32.932` | `147.020` | `22.40%` | `302.320` | `652` |
| `musl` | `local_tmpfs_fresh1` | `28.245` | `117.501` | `37.311` | `154.812` | `24.10%` | `302.320` | `651` |
| `musl` | `wf_write` -> `wf_nowrite` | `26.360 -> 24.297` (`-2.063`) | `116.208 -> 114.128` | `28.052 -> 18.833` (`-9.220`) | `-11.299` | `19.45% -> 14.16%` | `305.058 -> 304.239` | `696` |

### 1b. Exact Syscall Classification (`strace -f -c` & `strace_census`, `summary_vfs_syscalls.tsv`)

Every `openat`, `fstat`, `read`, `mmap`, `getdents64`, `write`, and `close` call from `strace -f -y` sums identically to `strace -f -c`:

| Corpus | Unique `.c` TUs (`<64K`) | Unique SDK hdrs (`read` / `mmap` MB) | Unique proj hdrs (`read` / `mmap` MB) | Repeat hdr opens (`#5247` P3) | Failed probe opens | Dir opens (`getdents64`) | Output `.o` opens (`fstat`s) | Total `openat` (`strace -f -c`) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `1` (`1`) | `402` (`2.45` / `3.69 MB`) | `357` (`2.87` / `23.26 MB`) | `13` | `137` | `31` (`58`) | `1` (`1`) | `942` |
| `radbin` | `1` (`1`) | `343` (`1.94` / `2.10 MB`) | `163` (`1.61` / `1.37 MB`) | `3` | `111` | `18` (`32`) | `1` (`1`) | `640` |
| `lnk` | `1` (`0`) | `343` (`1.94` / `2.10 MB`) | `204` (`1.88` / `1.67 MB`) | `6` | `105` | `15` (`26`) | `1` (`1`) | `675` |
| `lua` | `33` (`33`) | `136` (`0.64` / `0 MB`) | `26` (`0.16` / `0 MB`) | `64` | `9` | `4` (`4`) | `33` (`33`) | `305` |
| `musl` | `1,336` (`1,335`) | **`0`** (`0` / `0 MB`) | `244` (`0.95` / `0 MB`) | `134` | `180` | `68` (`48`) | `1,336` (`1,336`) | `3,298` |

Key structural facts exposed by the exact census:
- In `raddbg`, **`26.95 MB` of `32.32 MB` (`83.4%`)** is already zero-copy `mmap(MAP_PRIVATE | MAP_FIXED)`'d by stock `buster-wf-cc`. Only `5.37 MB` goes through `read()`.
- In `musl`, `2,672` of `3,298` `openat` calls (`81.0%`) are `.c` TU inputs (`1,336`) and `.o` outputs (`1,336`). Only `244` unique headers (`0.95 MB`, all musl-internal, `0` SDK) + `134` repeats + `180` probes + `68` dir opens exist.
- On `benchpress` (`RLIMIT_NOFILE = 1024`), `wf_hdr_fd_done` defers closing up to `512` header fds until process exit in single-TU mode (`raddbg` closes `253` headers explicitly after fd 526; `radbin` and `lnk` close nearly none).

### 1c. Kernel Cycle Decomposition (`perf record -e cycles:k -c 50021`, `raw/perf_rec/kernel_buckets_v2.txt`)

Unthrottled (`capture = 1.06–1.11` vs `N × perf stat cycles:k`), scaled by each corpus's `perf stat cycles:k` (`M` cycles/run):

| Corpus & FS mode | `cycles:k` (`M`) | Anon zero/faults | File-mmap faults | `open`/path/`close` (in + out) | `fstat` (in + out) | `read` copy / shmem lookup | `getdents64` / readdir | `write` out | Syscall entry | Locks & other |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` (`local_tmpfs`) | `24.849` | **`10.094`** (`40.6%`) | `3.198` (`12.9%`) | `3.678` (`14.8%`) | `0.136` (`0.6%`) | `2.601` (`10.5%`) | `0.330` (`1.3%`) | `0.005` | `0.168` | `4.638` |
| `raddbg` (`tmpfs_tmpfs`) | `24.655` | **`9.975`** (`40.5%`) | `3.451` (`14.0%`) | `3.106` (`12.6%`) | `0.188` (`0.8%`) | `2.449` (`9.9%`) | `0.090` (`0.4%`) | `0.108` | `0.193` | `5.095` |
| `raddbg` (`local_local`) | `35.968` | `12.164` (`33.8%`) | `2.764` (`7.7%`) | `3.860` (`10.7%`) | `0.179` (`0.5%`) | `3.458` (`9.6%`) | `0.264` (`0.7%`) | `3.394` (`9.4%`) | `0.189` | `9.696` |
| `radbin` (`local_tmpfs`) | `8.640` | `2.718` (`31.5%`) | `0.665` (`7.7%`) | `1.300` (`15.0%`) | `0.063` (`0.7%`) | `1.372` (`15.9%`) | `0.233` (`2.7%`) | `0.005` | `0.125` | `2.161` |
| `lnk` (`local_tmpfs`) | `9.579` | `2.879` (`30.1%`) | `0.755` (`7.9%`) | `1.667` (`17.4%`) | `0.078` (`0.8%`) | `1.517` (`15.8%`) | `0.253` (`2.6%`) | `0.001` | `0.111` | `2.317` |
| `lua` (`local_tmpfs`) | `4.118` | `1.297` (`31.5%`) | `0.202` (`4.9%`) | `0.648` (`15.7%`) | `0.063` (`1.5%`) | `0.415` (`10.1%`) | `0.059` (`1.4%`) | `0.089` | `0.084` | `1.261` |
| `musl` (`local_tmpfs`) | `26.680` | `4.206` (`15.8%`) | `0.403` (`1.5%`) | `9.734` (`36.5%`)* | `1.115` (`4.2%`)* | `2.804` (`10.5%`)* | `0.344` (`1.3%`) | `1.167` (`4.4%`) | `0.786` | `6.119` |
| `musl` (`tmpfs_tmpfs`) | `25.568` | `4.253` (`16.6%`) | `0.483` (`1.9%`) | `8.594` (`33.6%`)* | `1.080` (`4.2%`)* | `2.406` (`9.4%`)* | `0.076` (`0.3%`) | `1.367` (`5.3%`) | `0.888` | `6.421` |

\*On `musl`, `40.5%` of `open/close`, `43.8%` of `fstat`, and `filemap_get_entry` (`3.30%`, `0.88 M` inside the `read/shmem` column) belong to the `1,336` `.o` output writes (`9.22 M` total kernel cycles confirmed directly by `musl_wf_write - musl_wf_nowrite`). Another `40.5%` of `open/close` and `43.8%` of `fstat` belong to the `1,336` `.c` TU inputs. Only `~2.5 M` kernel cycles (`~0.47 ms`) belong to headers/probes/dirs — of which `#5247` removes the `134` repeat opens.

---

## 2. Packed `.wfp` Floor Microbenchmark (`wfp_pack` + `wfp_bench`)

`tools/wfp_pack.c` concatenates every distinct input `.c`/`.h` file (64 B-aligned, 256 B zero-padded) into a flat `.wfp` blob with a power-of-2 open-addressed FNV-1a hash index (`relpath -> data_off, data_len, dev, ino`). `tools/wfp_bench.c` (static `-O3 -march=znver5`, pinned to CPU 2) executes each arm in **cold fresh processes** and touches every byte of every file with an identical AVX-512 64-byte load loop, verifying bit-exact 64-bit byte-sum checksums across all arms:

- `loose_naive`: textbook `N × (openat + fstat + read into anon pages + 256 B zero + close + touch)` (no `>= 64 KiB` mmap, no THP/`MADV_POPULATE_WRITE`, no deferred close).
- `loose_stock`: faithful stock `buster-wf-cc` input VFS (cached `dirfd`, full-path quoted `open`, `>= 64 KiB` `MAP_FIXED` mmap on RAD, THP + 64 KiB `MADV_POPULATE_WRITE`, deferred close up to `RLIMIT_NOFILE/2`, repeated opens, failed probes, `getdents64`).
- `loose_5247`: `#5247` loose-file POSIX cuts (`fstat`-free `< 64 KiB` `.c` reads, 0-syscall repeated relative/canonical includes, `dirfd` `openat` on quoted includes).
- `wfp_sdk_priv`: `loose_5247` for project `.c`/`.h` + `1× open + 1× mmap(MAP_PRIVATE)` `sdk.wfp` for SDK headers only.
- `wfp_hdr_priv`: `loose_5247` for `.c` TUs + `1× open + 1× mmap(MAP_PRIVATE)` `hdr.wfp` for all `#include`d files.
- `wfp_all_priv` / `wfp_all_pop`: `1× open + 1× mmap(MAP_PRIVATE [| MAP_POPULATE])` for ALL distinct `.c` + `.h` files.

### 2a. Cold Fresh-Process Floor Results (`summary_micro_floor.tsv`)

Paired wall medians (`wf_bench --pair`, 31 rounds, after-itself state), per-task `perf stat -r 25` (`100.00%` running share), and CPU-2-wide `perf stat -C 2` via `spawn_n 25` (including full `exit_mm` + deferred-fd teardown):

| Corpus | Arm | Paired `self` (`ms`, Q1–Q3) | Task `cycles:u` (`M`) | Task `cycles:k` (`M`) | Task total (`M`) | Minor faults | `C2` wall (`ms`) | `C2` total (`M`, `u+k`) |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `raddbg` | `noop` | — | `0.067` | `0.168` | `0.235` | `30` | `0.068` | `0.375` (`0.071+0.304`) |
| `raddbg` | `loose_naive` | — | `2.028` | `33.521` | `35.549` | `7,964` | — | — |
| `raddbg` | `loose_stock` | `3.167` (`3.142–3.201`) | `3.841` | `9.450` | `13.291` | `491` | `2.748` | `15.184` (`3.785+11.399`) |
| `raddbg` | `loose_5247` | `2.807` (`2.777–2.847`) | `3.858` | `9.326` | `13.185` | `491` | `2.742` | `15.155` (`3.846+11.309`) |
| `raddbg` | `wfp_sdk_priv` | `1.964` (`1.950–1.972`) | `3.643` | `5.625` | `9.267` | `513` | `2.015` | `11.144` (`3.640+7.504`) |
| `raddbg` | `wfp_hdr_priv` | `1.405` (`1.398–1.414`) | `3.533` | `2.096` | `5.629` | `530` | `1.231` | `6.820` (`3.467+3.353`) |
| `raddbg` | `wfp_all_priv` | `1.347` (`1.328–1.356`) | `3.382` | `1.899` | `5.281` | `530` | `1.194` | `6.610` (`3.364+3.246`) |
| `raddbg` | `wfp_all_pop` | `1.091` (`1.075–1.100`) | `2.464` | `2.376` | `4.840` | `31` | `1.136` | `6.296` (`2.509+3.788`) |
| `radbin` | `loose_naive` / `stock` / `5247` | `—` / `1.078` / `0.872` | `0.462` / `0.598` / `0.577` | `7.056` / `3.872` / `3.691` | `7.517` / `4.469` / `4.268` | `1,781` / `109` / `109` | — | — |
| `radbin` | `wfp_sdk` / `hdr` / `all_priv` | `0.508` / `0.309` / `0.272` | `0.560` / `0.553` / `0.524` | `1.835` / `0.637` / `0.520` | `2.395` / `1.190` / `1.044` | `130` / `143` / `143` | — | — |
| `lnk` | `loose_naive` / `stock` / `5247` | `—` / `1.189` / `0.934` | `0.492` / `0.636` / `0.626` | `7.802` / `4.183` / `3.960` | `8.293` / `4.820` / `4.586` | `1,925` / `116` / `116` | — | — |
| `lnk` | `wfp_sdk` / `hdr` / `all_priv` | `0.550` / `0.338` / `0.298` | `0.593` / `0.571` / `0.582` | `2.017` / `0.710` / `0.577` | `2.610` / `1.281` / `1.158` | `138` / `152` / `156` | — | — |
| `lua` | `loose_naive` / `stock` / `5247` | `—` / `0.311` / `0.270` | `0.181` / `0.193` / `0.184` | `1.568` / `1.458` / `1.247` | `1.749` / `1.651` / `1.431` | `239` / `36` / `35` | — | — |
| `lua` | `wfp_sdk` / `hdr` / `all_priv` | `0.170` / `0.134` / `0.097` | `0.174` / `0.171` / `0.180` | `0.674` / `0.470` / `0.235` | `0.848` / `0.641` / `0.414` | `44` / `46` / `56` | — | — |
| `musl` | `noop` | — | `0.066` | `0.178` | `0.244` | `30` | `0.073` | `0.403` (`0.072+0.331`) |
| `musl` | `loose_naive` | — | `0.888` | `6.534` | `7.422` | `282` | — | — |
| `musl` | `loose_stock` | `1.471` (`1.468–1.474`) | `1.004` | `7.113` | `8.117` | `34` | `1.530` | `8.380` (`1.006+7.374`) |
| `musl` | `loose_5247` | `1.250` (`1.247–1.255`) | `0.859` | `6.151` | `7.010` | `34` | `1.217` | `7.233` (`0.855+6.378`) |
| `musl` | `wfp_hdr_priv` | `0.956` (`0.953–0.961`) | `0.780` | `4.517` | `5.296` | `49` | `1.032` | `5.662` (`0.798+4.864`) |
| `musl` | `wfp_all_priv` | `0.192` (`0.190–0.193`) | `0.476` | `0.344` | `0.820` | `79` | `0.197` | `1.087` (`0.489+0.598`) |
| `musl` | `wfp_all_pop` | `0.177` (`0.176–0.179`) | `0.451` | `0.388` | `0.839` | `31` | `0.200` | `1.105` (`0.456+0.649`) |

### 2b. Shared Multi-Corpus SDK Pack (`MAP_PRIVATE` vs `MAP_POPULATE`) & Pack Storage (`btrfs` vs `tmpfs`)

| Experiment | `loose_5247` (`ms`) | `minsdk_priv` (`ms`) | `c_sdk.wfp` (`28.87 MB`, `1,221` hdrs) `MAP_PRIVATE` | `c_sdk.wfp` `MAP_POPULATE` | `full_sdk.wfp` (`63.54 MB`, `3,650` hdrs) `MAP_POPULATE` |
| --- | ---: | ---: | ---: | ---: | ---: |
| `raddbg` (`raw/micro/raddbg_csdk_pair.txt`) | `2.904` | `1.942` (`0.669×`) | `1.948` (`0.671×`) | `2.351` (`0.810×`, `+0.40 ms` penalty) | **`3.047` (`1.049×`, slower than loose!)** |
| `lua` (`raw/micro/lua_csdk_pair.txt`) | `0.269` | `0.169` (`0.625×`) | `0.178` (`0.661×`) | **`0.634` (`2.352×`, `+0.37 ms` regression!)** | **`1.179` (`4.375×`, `+0.91 ms` regression!)** |

Placing `.wfp` on `tmpfs` (`/dev/shm`) vs warm local `btrfs` changes runtime by `< 0.03 ms` (`raddbg_packfs_pair.txt`: `1.240` vs `1.272 ms` `MAP_PRIVATE`, `1.105` vs `1.080 ms` `MAP_POPULATE`; `musl_packfs_pair.txt`: `0.172` vs `0.174 ms`).

---

## 3. Contents & Reproducibility

- `provenance.txt`: host, kernel, CPU, filesystems, git HEAD (`e994f006`), toolchain, and SHA-256 digests of binaries and `.wfp` packs.
- `summary_*.tsv`: machine-generated tables derived directly from `raw/`.
- `tools/`: `strace_census.c`, `wfp_pack.c`, `wfp_bench.c`, `perf_k_sum.c`, `spawn_n.c`.
- `scripts/`: `with_lock.sh`, `corp.sh`, `corp_modes.sh`.
- `raw/`: `exclusive_holds.log` (all 201 lock holds with pre/post `loadavg`, `ps`, `settle`), `strace/` (`strace -f -c` + `strace_census` summaries), `perf_stat/` (`-r 15` human + `-j` JSON 100.00% checks), `perf_rec/` (`kernel_buckets_v2.txt` + top-100 symbol tables), and `micro/` (all `wfp_bench` `perf stat`, `-C 2` teardown, `wf_bench --pair`, `strace` fidelity, and pack stats).
- `SHA256SUMS`: SHA-256 digest of every file in this record.
