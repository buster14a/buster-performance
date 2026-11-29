# The runner's run order and fresh shard costs (buster#2658, 29 November 2026)

[buster#2658](https://github.com/buster14a/buster/issues/2658) wants a passing merge candidate in about 16.4
minutes. On 29 November, candidates took 26–34 minutes. The newest passing one,
[46311997032](https://github.com/buster14a/buster/actions/runs/46311997032), took 1,657 s, and the vector MSan row set
its end:

- 87 s of preamble;
- 67 s of take, restore and tool install;
- item m2 waited 401 s while m1 built the MSan product (the build step 362 s, on an EPYC 9V45);
- then 1,029 s of tests.

## What held the longest shards up

Each shard ran its commands in the list's order, and a command that didn't fit yet held back the ones after it. The
inventory's third heading, `Test runtime fixture roots and catalog contracts [1 CPU]` (#3629, 26 November), took
145–182 s on one CPU under the sanitizers (58 s plain). The cost tables, last collected on 26 November (#3638), never
measured it, so it carried the row's median, a few seconds. On the shard that drew it, the next command, of 8 CPUs,
waited behind it with three CPUs idle. In 46311997032, that shard was its row's longest in four of the five rows.

m2's own log, replayed by `simulate-shard.c`:

```
   0.0 – 149.6   runtime fixtures [1 CPU], alone after an 11 s command
 149.6 – 205.7   calling convention [8 CPUs]
 ...
 238.0 – 310.4   fused direct-to-object [1 CPU], alone; per-file jobs [8 CPUs] waited
```

## The change

- **Run order.** With costs that name the runner's CPUs, a shard runs its commands widest first, then costliest, then
  in the list's order (`test_deal_run_order` in `test_deal.h`). `parallel_shards` gives that order and the shard's
  list follows it. The deal's simulation (`test_deal_makespan`) and `costs plan` (`costs_simulate`) follow it too.
- **Costs.** `bash tools/ci/costs.sh LOGS 46311997032 46310930930 46307551707 46306774137 46306129569` collected all 100
  suite logs of five passing candidates into the five active tables. Every heading now has five samples in each row.

## Results

### Each log replayed in both orders, with its own commands' times

`simulate-shard.c` replays each command at its logged wall time, CPUs and peak, on 4 CPUs and 90% of 15,982 MiB. In
the log's order its time matches the step's own within 0.5% (`step_s` against `list_order_s` in `sim-all.tsv`). The run
order's time is within 0.5% of the bound: the longest command, or all commands' CPU-seconds held over 4.

The longest shard per row and candidate, in seconds, with the deal unchanged:

| Candidate | Row | Step | List order | Run order | Bound |
| --- | --- | ---: | ---: | ---: | ---: |
| 46306129569 | MSan | 1,037.0 | 1,037.0 | 871.7 | 868.9 |
| 46306129569 | TSan | 1,079.5 | 1,079.5 | 963.2 | 962.7 |
| 46306774137 | MSan | 1,070.4 | 1,070.3 | 898.6 | 896.8 |
| 46306774137 | TSan | 1,128.9 | 1,128.8 | 1,095.1 | 1,093.1 |
| 46307551707 | MSan | 998.7 | 1,004.9 | 956.6 | 956.5 |
| 46307551707 | TSan | 1,023.6 | 1,023.8 | 934.3 | 932.1 |
| 46310930930 | MSan | 773.4 | 773.4 | 659.3 | 659.2 |
| 46310930930 | TSan | 1,351.1 | 1,351.0 | 1,163.6 | 1,159.2 |
| 46311997032 | MSan | 1,029.2 | 1,029.1 | 861.4 | 860.2 |
| 46311997032 | TSan | 1,127.9 | 1,128.1 | 1,008.3 | 1,003.7 |

ASan's longest shards move by 1–9 s and the plain rows' by 10–61 s (`sim-all.tsv`, rows `a` and `n`).

### The deal: old tables in the list's order against new tables in the run order

`plans/` times both deals by the new tables, in seconds of the slowest CPU drawn (an 8573C), with `costs plan
--shards 4`:

- `ROW-old-deal-list-order.txt`: the 26 November tables' deal (`--deal`), in the list's order, by `costs` at
  buster's main 3c81242b;
- `ROW-new-deal-run-order.txt`: the new tables' deal, in the run order;
- `ROW-new-deal-list-order.txt`: the new tables' deal, in the list's order, which separates the two changes.

| Row | Old deal, list order | New deal, list order | New deal, run order |
| --- | ---: | ---: | ---: |
| vector plain | 358.6 | 285.6 | 279.3 |
| vector ASan | 902.3 | 776.4 | 700.1 |
| vector TSan | 1,526.5 | 1,139.7 | 1,097.8 |
| vector MSan | 1,158.5 | 1,014.4 | 976.6 |
| native plain | 515.3 | 450.1 | 435.6 |

These are schedule predictions. A candidate's time also holds the product's build and its wait (MSan 348–375 s,
TSan 155 s, ASan 375 s on a 9V45), the preamble and setup.

## What is left (for #2658)

- **TSan's floor** is one command: `Test typed postorder checking and source fixtures (part 6 of 8)`, 394–695 s under
  TSan against 95–175 s plain. Its part holds 14 of test-checker's 116 units, dealt in turn.
- **The MSan and ASan builds** wait on `main_unit_checker`: one whole-unit compile and optimization, then a serial IR
  partition (55 s for MSan, 10 s for TSan, on CI), then nine codegen parts. A local MSan build on a 4-CPU Xeon
  @ 2.1 GHz took 454 s: the unit 245 s, the partition 58 s.
- **The semantic driver's 16 parts** are 25% of the TSan row's cost and 22% of MSan's.

## Files

- `jobs-RUN.txt`: each run's suite jobs, as `costs.sh` listed them.
- `logs.tar.gz`: the 100 logs, named `RUN-JOB.log`; `logs.sha256` has their checksums.
- `simulate-shard.c` and `sim-all.tsv`: the replay and its output for every log.
- `plans/`: the plans above.

## Reproduce

```sh
mkdir logs && tar xzf logs.tar.gz -C logs && (cd logs && sha256sum -c ../logs.sha256)
cc -std=c17 -O2 -Wall -Wextra -Werror simulate-shard.c -o simulate-shard && ./simulate-shard logs/*.log
# in buster at the change's commit, the tables from the logs:
cc -std=c17 -O2 -Wall -Wextra -Werror -fno-strict-aliasing tools/ci/costs.c -o build/costs
build/costs collect --tests tools/ci/correctness.tests --output tools/ci/costs logs/*.log
build/costs plan --tests tools/ci/correctness.tests --costs tools/ci/costs/vector-thread-O3.costs --shards 4
```
