# Wavefront: the source arena's page policy across a warm reset, main against the fix (buster#5709)

[buster#5713](https://github.com/buster14a/buster/pull/5713) re-applies `MADV_NOHUGEPAGE` to the source range after
`wf_unmap_source` remaps it ([buster#5709](https://github.com/buster14a/buster/issues/5709)). This record compares
buster `main` at `da64b940` (base) with the pull request's head `b58eadf3` on the 9700X, each built from its own
tree with the same lines, and runs `wf_gates` on the head. The defect and its same-executable A/B are in
[wavefront-5268-eight-workers-2026-12-21](../wavefront-5268-eight-workers-2026-12-21/README.md), section 4.2.

## Result

A warm engine compiling `sqlite3.c` (`buster-wf --bench-warm 300`, objects on `/dev/shm`, transparent huge pages
`always`), per compile, four rounds, medians. The control is a second copy of base's executable.

| | base | head | control | head to base |
| --- | ---: | ---: | ---: | ---: |
| **One worker**, ms | 8.302 | 8.287 | 8.303 | 0.998 |
| user + kernel cycles (M) | 44.75 + 1.28 | 44.71 + 1.21 | 44.68 + 1.28 | |
| MB/s | 1,145.2 | 1,147.2 | 1,145.0 | 1.002 |
| **Eight workers**, ms | 11.445 | 11.028 | 11.440 | 0.964 |
| user + kernel cycles (M) | 49.97 + 6.76 | 49.75 + 4.71 | 50.28 + 6.81 | −2.27 M |
| read stage, ms | 0.796 | 0.382 | 0.812 | |
| memory read + written, MB | 14.97 + 9.27 | 12.75 + 6.94 | 15.27 + 9.47 | −4.55 MB |
| memory bus utilization | 20.3% | 17.1% | 20.7% | |
| L2 fills from memory | 210,049 | 178,541 | 215,676 | |
| page faults | 172.0 | 201.1 | 172.6 | +29.1 |
| GHz, package W | 4.949, 87.7 | 4.934, 87.8 | 4.977, 87.8 | |
| MB/s (the four rounds) | 6,646 (6,651 6,630 6,636 6,666) | 6,897 (6,885 6,884 6,909 6,909) | 6,648 (6,647 6,602 6,661 6,684) | 1.038 |
| **Eight to one**, time | 5.80× | 6.01× | 5.81× | |
| cycles | 6.49× | 6.75× | 6.44× | |

- User instructions are 103.310 M a compile in every cohort, and every object is the same (see "Checks").
- The eight-worker rounds do not overlap: head's slowest round (6,884 MB/s) is above base's and the control's
  fastest (6,666 and 6,684).
- Head takes more page faults a compile, 15 more alone and 29 more at eight: 4 KiB faults in the range that one
  2 MiB fault covered.
- **Cold compile, a process a compile** (`wf_bench --pair`, static `buster-wf-cc`, 31 rounds, CPU 2): head is 0.9969
  of base after itself and 0.9967 after the other (8.786 against 8.813 ms). The control pair, two copies of base's
  executable in the same two positions, reads 0.9963 and 0.9964: the second position is 0.3% to 0.4% faster by itself,
  so the cold compile does not change, as expected of a path that runs after a unit and before the next.

## Gates

`wf_gates` of the head's tree (`tools/wavefront/wf_gates.c`, built with the 9700X job's clang), one gate a hold,
with the inputs `tools/ci/fetch-wavefront.sh` stages as the 9700X campaign's step does (`raw/gates2/GATE.txt`, each
ending in its own exit line):

| gate | result | what it reports |
| --- | --- | --- |
| `build` | PASS | the four executables build; no `qemu-x86_64` on the host, so no start was run without AVX-512 |
| `self` | PASS | `--test` and the preamble, value, conditional, pragma, include, driver and optimizer fixtures |
| `tile` | PASS | tile-target invariance |
| `ctest` | PASS | c-testsuite 220/220, single = batch, link and run = expected |
| `sqlite` | PASS | sys0 and cli14 byte-equal to clang `-O0` |
| `lua` | PASS | 33 units, batch = single, 3 link orders, 5 scripts |
| `musl` | PASS | 1,336/1,336 compiled, batch = single on 67 sampled, run set |
| `rad` | PASS | 5/5 unity builds, 8/8 official tests |
| `san` | PASS | ASan+UBSan, LeakSanitizer and the label check clean |

A first pass without `--inputs` (`raw/gates/`) passed `build`, `self`, `sqlite` and `musl` and stopped in `tile`,
`ctest`, `lua`, `rad` and `san` on `missing input`: the tool's default paths for the c-testsuite, Lua and the RAD
Debugger no longer exist on the host. Those five say nothing about the change; the second pass replaces them.

## Checks

- Every cohort's runs exited 0 (`tables/fix-basic.tsv`, `failed` 0 in 6 cohorts, 108 processes of 301 compiles) and
  each round wrote its `.done`, which `fixab.sh` writes only when every cohort succeeded; no stray process above 50%
  of a CPU before or after any cohort (`strays` 0).
- The 108 objects of the warm rounds and the four of the pairs all hash to
  `4bc9089212ac7ebf06a4c6b4caed647f91bf6f4812b5d51147c1e1ae6ae902b6` (`raw/fix-basic/r*/objects.txt`,
  `raw/pair/*.txt`).
- `tables/` reproduces from `raw/`: `python3 scripts/reduce.py raw tables`.
- **`scripts/queue.sh`'s log is not a check.** Its `exit N` lines print the status of the `date` in the same `echo`,
  always 0, not the command's (`host/all.log` shows `exit 0` for the five gates that stopped). `scripts/queue2.sh`,
  which ran the second gate pass, logs the command's. The same script ran the eight-workers record's queues; its
  runs are checked there by the same `.done` files and `failed` columns, not by its queue logs.

## Setup

- Ryzen 7 9700X (`benchpress`), every run inside one hold of the shared lock (`scripts/lock.sh`);
  `raw/*/hold.txt` lists the busiest processes before and after each hold. SMT is on, with CPU 10, CPU 2's sibling,
  offline: the holds list processes on CPUs 8 to 15 but 10, and the cohorts' CPUs 0 to 7 are one thread of each core.
  (This line said "SMT off" until the header-remap record found otherwise; no figure depends on it.)
- Base and head are `git archive`s of `da64b94016ebf1955bc159c2084f91431dac440a` and
  `b58eadf3bc020156f34ef377dc6c32bbf73bd691`, built by `scripts/build.sh` with the 9700X job's clang 23.1.4
  (`host/toolchain.txt`): `buster-wf` at `-O3 -g -march=znver5` and static `buster-wf-cc`, the guide's lines.
  `host/SHA256SUMS.bin` has the executables' hashes; the control's are base's.
- `scripts/fixab.sh ROUND basic 300` runs six cohorts a round (base, head, control; one worker on CPU 2 and eight),
  their order rotated by round, under the cohort runner and counters of the eight-workers record: `build.sh tools`
  builds that record's `scripts/tools/allcore.c` and `thpoff.c`, byte for byte, which are not copied here.
  `scripts/pair.sh` runs the cold pairs, `scripts/gate.sh` and `scripts/gate2.sh` the gates, `scripts/inputs.sh`
  stages the gates' inputs; `scripts/all.q` and `scripts/gates2.q` are the queues, `host/all.log` and
  `host/gates2.log` their logs.

## Limits

- One unit, eight workers in phase, the test driver: the eight-workers record's limits apply.
- The remap of the header range above `src_map_limit`, when an engine's include set changes, drops the same marks and
  is neither measured nor changed here. A batch never makes it: it reads its headers and maps none.
  [wavefront-5709-header-remap-2026-12-21](../wavefront-5709-header-remap-2026-12-21/README.md) measures it, at no
  cost.
- The memory-controller counts are one window a cohort a round; the rest are medians over the rounds' processes.
