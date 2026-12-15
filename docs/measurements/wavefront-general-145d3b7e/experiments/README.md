# Development runs

These logs identify individual prototypes. The [main results](../README.md) use the
`final` compiler in [raw](../raw/). Intermediate results are useful for choosing
experiments. They use different repetition counts, code placements and sometimes
different bases. Compiler, binary and profiler hashes appear in
[the manifest](../raw/artifacts.final.txt). The [commands](../commands.txt)
identify the reference for each comparison. Failed comparisons are retained.

| Run suffix | Experiment and interpretation |
| --- | --- |
| [ref](gauge.ref.txt) | Early [f4fbca72](https://github.com/buster14a/buster/commit/f4fbca72ec81657793da8e592d0b7ad7c6b45787) reference, before the merge. The [sampling report](sample.ref.txt) points to the main lexer and lowering loops. The census command supplied an extra path, so its counts are excluded from the final analysis. |
| [calls](gsqlite.calls.txt) | Gather simple call arguments. Little movement on SQLite. |
| [members](gsqlite.members.txt) | Rejected after object differences. |
| [shapes](sql.shapes.txt) | Instrumentation to record [expression shapes](../shapes/) before changing dispatch. |
| [bolt](bench.bolt.txt) | Rearranged the earlier static compiler. The SQLite paired median was 0.38% slower. |
| [guard](grad.guard.txt) | Separate synthetic string boundaries. Warm RAD matched the cold reference. |
| [expr](gmacros_heavy.expr.txt), [debug](gmacros_heavy.debug.txt), [ring](gmacros_heavy.ring.txt) | Initial operand snapshots, diagnostic traces and references into the existing micro-op ring. |
| [compact](gmacros_heavy.compact.txt), [use](gmacros_heavy.use.txt), [replay](gmacros_heavy.replay.txt) | SIMD operand masks and checks of distinct bindings. The last variant added collision cases to the oracle. |
| [jump](gsqlite.jump.txt), [pm](gsqlite.pm.txt), [tiny](gsqlite.tiny.txt) | Statement dispatch table, preserve-most calling convention and smaller warm functions. None gave a consistent improvement. |
| [arrow](gsqlite.arrow.txt), [comma](gsqlite.comma.txt) | Speculative pointer loads and a shorter declaration delimiter path. |
| [prefix](musl.prefix.txt) | Linear lookup of matching include prefixes. |
| [defer](lua.defer.txt) | Delayed macro flattening changed Lua objects. Rejected before timing. |
| [pass](lua.pass.txt), [bucket](musl.bucket.txt) | SIMD checks during macro flattening, then indexed preamble lookup. |
| [fast](expr1.fast.txt) | [97f35259](https://github.com/buster14a/buster/commit/97f352591be510b0d3b90312a4cbd022509fab61), the complete implementation before limiting probes. Includes the original gate run and all 15 comparisons. |
| [backoff](expr1.backoff.txt), [seen](expr8.seen.txt) | Periodic sampling after misses and an admission filter on the first literal. The filter reduced gains on repeated expressions. |
| [bounded](static.bounded.txt), [bound](macros_heavy.bound.txt) | A compile error in the first attempt was fixed. Counting expired entries as replacements cut the gain on macro input. |
| [select](macros_heavy.select.txt) | Count live replacements only. The final campaign repeats this version with full checks and longer measurements. |

## Code placement experiment

The [training command](bolt-training.sh) used RAD radbin, Lua and the SQLite shell.
The [profile capture](sample.bolt.txt) used branch stacks. The host lacked a compatible
post-link tool, so the recorded perf streams were processed offline with BOLT 22.1.8
and [a local stream reader](bolt-reader.sh). The first [address extraction](decode.bolt.txt)
failed and [the retry](decode2.bolt.txt) provided the available fields.
The [conversion](conv.log) warns about low sample coverage and the [layout log](layout.log)
reports static library relocation limitations. This was an exploratory trial only.
The [compressed branch counts](branches.fdata.xz) are the text profile consumed by BOLT.
Full perf captures and executable files are excluded.

```sh
export PATH=$PWD/reader:$PATH; perf2bolt-22 --strict=false -p train.data pilot -o data.fdata >conv.log 2>&1
llvm-bolt-22 --strict=false pilot -o fast -data=data.fdata -reorder-blocks=ext-tsp -reorder-functions=cdsort -split-functions -split-all-cold -dyno-stats -update-debug-sections=false >layout.log 2>&1
```
