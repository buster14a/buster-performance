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

## Verified optimizer pipeline by IR size

Both builds received the same per-function TSC probe and reproduced identical objects and streams in five alternating pairs per mode and corpus. For each bin the ratios compare summed corpus ticks. Ratios below 1 indicate improvements.

| IR instructions | Default pipeline | Default identity pass | All-pass pipeline | All-pass identity pass |
| --- | ---: | ---: | ---: | ---: |
| 0–31 | 0.9893 | 0.7142 | 1.0093 | 0.7138 |
| 32–127 | 0.9898 | 0.7138 | 1.0033 | 0.7325 |
| 128–511 | 0.9966 | 0.7441 | 1.0059 | 0.7630 |
| 512–2,047 | 0.9986 | 0.7589 | 1.0002 | 0.7899 |
| 2,048–8,191 | 0.9979 | 0.7693 | 0.9961 | 0.7990 |
| 8,192 and above | 0.9993 | 0.7811 | 0.9941 | 0.8258 |

The identity pass improved in every bin. Four all-pass pipeline medians exceeded the parent. The archive contains the probe, raw samples, object manifests and summary.

## All-pass repeat with an identical-binary control

Each control pair ran the parent probe on both sides. The repeat ran the original parent and candidate probes. The complete compiler outputs matched throughout. The table reports ratios of summed pipeline ticks, with the same six bins and five paired rounds.

| IR instructions | Parent against itself | Candidate repeat |
| --- | ---: | ---: |
| 0–31 | 1.0044 | 1.0110 |
| 32–127 | 1.0016 | 1.0076 |
| 128–511 | 1.0037 | 1.0071 |
| 512–2,047 | 1.0026 | 1.0011 |
| 2,048–8,191 | 1.0122 | 0.9973 |
| 8,192 and above | 1.0003 | 0.9968 |

The small-bin pipeline difference repeated. The identity pass itself still improved in every bin.

The placement experiment moves identities out of line and aligns the memory
pass. Across five rounds all six isolated identity bins improved, and five
of the all-pass pipeline bins were faster. The 0–31 instruction bin still
took 1.0094 times the baseline median, compared with the earlier same-binary
control of 1.0044. The experiment did not clear the pipeline gate.

The next version removes opcodes whose lattice state is already constant
from each candidate packet, before reading their types or block numbers.
The experiment reproduced every object and both streams across five
all-pass runs. Median pipeline ratios by increasing size were 0.9783,
0.9869, 0.9963, 0.9995, 0.9868 and 0.9946. The largest bins showed wide
round-to-round variation, recorded in the raw samples. The same source
change is submitted as `510e6badfa300bf4e1f21b8c7cfe2aafcefab16c`.
Default-pass instrumentation and exact ordinary compiler checks follow.

The submitted revision passed all 396,471 optimizer checks and hosted CI.
Three ordinary paired rounds matched all 2,742 objects and output streams
and reduced median cycles on each corpus and pass mode, by 0.220% to 0.580%.
The instrumented default pipeline had two median ratios above one in the
first pass, 1.0036 for 32–127 instructions and 1.0021 for 512–2,047. The
repeat reduced those to 1.0005 and 0.9980. The same-binary ratios were
0.9984 and 0.9982. The remaining 32–127 result still exceeds baseline,
so this revision did not clear the strict per-size pipeline gate.

The subsequent revision reads the populated forwarding entries in AVX-512
packets. Compressing a chain preserves which entries are defined, so the
same entries are visited in the same order. The exact submission is
`98afe54bdc547c65a3e2a23b57eab1c5f892092b`. It passed all 396,471 native
optimizer checks. Every object and both streams matched in three paired
rounds across the six workloads. Every ordinary cycle count improved,
and median improvements ranged from 0.070% to 0.378%.

The instrumented source comparison cleared all six pipeline size bins
in each mode. Default medians by increasing size were 0.9941, 0.9830,
0.9857, 0.9830, 0.9939 and 0.9922. All-pass medians were 0.9819, 0.9835,
0.9875, 0.9848, 0.9890 and 0.9994. The last all-pass bin contains six
functions and had considerable variability across rounds. All compared
pipeline rows and compiler outputs matched.
