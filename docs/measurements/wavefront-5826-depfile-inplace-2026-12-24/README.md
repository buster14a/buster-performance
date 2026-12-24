# Wavefront #5826: write depfiles in place (2026-12-24)

Measurement record for [buster#5826](https://github.com/buster14a/buster/issues/5826) (part of
[buster#4961](https://github.com/buster14a/buster/issues/4961)).

Measured on the Ryzen 7 9700X (`benchpress`, CPU 2, sibling CPU 10 offline, under `exclusive.sh`), built with
staged Clang 23.1.4 and `znver5` flags (`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags` plus
`tools/wavefront/drivers.flags`).

- Base (`main`): `c43eb09`
- Candidate (`head`): `agy/wf-depfile-inplace-5826` (in-place depfile writes without `O_TRUNC` / `ftruncate` only if
  an existing regular depfile was longer, shared batch output `dirfd` cache + adaptive `O_EXCL` fast path, depfile
  written before object publication, 1 KiB L1-hot stack dedup table for `<= 256` entries + 4 KiB stack write buffer for
  single-unit compiles)
- Binary SHA-256 digests: `SHA256SUMS`

## Step 0: pricing depfile write methods on musl's 1,336 depfile sizes

Exact size distribution of musl's 1,336 depfiles (`raw/musl_dep_sizes.txt`):
`count=1336`, `total=2,001,470 B`, `min=94 B`, `p25=792 B`, `median=1,206 B`, `mean=1,498.1 B`, `p75=1,577 B`,
`p95=3,679 B`, `max=4,881 B` (19 files > 4,096 B).

Standalone pricing (`scripts/step0_price.c`, median of 7 rounds on CPU 2, user + kernel cycles for all 1,336 files;
raw tables in `raw/price_tmpfs.tsv` and `raw/price_btrfs.tsv`):

| Filesystem & Case | Current `wf_cli` (`pid+stat+[acc]+tmp+ren`) | Pure `tmp+rename` | In-place `open` | In-place `openat(dirfd)` | In-place `O_TRUNC` | Delta (cur → in-place dirfd) |
|---|---:|---:|---:|---:|---:|---:|
| tmpfs, new | 20.864 M (15.62 K/f) | 17.952 M (13.44 K/f) | 10.982 M (8.22 K/f) | **10.422 M** (7.80 K/f) | 10.981 M (8.22 K/f) | **−10.442 M** (−5.5% of musl `-MD` batch) |
| tmpfs, overwrite (same) | 21.726 M (16.26 K/f) | 18.085 M (13.54 K/f) | 5.106 M (3.82 K/f) | **4.698 M** (3.52 K/f) | 8.383 M (6.27 K/f) | **−17.028 M** (−9.0% of musl `-MD` batch) |
| tmpfs, overwrite (shorter, +512 B) | 21.726 M | 18.085 M | 6.709 M (5.02 K/f) | **6.282 M** (4.70 K/f) | 8.516 M (6.37 K/f) | **−15.444 M** (−8.1% of musl `-MD` batch) |
| btrfs, new | 64.523 M (48.30 K/f) | 62.601 M (46.86 K/f) | 27.645 M (20.69 K/f) | **26.627 M** (19.93 K/f) | 28.090 M (21.03 K/f) | **−37.896 M** |
| btrfs, overwrite (same) | 115.459 M (86.42 K/f) | 107.115 M (80.18 K/f) | 8.973 M (6.72 K/f) | **8.206 M** (6.14 K/f) | 31.672 M (23.71 K/f) | **−107.253 M** (14.1x faster) |
| btrfs, overwrite (shorter, +512 B) | 115.459 M | 107.115 M | 37.801 M (28.29 K/f) | **36.745 M** (27.50 K/f) | 31.561 M (23.62 K/f) | **−78.714 M** |

Step 0 cleared the 1% threshold on musl's `-MD` batch by 5.5%–9.0% on tmpfs and far more on btrfs. Opening without
`O_TRUNC` plus `fstat` and conditional `ftruncate` also beat `O_TRUNC` (clang style) on same-size overwrites by
3.69 M cycles on tmpfs and 23.47 M cycles on btrfs.

## End-to-end whole-core cycles (`perf stat -a -C 2`, interleaved main vs head)

Median per-compile whole-core cycles across 5 interleaved rounds (`scripts/hold_b1.sh`, raw in `raw/whole_core_b1.tsv`
and `raw/hold_b1.log`):

| Benchmark | Pad | `main` total (M) | `head` total (M) | Delta | `main` kernel (M) | `head` kernel (M) | `main` user (M) | `head` user (M) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `musl_ovw_md_tmpfs` (1,336 units, `-MD`, ovw) | 0 | 191.614 | **162.080** | **−15.41%** | 62.653 | 38.520 | 128.935 | 123.450 |
| `musl_ovw_md_tmpfs` (1,336 units, `-MD`, ovw) | 528 | 191.622 | **160.944** | **−16.01%** | 63.207 | 37.930 | 128.515 | 122.986 |
| `musl_new_md_tmpfs` (1,336 units, `-MD`, new) | 0 | 192.461 | **179.180** | **−6.90%** | 61.621 | 51.658 | 130.348 | 127.506 |
| `musl_new_md_tmpfs` (1,336 units, `-MD`, new) | 528 | 192.834 | **179.587** | **−6.87%** | 62.918 | 52.598 | 129.836 | 126.988 |
| `musl_ovw_md_btrfs` (1,336 units, `-MD`, btrfs ovw) | 528 | 330.271 | **189.167** | **−42.72%** | 185.284 | 60.806 | 145.094 | 128.096 |
| `one_hdr_ovw_md_tmpfs` (1 user header, `-MD`, ovw) | 0 | 0.601 | **0.546** | **−9.23%** | 0.531 | 0.484 | 0.071 | 0.061 |
| `one_hdr_ovw_md_tmpfs` (1 user header, `-MD`, ovw) | 528 | 0.613 | **0.554** | **−9.71%** | 0.539 | 0.492 | 0.074 | 0.062 |
| `hello_ovw_md_tmpfs` (`<stdio.h>`, `-MD`, ovw) | 0 | 1.852 | **1.693** | **−8.58%** | 1.075 | 0.959 | 0.781 | 0.733 |
| `hello_ovw_md_tmpfs` (`<stdio.h>`, `-MD`, ovw) | 528 | 1.874 | **1.652** | **−11.81%** | 1.103 | 0.948 | 0.775 | 0.711 |
| `musl_ovw_plain_tmpfs` (control, no `-MD`) | 0 | 142.303 | 142.504 | +0.14% | 28.770 | 28.886 | 113.594 | 113.483 |
| `musl_ovw_plain_tmpfs` (control, no `-MD`) | 528 | 141.681 | 141.624 | −0.04% | 28.525 | 28.848 | 113.161 | 112.931 |
| `one_hdr_ovw_plain_tmpfs` (control, no `-MD`) | 0 | 0.531 | 0.530 | −0.32% | 0.474 | 0.473 | 0.057 | 0.056 |
| `one_hdr_ovw_plain_tmpfs` (control, no `-MD`) | 528 | 0.539 | 0.534 | −0.85% | 0.482 | 0.477 | 0.058 | 0.057 |

## 8-placement `wf_bench --pair --copies` sweep (`scripts/hold_b2.sh`, `raw/sweep_raw/`)

After-itself ratio (`head / main`, mean of copies' medians; 4 copies on `sqlite3`/`one_hdr`, 2 copies on `musl`):

| Corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| `musl_md` (`-MD`, ovw, tmpfs) | **0.8549** | **0.8557** | **0.8525** | **0.8472** | **0.8545** | **0.8471** | **0.8544** | **0.8550** |
| `one_hdr_md` (`-MD`, ovw, tmpfs) | **0.9281** | **0.9266** | **0.9315** | **0.9219** | **0.9252** | **0.9256** | **0.9189** | **0.9131** |
| `musl_plain` (control) | 0.9995 | 1.0000 | 1.0019 | 0.9997 | 0.9988 | 1.0020 | 0.9972 | 0.9966 |
| `sqlite3_plain` (control) | 0.9999 | 0.9994 | 0.9999 | 1.0009 | 0.9998 | 1.0000 | 0.9963 | 1.0037 |
| `one_hdr_plain` (control) | 0.9919 | 0.9974 | 1.0057 | 0.9918 | 0.9982 | 1.0014 | 1.0037 | 0.9885 |

## Syscalls (`strace -c`, `raw/strace_*.txt`)

- musl clean `-MD`: 17,391 → 13,383 syscalls (−1,336 `rename`, −1,336 `stat`, −1,336 `getpid`, 0 `fstat` added).
- musl overwrite `-MD`: 20,065 → 16,059 syscalls (−1,336 `rename`, −1,336 `stat`, −1,336 `access`, −1,336 `getpid`,
  +1,336 `fstat`, +2 `EEXIST` probes).

## Correctness checks

- All 1,336 musl `.o` and `.d` files byte-identical to `main` across clean build, same-size overwrite, and 8 KiB
  padded longer-to-shorter overwrite (`ftruncate`); `sqlite3.c` and `hello.c` byte-identical.
- `wf_gates --only build,self,musl`: ALL PASS (`raw/hold_c1_gates.log`, including `driver` and `options` fixtures with
  new in-place overwrite, truncation, directory `ctime`, `/dev/null`, and read-only tests).
- ASan+UBSan+LSan (`buster-wf-asan`): `driver` fixture (0 failures) and musl `-MD` batch (clean, overwrite, and 8 KiB
  padded truncation) PASS (`raw/hold_c2.log`).
- Clang Static Analyzer (`clang --analyze` on `tools/wavefront/wf_cc.c`): PASS (`raw/hold_c2.log`).
- `nm -u` glibc allowlist check on `wf_cc.o`: 53 undefined symbols, 0 unexpected.
