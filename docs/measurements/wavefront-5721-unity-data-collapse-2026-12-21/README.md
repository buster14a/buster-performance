# #5721: collapse the unity tier's `.data` huge page before the threshold write

[buster#5721](https://github.com/buster14a/buster/issues/5721) (earlier-timing slice only) measured 2026-12-21 on the
Ryzen 7 9700X `benchpress` (CPU 2 pinned, SMT sibling offline, Linux 6.18.50-2-lts, THP `[always]`, every command under
the host lock). Base is buster `9d04bfa191d311a2588b7c2451aea4cacfdcf654`, head is
`fd3fc1585a48e4834df5249db58adf97daef757a` (branch `opencode-deepseek-max/5721-earlier-unity-data-collapse`), both built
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

The collapse now runs before raddbg's large initializer copies its data: `raddbg_main.c` removes 304.5 page faults per
compile (`1129.7 -> 825.2`, ratio `0.73046`), matching the issue's 317-page late collapse becoming an early collapse.

## Whole-core cycles per compile (shipping binaries)

`measure.sh` runs base and head interleaved for three rounds around `spawnn 10` per `perf stat -a -C 2 -x, -r 7 -e
cycles:u,cycles:k,instructions:u,instructions:k,page-faults,minor-faults -- taskset -c 2`; each value below is the
median of the three round means divided by 10 compiles. Raw rows are in `results/measure/<corpus>.tsv`.

| corpus | total Mcycles/compile base -> head | total ratio | cycles:u | cycles:k | instructions:u | page faults/compile |
|---|---:|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 183.98 -> 183.11 | **0.99526** (-0.47%) | 1.00112 | 0.96281 | 1.00006 | 1129.7 -> 825.2 (0.73046) |
| `radbin_main.c` | 52.80 -> 52.92 | 1.00228 | 1.00152 | 1.00676 | 1.00022 | 310.3 -> 310.9 (1.00193) |
| `lnk.c` | 66.92 -> 66.91 | 0.99987 | 1.00087 | 0.99290 | 1.00018 | 316.2 -> 316.1 (0.99968) |
| `sqlite3.c` | 49.40 -> 49.44 | 1.00064 | 1.00039 | 1.00364 | 1.00000 | 304.5 -> 304.6 (1.00033) |

User instructions per compile rise by +27,255 (`raddbg_main.c`), +29,317 (`radbin_main.c`), +28,858 (`lnk.c`) and
+465 (`sqlite3.c`) — ratios +0.0056%, +0.022%, +0.018% and +0.00045% — so the non-target cost is real but tiny. The
raddbg kernel drop (`cycles:k` -3.7%, kernel instructions -6.9%) is the removed 4 KiB faults and smaller copy.

`measure_fresh.sh` repeats the shipping comparison with five fresh copies per arm (each round copies the binaries to new
files, warms them with one compile, then times `perf stat -a -C 2 -x, -r 7` around `spawnn 10`):

| corpus | total Mcycles/compile base -> head | total ratio | cycles:u | cycles:k | instructions:u | page faults/compile |
|---|---:|---:|---:|---:|---:|---:|
| `radbin_main.c` | 52.86 -> 53.06 | 1.00392 | 1.00432 | 1.00157 | 1.00018 | 310.7 -> 310.3 (0.99871) |
| `sqlite3.c` | 49.39 -> 49.51 | 1.00237 | 1.00252 | 1.00065 | 1.00000 | 304.3 -> 303.9 (0.99869) |

## Placement sweep (`wf_pad.c`)

`measure_pad.sh` links `wf_pad.o` (`WF_PAD_BYTES=N`) first for base and head alike and times fresh copies per round (3
rounds per placement, `perf stat -a -C 2 -x, -r 5` around `spawnn 10`). This moves ordinary `.text` and the
non-page-aligned warm sections while the 4 KiB-aligned hot sections keep their low address bits (#5237).

| corpus | pad 0 | pad 16 | pad 32 | pad 48 | pad 1040 | median | range |
|---|---:|---:|---:|---:|---:|---:|---:|
| `raddbg_main.c` | 0.99477 | 0.99302 | 0.99409 | 0.99220 | 0.99520 | **0.99409** | 0.99220-0.99520 |
| `radbin_main.c` | 1.00361 | 1.00039 | 1.00485 | 0.99600 | 1.00113 | 1.00113 | 0.99600-1.00485 |
| `lnk.c` | 1.00060 | 0.99818 | 1.00176 | 0.99566 | 1.00125 | 1.00060 | 0.99566-1.00176 |
| `sqlite3.c` | 1.00048 | 0.99921 | 1.00126 | 0.99644 | 1.00168 | 1.00048 | 0.99644-1.00168 |

Per-event medians (range across the five pads):

| corpus | cycles:u | cycles:k | instructions:u | page-faults |
|---|---:|---:|---:|---:|
| `raddbg_main.c` | 1.00037 (0.99819-1.00177) | 0.95884 (0.95852-0.96014) | 1.00006 | 0.73067 |
| `radbin_main.c` | 1.00167 (0.99670-1.00508) | 0.99798 (0.99185-1.00354) | 1.00020 | 1.00000 |
| `lnk.c` | 1.00112 (0.99524-1.00181) | 0.99733 (0.99615-1.00628) | 1.00018 | 1.00032 |
| `sqlite3.c` | 1.00119 (0.99687-1.00163) | 0.99207 (0.99053-1.00228) | 1.00000 | 0.99967 |

`raddbg_main.c` is down at every placement and every event ratio is stable. The other three corpora have placement
spreads of 0.5%-0.9% on total cycles (and the copy-to-copy file placement noise of [buster#5789](https://github.com/buster14a/buster/issues/5789)
is of this size); their pad medians are +0.05% to +0.11%, and the same-file/fresh point estimates for `radbin_main.c`
and `sqlite3.c` are +0.23-0.39% and +0.06-0.24%. On the strictest reading the issue's "not up" condition for those three
is not proven by the positive point estimates, even though the instruction counts show only a 0.0005-0.022% code cost
and all three remain inside the recorded placement spread.

## Correctness, parity and gates

- `results/measure/*-sha256.txt`: base and head objects are byte-identical on `raddbg_main.c`, `radbin_main.c`, `lnk.c`
  and `sqlite3.c` (hashes in `provenance.txt`).
- `gates/all.log`: `wf_gates` all ten gates PASS on head (`build`, `self`, `tile`, `ctest`, `sqlite`, `lua`, `musl`,
  `rad`, `skip`, `san`), including `wf_driver --test` (with `wf_test_unity_data_collapse`), value fixtures, 220 ctest,
  sqlite/lua/musl/rad parity, and ASan+UBSan+LSan.
- Local `./build.sh check-call-graph --config Release` passed with 0 cycles and 6 allowed; `style check` passed with 0
  failures; `git diff --check` is clean.

## Files

- `scripts/`: the build, pad-build, gate, shipping, fresh-copy and placement-sweep drivers plus `spawnn.c` as run on
  benchpress.
- `results/measure/`: raw TSVs and headers for shipping, fresh-copy and five-placement sweeps; frozen object SHA-256s.
- `gates/all.log`: final `wf_gates` output.
- `provenance.txt`: commits, binary/object SHA-256s, compiler flags, host and input revisions.
