# Affected-range loop hoisting in Wavefront Opt (#7230)

[PR #7245](https://github.com/buster14a/buster/pull/7245) covers the loop-copy cost slice of
[issue #7230](https://github.com/buster14a/buster/issues/7230), replacing whole-function copies in
`src/buster/compiler/opt/hoist.c` with affected-range in-place rewriting.
[Source review](https://github.com/buster14a/buster/pull/7245#issuecomment-8303201680) cleared head
`398d896259`. [revisions.tsv](revisions.tsv) records both commit and tree IDs.

| Revision | Commit | Tree |
| --- | --- | --- |
| Base (`main`) | `886c9a1408d7c34f16e556ddbc3d32ce63b24ddb` | `d4f41a476bd160707fcabf05ae68f893185f6be8` |
| Head (PR #7245) | `398d896259fee78ce7d6070f7c6666730c3d4cff` | `33e583446b3f6e08e16dc72c28987e30d4e66c89` |

## Runtime profile: `same-objects`

All 74 runtime-profile objects (`speedtest1/speedtest1.c`, `speedtest1/sqlite3.c`, all 34 `lua/src/*.c`
units, and `radbin/radbin_main.c`, each under both `-O2` and `-O2 --wf-opt`) are byte-for-byte
identical between base and head (`74 same, 0 different`): see [runtime/objects.txt](runtime/objects.txt),
[runtime/inputs.sha256](runtime/inputs.sha256), and [runtime/samerun.sh](runtime/samerun.sh).
Per `docs/commands/ci.md#profiles` and `docs/commands/wavefront-timing.md`, this satisfies the
`runtime` `same-objects` profile without spending 9700X runtime holds.

## Compiler timing on the Ryzen 7 9700X (`buster-opt`, default profile)

Only `buster-opt` compiles `src/buster/compiler/opt/{hoist,codegen}.c`, so only `buster-opt` (default
`sqlite3,shell` profile) is timed. The full verbatim report is in [opt/report.md](opt/report.md)
(manifest `81c4e65e70883cc5`, [opt/manifest](opt/manifest), [opt/machine](opt/machine),
[opt/placements.txt](opt/placements.txt), [opt/run.log](opt/run.log), and all 16 raw files in
[opt/raw/](opt/raw/)). `opt/run.log` has 0 busy-process or slow-settle warnings.

| Corpus | Mean head/base | Slowest placement | Main again | Main copies' spread |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3` | **0.9935** (-0.65%) | 0.9977 (8/8 placements < 1.0000) | 1.0001 | 0.67% |
| `shell` | **0.9987** (-0.13%) | 1.0014 | 0.9999 | 0.60% |

**Verdict:** PASS within the 1% gate (slowest placement `1.0014`; all 16 cells cleared on first pass in
13–15 rounds, 0 retests).

Commands used (with staged CI Clang 23.1.4 and pinned Wavefront inputs):

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-opt build/wf_bench --sweep build build/sweep-7230 /tmp/wf-all
build/wf_bench --sweep send build/sweep-7230 agy-7230 "PR #7245: opt/hoist affected-range rewrite (#7230)" https://github.com/buster14a/buster/pull/7245
build/wf_bench --sweep report build/sweep-7230
```

## Local row-copy and peak-RSS census (`x86-64-v3`, `-O2 --opt-strict --opt-verify`)

| Unit | Changed fns (in-place unguarded / guarded / shared / non-tail) | Moved rows (guards) | Base rows copied | New logical rows copied | New total row writes (incl. `tmp->dst`) | Base -> New arena retained | Base -> New `ru_maxrss` |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 144 (66 / 67 / 6 / 5) | 800 (103) | 79,439 | 5,547 (-93.0%) | 8,589 (-89.2%) | 5,655,072 -> 1,616,068 B | 46,532 -> 46,292 KiB |
| `shell.c` | 23 (13 / 9 / 0 / 1) | 166 (33) | 7,511 | 941 (-87.5%) | 1,547 (-79.4%) | 625,816 -> 150,308 B | 27,684 -> 27,608 KiB |
| Lua (34 units) | 24 (14 / 8 / 0 / 2) | 115 (12) | 4,641 | 1,058 (-77.2%) | 1,457 (-68.6%) | 459,744 -> 128,532 B | `lvm.c`: 16,436 -> 16,388 KiB |
