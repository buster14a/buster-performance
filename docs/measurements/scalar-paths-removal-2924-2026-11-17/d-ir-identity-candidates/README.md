# IR identity candidates on Zen 5

The baseline is Buster `0d70e015c`. The candidate constructs a bitset from the optimizer's existing identity descriptors and uses AVX-512 bit shuffle to test 64 opcodes together. A lane mask excludes opcodes above the bitset's range. [Baseline](https://github.com/buster14a/buster/tree/0d70e015c4e499a88c942d8fc73cbc2ebf795706) · [Issue #3445](https://github.com/buster14a/buster/issues/3445)

The Clang 23.1.4 harnesses compile at `-O3 -march=znver5` and use fenced TSC reads on CPU 2 of the Ryzen 7 9700X under `exclusive.sh`. Each cell checks both scans on the same inputs and times nine alternating pairs of 200,000 calls. The table counts median candidate-to-baseline ratios at or below 1.0. Widths 1 through 64 cover every call from the optimizer. Width zero also has a correctness check.

| Placement | Initial implementation | Adjusted load window | Adjusted window only at page edges | Submitted scan |
| --- | ---: | ---: | ---: | ---: |
| Aligned | 64/64 | 63/64 | 63/64 | 64/64 |
| Three bytes after an aligned start | 64/64 | 63/64 | 63/64 | 64/64 |
| Immediately before a protected page | 1/64 | 63/64 | 64/64 | 64/64 |

The initial masked load can extend across a protected page although the active bytes all lie before it. Width one at that boundary took 252.194 TSC ticks per call against 2.377 for the scalar scan. Moving the load so its last active byte ends the vector window removed that cost. The revised width-one results were 2.342 vs 2.143 ticks on aligned input, 3.035 vs 2.159 on the offset input, and 2.318 vs 2.159 at the protected boundary. All wider widths met the baseline in the revised comparison. The initial complete compiler passed 396,471 optimizer checks.

Using the adjusted window only near the page edge cleared all 64 protected widths. The two ordinary width-one ratios were 1.0074 and 1.0022. Wider ordinary widths met the baseline.

The submitted scan uses the invalid opcode already present in inactive lanes after the masked load. This removes a redundant mask operation. It met the scalar scan in all 192 cells. The highest median candidate-to-baseline ratio was 0.8801. The submitted source is `03c9256042c69ca9db5482ed075f732e43457060`. [PR #3778](https://github.com/buster14a/buster/pull/3778)

Each `identity-bench-vN.c` contains the baseline and one candidate. `rounds-vN.csv` records that exact pair. Placement 0 is aligned, 1 is offset three bytes, and 2 ends at a protected page. Copy the chosen harness to `identity-bench.c` before using the recorded `run-native.sh` commands. The native log archive preserves the host load observations and optimizer checks from the first and third candidates.

The submitted native compiler passed all 396,471 optimizer checks. The native scan harness also rejected three injected faults. They changed the highest accepted opcode, made the invalid opcode a candidate, and removed page-edge lane rebiasing. The mutation archive contains each changed harness and the run log.

## Complete Tier 1 compilations on the submitted revision

Five baseline/candidate pairs per mode and corpus compiled 34 Lua 5.4.8 files, SQLite's amalgamation and 1,336 musl files with `-g -c --lanes 1`. A pair completed only after both commands had produced the expected object count and matching SHA-256 manifests, stdout and stderr. `perf stat` recorded userspace cycles and instructions. The paired medians below compare the submitted source with its direct parent.

| Tier 1 passes | Corpus | Cycles | Instructions |
| --- | --- | ---: | ---: |
| Default | Lua | −0.463% | −0.039% |
| Default | SQLite | −0.095% | −0.044% |
| Default | musl | −0.222% | −0.017% |
| All | Lua | −0.280% | −0.023% |
| All | SQLite | −0.099% | −0.026% |
| All | musl | −0.745% | −0.016% |

`whole-compiler.tar.gz` contains the raw counters, object manifests, compiler streams, CPU-load observations, runner and result summarizer. All 2,742 objects and both compiler streams matched in each paired round.
