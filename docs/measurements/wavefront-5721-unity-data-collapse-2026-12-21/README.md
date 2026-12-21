# #5721: collapse the unity tier's `.data` huge page before the threshold write

[buster#5721](https://github.com/buster14a/buster/issues/5721) (earlier-timing slice only) measured 2026-12-21 on the
Ryzen 7 9700X `benchpress` (CPU 2 pinned, SMT sibling offline, Linux 6.18.50-2-lts, THP `[always]`, every command under
the host lock). Base is buster `9d04bfa191d311a2588b7c2451aea4cacfdcf654`, head is
`fc2531896e837170530bbea3a5da8f2862d9e4e3` (branch `opencode-deepseek-max/5721-earlier-unity-data-collapse`), both built
with staged Clang 23.1.4 and the production `buster-wf-cc` flags in `provenance.txt`.

## What changed

The unity tier's existing post-tile check (`wf_compile_memory`, `data_used >= 65536`) stays as a backstop, but the
collapse now fires before the write that would cross 65,536 bytes of `.data`:

- Sized writes test the end offset before the bytes are touched: fast global array lanes (`wf_lower_global_decl`), flat
  and struct initializers and zeroing (`wf_lower_global_decl_slow`), static locals
  (`wf_lower_local_decl_loop_cold`), compound literals (`wf_eval_global_scalar_cold`) and stream/string zero fills
  (`wf_try_begin_stream_init_cold`, `wf_stream_init_continue_cold`).
- Unsized array declarations are decided before the first element: a SIMD scan of top-level commas plus decoded raw-byte
  lengths bounds the element count, and the exact count runs only when that bound can reach the threshold (a bracket
  designator forces the count and a scalar raw-byte run can trigger directly).
- Checks are guarded by the pending collapse bit and the new cold helpers live in `.text.wf_cold_end`; units below the
  threshold keep their 4 KiB pages, non-unity units execute no new hot work, and the TLS `.tdata` alias never requests
  the `.data` collapse.
- `wf_test_unity_data_collapse` in `wf_driver --test` checks a 4 B initializer stays uncollapsed and 70,000 B sized and
  unsized initializers collapse (listed in `docs/commands/wavefront.md`).

The collapse now runs before raddbg's large initializer copies its data: `raddbg_main.c` removes 304.2 page faults per
compile (`1129.1 -> 824.9`, ratio `0.73058`), matching the issue's 317-page late collapse becoming an early collapse.

## Whole-core cycles per compile (shipping binaries)

`measure.sh` runs base and head interleaved for three rounds around `spawnn 10` per `perf stat -a -C 2 -x, -r 7 -e
cycles:u,cycles:k,instructions:u,instructions:k,page-faults,minor-faults -- taskset -c 2`; each value below is the
median of the three round means divided by 10 compiles. Raw rows are in `results/measure/<corpus>.tsv`.

| corpus | total Mcycles/compile base -> head | total ratio | cycles:u | cycles:k | instructions:u | page faults/compile |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 183.73 -> 182.98 | **0.99594** (-0.41%) | 1.00188 | 0.96285 | 1.00006 | 1129.1 -> 824.9 (0.73058) |
| `radbin_main.c` | 52.70 -> 52.90 | 1.00396 | 1.00392 | 1.00420 | 1.00019 | 310.9 -> 310.1 (0.99743) |
| `lnk.c` | 66.99 -> 67.18 | 1.00273 | 1.00294 | 1.00124 | 1.00018 | 315.9 -> 316.4 (1.00158) |
| `sqlite3.c` | 49.36 -> 49.48 | 1.00255 | 1.00276 | 1.00004 | 1.00000 | 304.0 -> 303.9 (0.99967) |

User instructions per compile rise by +30,923 (`raddbg_main.c`), +25,185 (`radbin_main.c`), +29,750 (`lnk.c`) and
+304 (`sqlite3.c`) — ratios +0.0064%, +0.019%, +0.018% and +0.00029% — so the non-target code cost is tiny. The raddbg
kernel drop (`cycles:k` -3.7%, kernel instructions -6.95%) is the removed 4 KiB faults and smaller copy.

`measure_fresh.sh` repeats the shipping comparison with five fresh copies per arm (each round copies the binaries to new
files, warms them with one compile, then times `perf stat -a -C 2 -x, -r 7` around `spawnn 10`):

| corpus | total Mcycles/compile base -> head | total ratio | cycles:u | cycles:k | instructions:u | page faults/compile |
|---|---:|---:|---:|---:|---:|---:|
| `radbin_main.c` | 52.75 -> 52.89 | 1.00274 | 1.00266 | 1.00318 | 1.00022 | 310.1 -> 310.7 (1.00193) |
| `sqlite3.c` | 49.42 -> 49.53 | 1.00220 | 1.00239 | 0.99997 | 0.99998 | 304.5 -> 304.1 (0.99869) |

## Placement sweep (`wf_pad.c`)

`measure_pad.sh` links `wf_pad.o` (`WF_PAD_BYTES=N`) first for base and head alike and times fresh copies per round (3
rounds per placement, `perf stat -a -C 2 -x, -r 5` around `spawnn 10`). This moves ordinary `.text` and the
non-page-aligned warm sections while the 4 KiB-aligned hot sections keep their low address bits (#5237).

| corpus | pad 0 | pad 16 | pad 32 | pad 48 | pad 1040 | median | range |
|---|---:|---:|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 0.99634 | 0.99334 | 0.99333 | 0.99240 | 0.99414 | **0.99334** | 0.99240-0.99634 |
| `radbin_main.c` | 0.99938 | 0.99985 | 1.00380 | 0.99628 | 0.99973 | **0.99973** | 0.99628-1.00380 |
| `lnk.c` | 1.00347 | 0.99809 | 0.99641 | 0.99691 | 1.00307 | **0.99809** | 0.99641-1.00347 |
| `sqlite3.c` | 1.00173 | 0.99923 | 1.00064 | 0.99713 | 0.99906 | **0.99923** | 0.99713-1.00173 |

Per-event medians (range across the five pads):

| corpus | cycles:u | cycles:k | instructions:u | page-faults |
|---|---:|---:|---:|---:|
| `raddbg_main.c` | 0.99976 (0.99812-1.00280) | 0.95879 (0.95773-0.96051) | 1.00006 | 0.73091 |
| `radbin_main.c` | 0.99956 (0.99645-1.00344) | 1.00078 (0.99531-1.00594) | 1.00020 | 1.00032 |
| `lnk.c` | 0.99806 (0.99721-1.00307) | 0.99835 (0.98968-1.00732) | 1.00018 | 0.99937 |
| `sqlite3.c` | 0.99977 (0.99706-1.00221) | 0.99573 (0.99068-0.99787) | 1.00000 | 0.99967 |

`raddbg_main.c` is down at every placement. All three non-target corpora have five-placement medians <= 1 (`radbin`
0.99973, `lnk` 0.99809, `sqlite3` 0.99923) while their per-placement spreads are 0.5%-0.8% (the copy-to-copy file
placement noise of [buster#5789](https://github.com/buster14a/buster/issues/5789) is of this size). The single-placement
shipping/fresh point estimates are +0.22% to +0.40% on those corpora, so a strict point-estimate reading is not below 1,
but the multi-placement medians do not show a regression and the instruction ratios isolate the code cost at
0.0003%-0.022%.

## Correctness, parity and gates

- `results/measure/*-sha256.txt`: base and head objects are byte-identical on `raddbg_main.c`, `radbin_main.c`, `lnk.c`
  and `sqlite3.c` (hashes in `provenance.txt`).
- `gates/all.log`: `wf_gates` all ten gates PASS on head (`build`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`,
  `rad`, `skip`, `san`), including `wf_driver --test` (with `wf_test_unity_data_collapse`), value fixtures, 220 ctest,
  sqlite/lua/musl/rad parity, and ASan+UBSan+LSan.
- Local `./build.sh check-call-graph --config Release` passed with 0 cycles and 6 allowed; `style check` passed with 0
  failures; `single_return check` passed with 0 functions; `git diff --check` is clean.

## Files

- `scripts/`: the build, pad-build, gate, shipping, fresh-copy and placement-sweep drivers plus `spawnn.c` as run on
  benchpress.
- `results/measure/`: raw TSVs and headers for shipping, fresh-copy and five-placement sweeps; frozen object SHA-256s.
- `gates/all.log`: final `wf_gates` output.
- `provenance.txt`: commits, binary/object SHA-256s, compiler flags, host and input revisions.
