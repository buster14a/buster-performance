# Bitwise atomics on char

[PR #7211](https://github.com/buster14a/buster/pull/7211) fixes [#7184](https://github.com/buster14a/buster/issues/7184).
Bitwise atomics now convert the operand to signed char when the destination type word is zero.
An under-aligned compare-exchange still passes its expected-value pointer intact.

| Revision | Commit | Tree |
| --- | --- | --- |
| Main | `f52284f6477a5f5e152c898d10e7bf29f80410f1` | `ee0e46f44f4734fb1315e51768bea11fe3b11a1f` |
| [Reviewed head](https://github.com/buster14a/buster/pull/7211#issuecomment-8267563961) | `7e25be32eb917d3e3e140e0ab957dbaf8658cc19` | `497619aaf05dee84bc045166265e3c29b429d934` |

## Generated objects

All [74 object pairs](runtime/objects.txt) were byte-identical. Both builds of `buster-opt` compiled the SQLite 3.53.2
amalgamation and speedtest1, 34 Lua sources and radbin at `-O2` and again at `-O2 --wf-opt`. All 148 compilations
exited successfully. This meets the `same-objects` condition for the runtime profile.

I used [samerun.sh](../wavefront-vector-size-places-5573-2026-12-28/runtime/samerun.sh) with
[SQLite's speedtest1.c](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c) and the two
zero-padding optimizer builds. The timing tool names all drivers `buster-cc` and verifies the mode of each build.
[Input hashes](runtime/inputs.sha256) identify the script, the extra source and both executables.

```sh
bash samerun.sh sweep-opt/base/p0/buster-cc sweep-opt/head/p0/buster-cc "$INPUTS" speedtest1.c
```

## Compiler timings

This change affects one conversion in shared lowering. The two C drivers use the default profile on SQLite and
its shell. The C++ driver uses the full headers profile. There are no changes to the linker or build structure.
The sweep builds use pinned Clang 23.1.4 and each revision's release flags for Zen 5. The AMD Ryzen 7 9700X
runs main and head at eight placements with alternating sets, four fresh copies per build and up to 25 rounds.
The [timing rule](https://github.com/buster14a/buster/blob/7e25be32eb917d3e3e140e0ab957dbaf8658cc19/docs/commands/wavefront-timing.md#when)
requires a retest at any placement above 1.01, with eight copies per build and all 25 rounds. The final unrounded
ratio at each placement determines the result.

All 40 placements passed on the first run. The largest head/main ratio was 1.0090 for `buster-cc` on SQLite
at 2,640 bytes of padding. The table shows wall time ratios, with a second run of main as a control and the
spread across main’s copies. The linked reports show every placement and its round count.

| Driver | Corpus | Mean | Slowest | Main again | Main spread |
| --- | --- | ---: | ---: | ---: | ---: |
| [`buster-cc`](cc/report.md) | sqlite3 | 1.0013 | 1.0090 | 0.9988 | 0.98% |
| [`buster-cc`](cc/report.md) | shell | 0.9996 | 1.0023 | 1.0002 | 0.97% |
| [`buster-opt`](opt/report.md) | sqlite3 | 1.0005 | 1.0035 | 1.0000 | 0.61% |
| [`buster-opt`](opt/report.md) | shell | 1.0003 | 1.0028 | 1.0002 | 0.71% |
| [`buster-cxx`](cxx/report.md) | headers | 1.0001 | 1.0039 | 0.9994 | 0.84% |

The checked functions had matching page offsets between revisions for [`buster-cc`](cc/placements.txt)
and [`buster-opt`](opt/placements.txt). Some [C++ offsets](cxx/placements.txt) changed, so the C++ result includes
layout effects. Each directory includes the manifest and original samples with their completion records.

I prepared the corpora with `build/fetch-pinned wavefront "$INPUTS"` and used the compiler from the project toolchain.
For each driver I ran the following commands at the PR head, with `DRIVER` set to `cc`, `opt` or `cxx`. The timing tool
takes the machine lock. The report reads the results once the remote run finishes.

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER="buster-$DRIVER" BUSTER_SWEEP_BASE=f52284f6477a5f5e152c898d10e7bf29f80410f1 \
  build/wf_bench --sweep build "sweep-$DRIVER" "$INPUTS" 7e25be32eb917d3e3e140e0ab957dbaf8658cc19
build/wf_bench --sweep send "sweep-$DRIVER" "codex-7184-$DRIVER" \
  "Wavefront bitwise char atomics (#7184) on buster-$DRIVER" https://github.com/buster14a/buster/pull/7211
build/wf_bench --sweep report "sweep-$DRIVER"
```
