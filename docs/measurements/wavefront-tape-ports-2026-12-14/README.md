# Wavefront Tape-Port Campaign Measurements (2026-12-14)

- **Host:** `benchpress` (AMD Ryzen 7 9700X, Zen 5, SMT offline, pinned via `wf_bench` CPU 2 / `taskset -c 2` for 1T and `taskset -c 2,3` for 2C `--wf-pipe`, all runs under `exclusive.sh`)
- **Compiler:** pinned Clang 23 (`efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378`), `-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror` (`-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info` for `buster-wf-cc` with 3 code placements `p0`, `p1040`, `p2096`)
- **Base commit (`origin/wavefront-engine`):** `2d4d2eee230bfcf7e9c665340770b99f6bd8c166`
- **Head commit (`opencode/4961-tape-ports`):** `e0a4ad47fe0032a4168e7c92139733fa98f518ff`
- **Issues evaluated:** #5058, #5059, #5060, #5061, #5062, #5063, #5064, #5065, #5066, #5067 (under #4961)

## Per-Item Summary

| Issue | Optimization | Disposition | Commit | Evidence directory |
| --- | --- | --- | --- | --- |
| #5062 | Fixed-width 4B+tail `wf_emit_raw_cold` + inline `u32`/`u64` | **Kept** | `74fa8abc3` | `item1_5062/` |
| #5067 | Defer `getdents64` bloom on user `-I` dirs in small single-TU compiles | **Kept** | `18be3ddf4` | `item2_5067/`, `item2_5067_t12/`, `item2_5067_v2/` |
| #5058 | Downward `MAP_FIXED` zero-copy `mmap` for large includes (`>= 64 KiB`) + 8 MB VFS THP | **Kept** | `8772c2e4f` | `item3_5058/` |
| #5059 | Pack `is_medium` tables into `hot_slab` huge page + lazy baked idents + `MADV_POPULATE_WRITE` prefixes | **Kept** | `d9d2d62e9` | `item4_5059/`, `item4_5059_rad/` |
| #5060 | Quiet-stretch backward-proof skipped-group scanner | **Refuted & dropped** | — | `item5_5060/`, `item5_5060_v2/` |
| #5065 | 1 KB ahead source prefetch in `wf_lex_tile_core` (kept) + single-load `valignd+vpalignr` carry (refuted) | **Partially kept** | `78f70ba86` | `item6a_5065_prefetch/`, `item6b_5065_singleload/` |
| #5063 | 32-wide batched `#define` prefetch burst | **Refuted & dropped** | — | `item7_5063/`, `item7_5063_v2/` |
| #5061 | Single-token object-like macro T1S/T1M/T1L baking + raw recovery | **Refuted & dropped** | — | `item8_5061/`, `item8_5061_v2/` |
| #5064 | Single-pass AVX-512 paste templates + 2-ZMM `paste_pair_fast` + stream-cached objects + `fp > 0` / `__LINE__`/`__FILE__` / unused-variadic paste + 1024-tok flattening | **Kept** | `e454221eb` | `item9_5064/`, `item9_5064_v2/` |
| #5066 | Opt-in `--wf-pipe` 2-thread tile pipeline (starts after Tile 0) | **Kept** | `630dc0f92` | `item10_5066/`, `item10_5066_v2/` |

## Final Cumulative Qualification (`base` `2d4d2eee2` vs `head` `e0a4ad47f`)

- **Correctness & sanitizers:** `wf_gates_final.txt` — 9/9 gates PASS (`build`, `self`, `tile`, `ctest` 220/220, `sqlite` sys0+cli14, `lua` 33u x 3 orders x 5 scripts, `musl` 1336/1336, `rad` 5/5 + 8/8 official tests, `san` ASan+UBSan+`BUSTER_WF_CHECK_LABELS`), plus TSan 0 races on `sqlite3.c` and `raddbg_main.c` under `--wf-pipe`, and bit-identical `.o` (`base 1T == head 1T == head --wf-pipe`) across all 8 tested corpora.
- **Real projects (1T cold, 3 placements `p0`/`p1040`/`p2096`):** `final_qual/real_3p.txt`
- **Synthetics (1T cold, 3 placements `p0`/`p1040`/`p2096`):** `final_qual/synth_3p.txt`
- **Per-stage hardware counters (`--perf-stages`):** `final_qual/perf_stages.txt`
- **Hot symbol placement maps (`nm`):** `final_qual/hot_symbols_nm.txt`
- **2C `--wf-pipe` scaling:** `item10_5066_v2/summary.txt`
