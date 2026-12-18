# Wavefront `#5247`: POSIX VFS Syscall Reductions (9700X Verification Receipts)

- **Issue:** [buster14a/buster#5247](https://github.com/buster14a/buster/issues/5247) (Part of `#4961`)
- **Prior Census:** `buster-performance@53948d0b5` (`docs/measurements/wavefront-5284-src-pack-census-2026-12-17`)
- **Primary Pair (`origin/main` vs PR tip):** `19eb9552a5ae4096d3184552b9004b7d90a417d2` vs `ead284e58b6c8e86e4092689ff43778770bb97bf`
- **Pre-`#5453` Pair (for `raddbg` + `tile`/`rad`/`san`):** `39565dab4e7ad6aeedde81eedf2b4eaaf259dc3d` vs `7d5e327b74dc69e94b0047de4f502f68fe31b8fa` — upstream PR `#5432` (`#5418`) regressed `raddbg_main.c` on `main` (`braces nested 255 or more levels deep` in `zydis.c`; filed as [buster14a/buster#5453](https://github.com/buster14a/buster/issues/5453)). Both pairs execute the identical `#5247` patch.
- **Host:** `benchpress` (AMD Ryzen 7 9700X, Linux 6.17.0-20-generic, CPU 2 pinned, SMT sibling offline, per-command `exclusive.sh`, CI Clang 23.1.4).

## Correctness & Gates

- **9/9 `wf_gates` PASS:**
  - On `19eb955 + ead284e`: `build` (31.60s), `self` (10.15s — incl. `#5399` tmpfs `st_mtime` advance, `#5347`/`#5294`, and new section 8 `#5247` symlink+`..`/fresh+overwrite+shrinking `.o`/boundary-TU/`#include_next` tests), `ctest` (220/220, 0.35s), `sqlite` (1.30s), `lua` (0.47s), `musl` (1,336/1,336, 0.11s).
  - On pre-`#5453` `39565da + 7d5e327`: `build` (30.92s), `tile` (0.19s), `rad` (5/5 unity + 8/8 official RAD tests, 6.24s), `san` (ASan+UBSan + label check across all 7 suites, 0.52s).
- **Object Byte-Identity:** **1,374 / 1,374 `.o` files 100% SHA-256 byte-identical** across all 7 canonical corpora in **both fresh and overwrite** output directories (`obj_identity.tsv`).
- **Hot Section Isolation (`section_compare.txt`):** `.text.wf_hot_be`, `.text.wf_hot_fe`, `.text.wf_hot_enc`, `.text.wf_warm_be`, and `.text.wf_cold` are all **`+0 B BYTE_IDENTICAL`**.

## Syscall Reductions (`strace -c`)

| Corpus (mode) | Total syscalls | `fstat` | `openat` | `close` | `read` |
|---|---|---|---|---|---|
| `musl` (fresh) | `12,443` -> `9,371` (**`-3,072`**, **`-24.7%`**) | `3,050` -> `284` | `3,298` -> `3,115` | `3,103` -> `2,964` | `1,568` -> `1,574` |
| `musl` (overwrite) | `12,443` -> `10,709` (**`-1,734`**, **`-13.9%`**) | `3,050` -> `1,620` | `3,298` -> `3,117` | `3,103` -> `2,964` | `1,568` -> `1,574` |
| `lua` (fresh) | `1,229` -> `903` (**`-326`**, **`-26.5%`**) | `292` -> `162` | `305` -> `237` | `292` -> `228` | `259` -> `195` |
| `lua` (overwrite) | `1,229` -> `938` (**`-291`**, **`-23.7%`**) | `292` -> `195` | `305` -> `239` | `292` -> `228` | `259` -> `195` |
| `raddbg` (fresh) | `2,892` -> `2,851` (**`-41`**, **`-1.4%`**) | `775` -> `764` | `942` -> `940` | `284` -> `252` | `715` -> `716` |
| `raddbg` (overwrite) | `2,877` -> `2,838` (**`-39`**, **`-1.4%`**) | `775` -> `765` | `942` -> `941` | `284` -> `252` | `715` -> `716` |
| `lnk` (fresh) | `1,916` -> `1,901` (**`-15`**, **`-0.8%`**) | `556` -> `553` | `675` -> `674` | `51` -> `41` | `524` -> `525` |
| `radbin` (fresh) | `1,763` -> `1,747` (**`-16`**, **`-0.9%`**) | `512` -> `509` | `640` -> `639` | `14` -> `3` | `487` -> `487` |

## Hardware Counters (`perf stat -j -r 5`, CPU 2, 100.0% share)

| Config | Share | Total cycles | `cycles:u` | `cycles:k` | `instructions:u` |
|---|---|---|---|---|---|
| `musl_fresh` | `100.0%` | `151.77` -> `149.19M` (`-1.70%`) | `115.30` -> `115.12M` (`-0.16%`) | `36.47` -> `34.07M` (**`-6.58%`**) | `301.39` -> `302.49M` (`+0.37%`) |
| `musl_overwrite` | `100.0%` | `138.56` -> `138.56M` (`+0.00%`) | `111.60` -> `112.16M` (`+0.50%`) | `26.96` -> `26.40M` (**`-2.05%`**) | `301.39` -> `302.52M` (`+0.38%`) |
| `lua_fresh` | `100.0%` | `46.20` -> `45.69M` (`-1.11%`) | `40.24` -> `40.01M` (`-0.58%`) | `5.96` -> `5.69M` (**`-4.64%`**) | `94.40` -> `94.54M` (`+0.15%`) |
| `lua_overwrite` | `100.0%` | `43.94` -> `43.71M` (`-0.52%`) | `39.49` -> `39.45M` (`-0.11%`) | `4.45` -> `4.26M` (**`-4.15%`**) | `94.40` -> `94.54M` (`+0.15%`) |
| `sqlite3_overwrite` | `100.0%` | `46.37` -> `45.98M` (`-0.83%`) | `43.21` -> `42.97M` (`-0.56%`) | `3.15` -> `3.01M` (**`-4.57%`**) | `98.17` -> `98.21M` (`+0.04%`) |
| `shell_overwrite` | `100.0%` | `17.37` -> `17.31M` (`-0.35%`) | `15.24` -> `15.25M` (`+0.05%`) | `2.12` -> `2.06M` (**`-3.20%`**) | `35.52` -> `35.56M` (`+0.11%`) |
| `radbin_overwrite` | `100.0%` | `51.62` -> `50.65M` (`-1.87%`) | `42.72` -> `42.00M` (`-1.67%`) | `8.91` -> `8.65M` (**`-2.84%`**) | `119.40` -> `119.62M` (`+0.18%`) |
| `lnk_overwrite` | `100.0%` | `63.47` -> `63.62M` (`+0.23%`) | `54.70` -> `54.86M` (`+0.30%`) | `8.77` -> `8.75M` (**`-0.26%`**) | `148.11` -> `148.32M` (`+0.14%`) |
| `raddbg_overwrite` | `100.0%` | `181.56` -> `182.11M` (`+0.31%`) | `157.54` -> `157.98M` (`+0.28%`) | `24.02` -> `24.13M` (**`+0.45%`**) | `477.45` -> `477.89M` (`+0.09%`) |

## 3-Placement Paired Cold A/B (`WF_PAD_BYTES={0,1040,2096}`, 21 reps/pad, CPU 2)

| Config | `pad=0` | `pad=1040` | `pad=2096` | **3-pad median (`after_self`)** | `after_other` median | Median wall |
|---|---|---|---|---|---|---|
| `musl_fresh` | `0.9861x` | `0.9886x` | `0.9760x` | **`0.9861x` (`-1.39%`, 3/3)** | `0.9871x` (`-1.29%`) | `27.617` -> `27.200 ms` |
| `musl_overwrite` | `0.9935x` | `0.9984x` | `0.9870x` | **`0.9935x` (`-0.65%`, 3/3)** | `0.9957x` (`-0.43%`) | `25.196` -> `25.032 ms` |
| `lua_fresh` | `0.9857x` | `0.9929x` | `0.9928x` | **`0.9928x` (`-0.72%`, 3/3)** | `0.9899x` (`-1.01%`) | `8.007` -> `7.935 ms` |
| `lua_overwrite` | `0.9876x` | `0.9948x` | `0.9954x` | **`0.9948x` (`-0.52%`, 3/3)** | `0.9922x` (`-0.78%`) | `7.814` -> `7.756 ms` |
| `sqlite3_overwrite` | `1.0015x` | `1.0036x` | `0.9994x` | **`1.0015x` (`+0.15%`, 1/3)** | `1.0005x` (`+0.05%`) | `8.383` -> `8.381 ms` |
| `shell_overwrite` | `1.0017x` | `1.0043x` | `0.9968x` | **`1.0017x` (`+0.17%`, 1/3)** | `1.0017x` (`+0.17%`) | `3.180` -> `3.182 ms` |
| `radbin_overwrite` | `0.9993x` | `1.0093x` | `0.9967x` | **`0.9993x` (`-0.07%`, 2/3)** | `1.0024x` (`+0.24%`) | `9.034` -> `9.036 ms` |
| `lnk_overwrite` | `1.0013x` | `1.0079x` | `0.9964x` | **`1.0013x` (`+0.13%`, 1/3)** | `1.0007x` (`+0.07%`) | `11.578` -> `11.593 ms` |
| `raddbg_overwrite` | `1.0030x` | `1.0139x` | `0.9996x` | **`1.0030x` (`+0.30%`, 1/3)** | `1.0038x` (`+0.38%`) | `33.648` -> `33.853 ms` |
