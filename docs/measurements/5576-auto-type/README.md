# buster#5576: `__auto_type` deduction, 9700X main vs head

[buster#5576](https://github.com/buster14a/buster/issues/5576): wavefront `__auto_type` objects take their
initializer's type. Head is buster `61c30c3b5f3f932ef5b9c52d03236a995e18e4e4` on main `6141fb52068cd058a4313f529e12efd0c45083f9` (base).

## Builds

Both drivers built in a cloud container (clang 23.1.8) with the same line, from each tree:

```sh
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o wf-cc-{base,head}
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o wf_bench -lm
```

| file | SHA-256 |
|---|---|
| wf-cc-base | 285be690a3a8e437755799bab4c197b7d26c27b77645732d6ff242da291f0bda |
| wf-cc-head | 351413eae42100701461c680e390ebf36f5cc3efc0d3232e72bb142f9f2ad2f3 |
| wf_bench | 884340d838539dfcf189d43d9b6fc327f585e51a6a7291f510e49a9de5bb0f46 |
| prefetch.c (buster `tests/wavefront/values/prefetch.c`) | da814f56855bf3f88c18764e862ead30e5eb46de83e0ce82040a31120675ccf2 |

Object sections (`size -A` of each tree's `wf_cc.c` object): hot `.text` +16 B, `.text.unlikely.` +2,809 B,
`.text.wf_cold_tail` -121 B.

## Runs

`run1.sh` on benchpress, one `exclusive.sh` hold per pair, `wf_bench --pair` (2 runs of each arm in a row, no SMT
sibling online). sqlite3.c is the frozen corpus copy (`corpus/sqlite`), copied into the session's own directory.

| input | rounds | base after itself | head after itself | head/base after itself | head/base after other |
|---|---:|---:|---:|---:|---:|
| sqlite3.c | 31 | 8.973 ms | 8.983 ms | 1.0010 | 1.0022 |
| prefetch.c (small unit) | 101 | 0.087 ms | 0.087 ms | 1.0049 | 1.0017 |

The sqlite3.c objects of base and head are byte-identical (`status.txt`). The deltas are within the 9700X's
same-binary spread of up to 0.4% and the ~1% that code placement alone moves; the change adds one compare on
typedef-name paths and otherwise only cold code. `sqlite.out`, `small.out` and the `.raw` files are wf_bench's
output.

## Later heads (PR #5756 after review)

Base is the branch's merge base with main, `2f984f1` (wf-cc-base2, SHA-256
`a7e8de680cda39e8f3c4816dd97a9ca4926d98059936b5c58645f0b793ae8209`); same build line as above.

| head | input | head/base after itself | head/base after other | files |
|---|---|---:|---:|---|
| `ee1db8d` (wf-cc-head2, `181c4e53…`) | sqlite3.c, 31 rounds | 0.9985 | 0.9976 | `sqlite2.*` |
| `ee1db8d` | prefetch.c, 101 rounds | 1.0203 | 1.0194 | `small2.*` |
| `be14dbb` (wf-cc-head3, `b3f6c41f…`) | sqlite3.c, 31 rounds | 0.9978 | 0.9962 | `sqlite3r.*` |
| `be14dbb` | prefetch.c, 101 rounds | 1.0226 | 1.0240 | `small3.*` |

sqlite3.c objects are identical in both (`status2.txt`, `status3.txt`).

**The small unit's ~2%.** `perf stat -r 50` (`stat2.sh`; `stat2.out`, `stat3.out`): user instructions 215,435 (base)
against 215,437 (head), user cycles within run-to-run spread, kernel instructions about +1.5% with page faults 179
against 181. `perf record -e page-faults -d` (`pf2.sh`) puts every differing fault in `.text`, at unrelated functions
(strcmp, wf_parse_fn_params_cold, wf_parse_fast_type_warm, wf_eh_frame_measure against wf_emit_call_full_cold,
wf_init_local_mem_cold): fault-around windows realigned by ~3 KB of added code. `be14dbb` moved the new helpers to
`.text.wf_cold_tail`, which matched main's fault count in the container but not on the 9700X.

**Placement sweep** (`run4.sh`, `sweep.*`): base (`2f984f1`) and head (`be14dbb`) objects, each linked after
`tools/wavefront/wf_pad.c` with `WF_PAD_BYTES` 0, 4096, 12288 and 20480 (wf_bench takes 8 arms; 36864 was dropped),
interleaved in one `wf_bench --pair --reps 61` on prefetch.c. Medians of the after-itself samples from `sweep.raw`:

| pad | base | head | head/base | base faults | head faults |
|---:|---:|---:|---:|---:|---:|
| 0 | 87.06 µs | 89.38 µs | 1.027 | 122 | 124 |
| 4096 | 88.40 µs | 90.06 µs | 1.019 | 124 | 124 |
| 12288 | 88.50 µs | 89.26 µs | 1.009 | 124 | 124 |
| 20480 | 89.72 µs | 88.97 µs | 0.992 | 124 | 124 |

The sign does not hold at every placement and base alone spans 87.1 to 89.7 µs (3.1%), so by the guide's placement
rule the difference is placement, not code; across the four placements head averages +1.1%.
