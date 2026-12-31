# Bare builtin names in C expressions

[PR #7213](https://github.com/buster14a/buster/pull/7213) adds diagnostics for the 14 builtins in [#7185](https://github.com/buster14a/buster/issues/7185). The change is confined to the readers of builtin expressions. The preprocessor, lexer, linker and build configuration are unchanged.

| Tested revision | Commit | Tree |
| --- | --- | --- |
| Base | `f52284f6477a5f5e152c898d10e7bf29f80410f1` | `ee0e46f44f4734fb1315e51768bea11fe3b11a1f` |
| [Reviewed head](https://github.com/buster14a/buster/pull/7213#issuecomment-8267978991) | `781cb14f4731cefa0b5438980f43d503010f2fae` | `3811b6caf3981a73c42cda8398527de3718affd0` |

## Optimized objects

All [74 pairs](runtime/objects.txt) matched byte for byte. Both zero-padding builds of `buster-opt` compiled the SQLite 3.53.2 amalgamation and speedtest1, 34 Lua 5.4.8 units and RAD's radbin with `-O2` and with `-O2 --wf-opt`. All 148 compilations exited 0. This qualifies for the `same-objects` runtime profile. No generated program timings were needed.

I used [samerun.sh](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) from buster-performance commit `56660d12bb31a9cc834368b7c3b4ec56000f3532`. The [input hashes](runtime/inputs.sha256) identify the script relative to that checkout, the two drivers and speedtest1.c relative to the sweep directory's parent, and the other units relative to the pinned inputs. The timing tool names every driver `buster-cc` and checks its actual mode.

## Compile time

The default C profile covers SQLite and its shell for this change in shared lowering. C++ uses its full headers profile. The builds used Clang 23.1.4 (`7a941dfb2877a0b8cf30323fefa85ad019e0b0f5`) and each revision's release flags. The sweeps ran on the shared AMD Ryzen 7 9700X under the host lock. At each of eight code placements, `wf_bench` alternates the order of the two sets of four, with four copies of each build. It measures the second consecutive execution of each copy. The [timing guide](https://github.com/buster14a/buster/blob/781cb14f4/docs/commands/wavefront-timing.md#when) defines when a cell can stop before 25 rounds. A ratio above 1.01 requires a retest at that placement with eight copies of each build and all 25 rounds.

All 40 placements passed on the first attempt. The largest measured head/base wall time ratio was 1.0042 for `buster-opt` on SQLite with 2,112 bytes of padding. The reports give every ratio and round count. The base control compares two runs of the base. The last column shows variation among its copies.

| Driver | Corpus | Mean | Slowest | Base again | Base spread |
| --- | --- | ---: | ---: | ---: | ---: |
| [`buster-cc`](cc/report.md) | sqlite3 | 0.9980 | 1.0007 | 1.0005 | 0.81% |
| [`buster-cc`](cc/report.md) | shell | 0.9987 | 1.0025 | 1.0007 | 1.24% |
| [`buster-opt`](opt/report.md) | sqlite3 | 1.0008 | 1.0042 | 0.9994 | 1.25% |
| [`buster-opt`](opt/report.md) | shell | 1.0000 | 1.0030 | 1.0002 | 0.84% |
| [`buster-cxx`](cxx/report.md) | headers | 0.9977 | 0.9996 | 1.0022 | 1.65% |

The placement checks found distinct page offsets at every pad for each monitored function. Some offsets differed between revisions for all three drivers, so the results include layout effects. See the [C](cc/placements.txt), [optimizer](opt/placements.txt) and [C++](cxx/placements.txt) build logs. Each report has its manifest, machine name and raw samples in the same directory.

## Reproduction

Run in the Buster checkout at the tested head with the pinned toolchain on PATH. Set `PERFORMANCE` to the performance checkout and `INPUTS` to a new directory. The host needs Clang's resource headers and RAD's system headers as described in the Wavefront guide. SQLite supplies [the extra source](https://www.sqlite.org/2026/sqlite-src-3530200.zip) separately.

```sh
clang -O2 src/buster/tools/ci/fetch-pinned.c -o build/fetch-pinned
build/fetch-pinned wavefront "$INPUTS"
clang -O2 -Wall -Wextra -Werror src/buster/tools/dev/bench.c -o build/wf_bench -lm
curl -fsSL https://www.sqlite.org/2026/sqlite-src-3530200.zip -o sqlite-src-3530200.zip
unzip -p sqlite-src-3530200.zip sqlite-src-3530200/test/speedtest1.c > speedtest1.c
```

For each of `opt`, `cc` and `cxx`, set `d` accordingly. The `send` command starts the lock-managed comparison. Run `report` once the remote comparison finishes.

```sh
BUSTER_SWEEP_DRIVER="buster-$d" BUSTER_SWEEP_BASE=f52284f6477a5f5e152c898d10e7bf29f80410f1 \
  build/wf_bench --sweep build "sweep-$d" "$INPUTS" 781cb14f4731cefa0b5438980f43d503010f2fae
build/wf_bench --sweep send "sweep-$d" "codex-7185-$d" \
  "Wavefront bare builtins 7185 buster-$d" https://github.com/buster14a/buster/pull/7213
build/wf_bench --sweep report "sweep-$d"
```

To compare the optimized objects, run once after the `opt` build.

```sh
bash "$PERFORMANCE/docs/measurements/wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh" \
  sweep-opt/base/p0/buster-cc sweep-opt/head/p0/buster-cc "$INPUTS" speedtest1.c
```
