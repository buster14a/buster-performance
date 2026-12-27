# A second main checkout after the move

[Candidate 52133963113, attempt 1](https://github.com/buster14a/buster/actions/runs/52133963113/attempts/1) landed [#6443](https://github.com/buster14a/buster/pull/6443) at [`99ed8f36b`](https://github.com/buster14a/buster/tree/99ed8f36b2ead94ae8c619dad1781a2414ac735b). I checked the [source tree](base.txt), printed the selector from that export and read a fresh set of [job checkouts](checkout.tsv). All nine relevant jobs checked out the candidate.

The [selector](targets.tsv) agrees with [Mod 2's](../post/targets.tsv). The [73 related IDs and their 90 bindings](tests.tsv) moved down in the file but retained the same text. The global catalog grew from 176 to 178 with `linker/check-linked` and `tools/sandbox`. The [workflow change](https://github.com/buster14a/buster/compare/afae25a2cfdcaa8aee6354ef988c7c01085ee021...99ed8f36b2ead94ae8c619dad1781a2414ac735b) adds a sandbox fixture in `9700x.yml`. Across the [24 related step names](related.tsv) the allocated jobs still report 70 successes and 197 conditional skips. The selection of other jobs differs.

The [new build rows](cpu.tsv) show the same 89 entries by name and order, including 12 overlaps between w1's v3 build and v3-2. The [log extracts](hosted.txt) report the same comparison group counts, 131 cases in all. This check compares source, job and log inventories. It did not repeat the local compiler replay or establish input equality across runners. The [Mod 2 fingerprints](../post/README.md) belong only to their own revision.

| Observation | Value | Evidence |
| --- | ---: | --- |
| Seconds from creation to storage / integration / later | 26 / 597 / 597 | [Run](run.tsv) and [jobs](jobs.tsv) |
| Allocated jobs / skipped jobs / allocated seconds | 52 / 29 / 4,546 | [Demand](demand.txt) |
| Allocated runner minutes | 75.767 | One `9700x.yml` attempt |
| w1 comparison step / second build wall seconds | 121 / 120.23 | [Steps](steps.tsv) and [logs](hosted.txt) |
| w1 second build / matching names / ten tests, compile CPU seconds | 433.08 / 274.66 / 215.30 | [Build tables](cpu.tsv) |
| v3-2 / all nine build tables, compile CPU seconds | 305.02 / 1,471.64 | Excludes separate links and test runs |

[w1](https://github.com/buster14a/buster/actions/runs/52133963113/job/161207496007) ran on an EPYC 9V45 and [v3-2](https://github.com/buster14a/buster/actions/runs/52133963113/job/161207495616) on a 9V74, both with four CPUs on image `20261214.36.1`. v3-2 ended at 16:04:39 UTC and w1 started comparing at 16:05:44, a 65-second lead. The two slacks over the next draw candidate and competing rows were 224 and 80 seconds. With an assumed 65 seconds left in the step, the [same calculation](../timing.md) gives `min(224, 80, 121 − 65) = 56` seconds before overhead. The full build ran. No saving was measured.

The offline reader accepted this export and rejected [33 faulty copies](job-faults.tsv), including a wrong attempt on a successful v3-2, a missing owner and skipped required steps. These checks cover one candidate. They supply neither a trial pair nor approval for a partition.

## A later fuzzer change

[The next merge, #6554](https://github.com/buster14a/buster/compare/99ed8f36b2ead94ae8c619dad1781a2414ac735b...4f3f37c276507f7566ebd900566d800da129f75e), changed only `docs/ci.md` and `src/tests/compiler/fuzz.c`. The latter gained a recoverable leak scan before the fuzz timer. It is built outside the 27-slot gate table. Treat that fuzzer as changed even though the selector and both AVX2 job names are the same.

I checked the checkout lines for [fw1](https://github.com/buster14a/buster/actions/runs/52135770352/job/161213272048) and [v3-5](https://github.com/buster14a/buster/actions/runs/52135770352/job/161213272036). Both tested `4f3f37c276507f7566ebd900566d800da129f75e` on attempt 1, reported `#10000 DONE` and passed their detector, crash preservation, replay, report audit and retention steps. This separate check illustrates why all these steps stay. No earlier receipt covers the new fuzzer.
