# Exploratory runs from Neon

**None of these observations decides the startup or sweep tests.** The [main comparisons](../tables/startup.tsv) use stock ASLR, the full protocol, both orders, and location and identity checks. These exploratory observations guided which layouts to test. They include fixed-address probes, shorter runs, pad-zero checks and exploratory counters. They also include the original failed setup attempt in [Trial 1](trial1/holds/t1-p0-faults.log).

| Files | Programs and timing of the probes |
|---|---|
| [Trial 1](trial1) | `t1s` and `t1p` plus the original drivers and earlier controls |
| [Trial 2](trial2) | `gs` and `gp` |
| [Trial 3](trial3) | Early `ts` and `tp` for the timings. The final fault probe used the corrected tie break. |
| [Trial 4](trial4) | `t4s` and `t4p`. The two settings for address randomization are labeled in the file. |

Each pair uses the direct and optimizing object files described in [reproduction](../REPRODUCTION.md). `cand` is the shared image. `pair` has the private optimizer scanner. In Trial 3, `*-early.sha256` records the [first orders](../build/early). `cand.sha256` and `pair.sha256` record the [corrected orders](../build/release) with the unchanged [shared](../build/alternatives/ts.ld) and [private](../build/alternatives/tp.ld) link scripts. The final probe wrote to the same filenames. Both [original](trial3/holds/t3-8pad-faults.log) and [final](trial3/holds/t3-final-8pad-faults.log) hold summaries survive. The individual probe streams for Trial 3 are from the latter run. No inferences about the timing of the corrected version are drawn from the early program.

The 45 two-order timing files preserve the original schedule headers, samples and receipts. The [stock reader output](stock.log) shows both intervals. A probe text file contains consecutive child logs, each beginning with a `###` header giving filename, SHA-256 and length. There are 440 pairs of stdout and stderr. The [Makefile](Makefile) reconstructs the original streams, checks their hashes and verifies the 45 timing streams using the pinned [stock reader](../build/tools.sha256). The timing streams are [archived at their original commit](https://github.com/buster14a/buster-performance/tree/58a287ec21/docs/measurements/shared-lexer-readiness-7187-2027-01-01/pilots). From this directory use an absolute path for `STOCK` after the [instruments step](../REPLAY.md). The main reader restores them before calling this Makefile.

```sh
make -C .. STOCK="$STOCK" replay
```

The original exploratory scripts where retained are included to identify commands. They assume the experiment's temporary directories and an outer exclusive hold. They are unnecessary for the replay. The batched `perf stat` probes can continue after an error and do not check object identity. In particular, disregard the exploratory multi-input command with a single `-o` destination in Trial 3. No batch estimate from these scripts qualifies the release. Empty console files, executable and object files, process usernames, other sessions' queue entries, perf data files and non-static trace addresses are omitted.
