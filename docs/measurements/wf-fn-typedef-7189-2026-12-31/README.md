# Block declarations through function typedefs

[PR #7215](https://github.com/buster14a/buster/pull/7215) fixes [#7189](https://github.com/buster14a/buster/issues/7189)
in B1. Only `buster-opt` compiles the changed implementation. The tests cover the two C90 dialects, conversions,
scope restoration, a function designator and the rejection of incompatible declarations.

| Revision | Commit | Tree |
| --- | --- | --- |
| Merge base | `f52284f6477a5f5e152c898d10e7bf29f80410f1` | `ee0e46f44f4734fb1315e51768bea11fe3b11a1f` |
| [Reviewed head](https://github.com/buster14a/buster/pull/7215#issuecomment-8268157192) | `568b888390cff6a3113e5a4d90513ba392dd3518` | `72e9de5e502e42066eb3868609298cf12bf44b24` |

## Compiler throughput

The [report](opt/report.md) compares `buster-opt -O2` on SQLite and its shell on the Ryzen 7 9700X.
The drivers use Clang 23.1.4 and each revision's release flags. The default profile tests eight code placements
with alternating sets of four copies per build. The [manifest](opt/manifest), [host](opt/machine),
[placements](opt/placements.txt) and [raw samples](opt/raw/) accompany the report.

The slowest SQLite placement was 1.0037× the base time. The slowest shell placement was 1.0071×.
Both pass the 1% gate. Replaying the completed comparison produced the same report byte for byte.

The placement log includes two warnings about starting a cleanup watcher. Both mode checks finished
and removed their temporary directories on normal exit.

## Runtime profile

The [object comparison](runtime/objects.txt) covers speedtest1, the SQLite amalgamation, all 34 Lua sources
and radbin with both `-O2` and `-O2 --wf-opt`. All 148 compilations succeeded. All 74 object pairs matched byte
for byte, satisfying the `same-objects` profile. The timing tool names its optimizer builds `buster-cc` and
checks the driver mode before measuring. The comparison uses the two zero-padding builds.

## Reproduction

Use the [Wavefront inputs](https://github.com/buster14a/buster/blob/568b888390/docs/commands/wavefront.md#wf_gates)
and [SQLite 3.53.2 speedtest1.c](https://github.com/sqlite/sqlite/blob/version-3.53.2/test/speedtest1.c).
Set `INPUTS` to the input directory and `RECORD` to this directory. The [script](runtime/object-check.sh)
uses `pkg-config` for the FreeType headers. The hash list in `runtime/objects.txt` starts with both binaries
and the additional SQLite source.

```sh
clang -O2 src/buster/tools/dev/bench.c -o build/wf_bench -lm
BUSTER_SWEEP_DRIVER=buster-opt BUSTER_TOOLCHAIN=path build/wf_bench --sweep build build/sweep-7189 "$INPUTS"
build/wf_bench --sweep send build/sweep-7189 OWNER TITLE LINK
build/wf_bench --sweep report build/sweep-7189
bash "$RECORD/runtime/object-check.sh" build/sweep-7189/base/p0/buster-cc build/sweep-7189/head/p0/buster-cc "$INPUTS" speedtest1.c
```
