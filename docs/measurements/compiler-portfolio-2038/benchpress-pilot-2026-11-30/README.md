# Benchpress compiler portfolio pilot, 30 November 2026

All 38 blocks of [portfolio v1](../v1/README.md) completed on Benchpress. The
Release build at Buster `eaa582836e416131a497c6e52f9a14d1ff5a9713` used
`znver5` and Clang 23.1.4. Qualification ran the independent oracle and
compared output hashes on one core and the requested core set before timing.
The single build supplies descriptive measurements and within-block spread.
[Build and input identities](raw/build.txt) · [Output checks](raw/output-checks.tsv)

## Cost under the shared lock

Each row of [blocks.tsv](raw/blocks.tsv) is one separate acquisition. The
in-lock interval starts when the pilot enters after acquisition and ends when
its command returns. The outer interval covers the complete `exclusive.sh`
call, including the wait and wrapper overhead. Preparation and the compiler
build are outside these totals.

| Profile | Blocks | In-lock command time | Elapsed including lock wait |
| --- | ---: | ---: | ---: |
| Nightly | 25 | 55.288 s | 1,052.822 s |
| Targeted warm and cold | 5 | 22.693 s | 286.758 s |
| Instruction diagnostic | 4 | 2.182 s | 164.461 s |
| Aggregate memory diagnostic | 4 | 2.004 s | 76.778 s |
| Total | 38 | 82.167 s | 1,580.819 s |

| Case | Profile | Physical core counts | Total in-lock command time |
| --- | --- | --- | ---: |
| Startup | Nightly | 1 | 0.313 s |
| Header preprocessing | Nightly | 1 | 0.321 s |
| Header checking | Nightly | 1 | 0.349 s |
| Many units | Nightly | 1, 2, 4, 8 | 1.764 s |
| SQLite object | Nightly | 1, 2, 4, 8 | 16.914 s |
| SQLite debug object | Nightly | 1, 2, 4, 8 | 19.890 s |
| musl objects | Nightly | 1, 2, 4, 8 | 3.773 s |
| Buster checking | Nightly | 1 | 0.509 s |
| Skewed units | Nightly | 1, 2, 4, 8 | 11.177 s |
| Strict Tier 1 object | Nightly | 1 | 0.279 s |
| SQLite shell | Targeted | 1, 2, 4, 8 | 22.393 s |
| Cold runtime | Targeted | 1 | 0.301 s |
| Many units | Instruction diagnostic | 1, 2, 4, 8 | 2.182 s |
| Many units | Aggregate memory diagnostic | 1, 2, 4, 8 | 2.004 s |

The longest in-lock command in the nightly profile was SQLite debug on eight
cores at 5.082 s. Use the per-block costs to size resumable jobs. The 55.288 s
is the observed benchmark command cost for one pilot. Nightly dispatch,
runner setup and shared-lock contention also need budget.
[Per-case and per-core costs](raw/blocks.tsv)

## Per-case results

The primary observations have one warmup and one measured invocation per
round, for nine rounds. The cold runtime case contributes five cold-snapshot
observations. CPU sets add one thread per physical core in the order
`2,0,1,3,4,5,6,7`. CPU 2's sibling was offline, while the other siblings
remained online and outside the process affinity. The receipts preserve the
topology, affinities, governors, page policy and load.
[Observations](raw/observations.tsv) · [Host receipts](raw/host-receipts.txt)

The many-unit link completed 65 units on every core count. Its settled
latency rose across the four primary measurements in this pilot. The
separate instruction run at four cores had a large spread. These samples
describe one executable on one host and supply no base/candidate verdict.

| Physical cores | Settled latency, median (range) | Throughput, median (units/s) | Instructions, median (millions) | Aggregate memory peak (bytes) |
| ---: | ---: | ---: | ---: | ---: |
| 1 | 4.808 ms (4.669–6.682) | 13,519 | 38.6 | 33,239,040 |
| 2 | 5.880 ms (5.651–6.306) | 11,054 | 43.8 | 49,729,536 |
| 4 | 7.059 ms (6.936–9.490) | 9,208 | 278.9 | 80,211,968 |
| 8 | 13.429 ms (11.017–19.170) | 4,840 | 118.2 | 137,719,808 |

The latency and throughput columns come from the uninstrumented nightly
blocks. The instruction count includes user and kernel instructions in the
process tree. Aggregate peak memory comes from a separate delegated cgroup
that includes the probe, descendants and charged file cache.
[All metric ranges by case and core count](raw/summaries.tsv) · [Memory receipts](raw/memory.tsv)

The [pilot driver](raw/pilot.sh) reproduces the case order and lock
acquisitions. The native archive includes the qualifications, captures and
diagnostic receipts for the four profiles. Automation uses the bounded
execution and author-request contracts in
[buster#2036](https://github.com/buster14a/buster/issues/2036) and
[buster#1432](https://github.com/buster14a/buster/issues/1432).
