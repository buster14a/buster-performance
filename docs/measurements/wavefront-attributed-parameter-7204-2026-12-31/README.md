# Attributed parameters in deferred prototypes

[PR #7207](https://github.com/buster14a/buster/pull/7207) fixes [#7204](https://github.com/buster14a/buster/issues/7204) by letting the compiler read an attributed declarator while the typedefs at the prototype are still in scope. These comparisons use the [reviewed head](https://github.com/buster14a/buster/pull/7207#issuecomment-8257195751) and its merge base with main.

| Revision | Commit | Tree |
| --- | --- | --- |
| Merge base | `f76995792952c7bd3fd0cc9cb8de23e4b2696b4f` | `8e811fec6081b02467a15d47551ef4e7b330094e` |
| PR head | `d3f1ffd62af00e0f6c755a19788ea8ac827d2d9c` | `638c2d3d7b196649e391be1ed5d76b14e36eb2af` |

## Optimizer output

The [runtime comparison](runtime/objects.txt) found **74 identical object pairs and no differences**. Each build compiled SQLite 3.53.2 and its speedtest1, radbin, and 34 Lua sources with `-O2` and again with `-O2 --wf-opt`. All 148 invocations succeeded. The `runtime` profile is `same-objects`.

I used [samerun.sh](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) with the two p0 binaries from the optimizer sweep. The sweep names every driver `buster-cc` and checks its mode before timing. The inputs came from `build/fetch-pinned wavefront`, plus SQLite's [speedtest1.c](https://github.com/sqlite/sqlite/blob/ccc132c5be20ab5c755c97a08d06b1b592fef330/test/speedtest1.c). [SHA-256 hashes](runtime/inputs.sha256) identify the script, the extra input and the drivers.

```sh
bash samerun.sh "$OPT/base/p0/buster-cc" "$OPT/head/p0/buster-cc" "$INPUTS" "$SPEEDTEST1"
```

## Compiler timings

The change is in the shared declarator code. Both C drivers use the default profile for this local change to prototype checking. The C++ driver uses its full headers profile. The builds used the project's pinned Clang 23.1.4 and each revision's release flags.

I used `wf_bench --sweep build`, `send` and `report` for each driver. The Ryzen 7 9700X ran the interleaved comparisons on CPU 2 under the exclusive lock. Each workload has eight placements and four copies of each build. The gate uses the slowest placement, with eight copies per build for any retest above 1.01. Each directory includes the full report, manifest, machine name and raw samples with receipts.

All 40 comparisons passed the 1% gate on the first pass. The reported ratios divide the time at the PR head by the time at the merge base. The last two columns give the mean and maximum across the eight placements.

| Driver | Workload | Manifest | Mean | Slowest |
| --- | --- | --- | --- | --- |
| [buster-cc](cc/report.md) | SQLite | [a10727c9a2c8e956](cc/manifest) | 1.0004 | 1.0021 |
| buster-cc | shell | [a10727c9a2c8e956](cc/manifest) | 0.9995 | 1.0026 |
| [buster-opt -O2](opt/report.md) | SQLite | [4cdda97cdd34b86e](opt/manifest) | 0.9998 | 1.0025 |
| buster-opt -O2 | shell | [4cdda97cdd34b86e](opt/manifest) | 1.0004 | 1.0032 |
| [buster-cxx](cxx/report.md) | headers | [1c6b4e5cce7c508a](cxx/manifest) | 0.9998 | 1.0026 |
