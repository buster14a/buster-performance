# Deferred declarations and callback types

[PR #7175](https://github.com/buster14a/buster/pull/7175) changes how Buster looks up file-scope names when reading a function after its definition. This record compares the [reviewed revision](https://github.com/buster14a/buster/pull/7175#issuecomment-8258794818) with its merge base.

| Revision | Commit | Tree |
| --- | --- | --- |
| Merge base | `c9adeb9f2c1f3def845899feedc1a13e6240c6c9` | `402506a04786e410a07c3542674b1b97892f545f` |
| PR head | `ac52e07e3a4cff538533e79e7edf77ee4217f731` | `9f3844b542658e6712a9702e11cccdbb8092f9b1` |

## Optimizer output

All [74 object pairs](runtime/objects.txt) were byte-identical. Both builds compiled SQLite 3.53.2, speedtest1, radbin and 34 Lua sources at `-O2` and again at `-O2 --wf-opt`. All 148 invocations succeeded. This satisfies the `same-objects` runtime profile.

The [script](../../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) used the optimizer sweep's p0 binaries, both named `buster-cc` by the harness. Inputs came from `fetch-pinned wavefront` and SQLite's [speedtest1.c](https://github.com/sqlite/sqlite/blob/ccc132c5be20ab5c755c97a08d06b1b592fef330/test/speedtest1.c). The [hash list](runtime/inputs.sha256) identifies both binaries, the script and the additional source.

```sh
bash samerun.sh build/sweep-opt/base/p0/buster-cc build/sweep-opt/head/p0/buster-cc "$INPUTS" "$SPEEDTEST1"
```

## Compiler timings

Each revision used its own release flags and the pinned Clang 23.1.4. The three `wf_bench --sweep` runs used the full profiles on the shared Ryzen 7 9700X under its exclusive lock. Each workload has eight code placements. The harness interleaves base and head runs, compares four copies per build and retests any placement above 1.01 with eight copies. Each ratio divides the time at the PR head by the time at the merge base. The slowest placement determines the result for each workload. The linked reports include the controls and individual measurements.

All 17 workloads passed the 1% gate, including five retested placements. The slowest ratio was 1.0091 for `buster-cc` on `lnk`. Its mean over the eight placements was 1.0074. The highest ratios for `buster-opt` and `buster-cxx` were 1.0088 on `radbin` and 1.0064 on `headers`, respectively.

| Driver | Corpus | Mean | Slowest | Retested placements |
| --- | --- | ---: | ---: | ---: |
| [buster-cc](cc/report.md) | sqlite3 | 1.0048 | 1.0066 | 1 |
| [buster-cc](cc/report.md) | shell | 1.0026 | 1.0057 | 0 |
| [buster-cc](cc/report.md) | lua33 | 1.0034 | 1.0062 | 0 |
| [buster-cc](cc/report.md) | musl1336 | 1.0049 | 1.0083 | 1 |
| [buster-cc](cc/report.md) | ctest220 | 0.9914 | 0.9933 | 0 |
| [buster-cc](cc/report.md) | raddbg | 1.0007 | 1.0024 | 0 |
| [buster-cc](cc/report.md) | radbin | 1.0019 | 1.0052 | 0 |
| [buster-cc](cc/report.md) | lnk | 1.0074 | 1.0091 | 1 |
| [buster-opt](opt/report.md) | sqlite3 | 0.9998 | 1.0080 | 1 |
| [buster-opt](opt/report.md) | shell | 1.0006 | 1.0052 | 0 |
| [buster-opt](opt/report.md) | lua33 | 1.0002 | 1.0044 | 0 |
| [buster-opt](opt/report.md) | musl1336 | 1.0030 | 1.0084 | 1 |
| [buster-opt](opt/report.md) | ctest220 | 1.0008 | 1.0056 | 0 |
| [buster-opt](opt/report.md) | raddbg | 1.0037 | 1.0085 | 0 |
| [buster-opt](opt/report.md) | radbin | 1.0027 | 1.0088 | 0 |
| [buster-opt](opt/report.md) | lnk | 1.0017 | 1.0069 | 0 |
| [buster-cxx](cxx/report.md) | headers | 1.0006 | 1.0064 | 0 |
