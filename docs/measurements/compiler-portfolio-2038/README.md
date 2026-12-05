# Compiler regression portfolio (#2038)

[Corpus and harness v1](v1/README.md) · [Native pilot, 30 November 2026](benchpress-pilot-2026-11-30/README.md) · [Paired calibration, 5 December 2026](paired-2026-12-05/README.md)

The frozen catalogue defines 12 whole-compiler cases. The native pilot
completed all 38 acquisitions across the proposed nightly profile, targeted
workloads, and instruction and aggregate-memory diagnostics. The 25 nightly
blocks took 55.288 seconds in the locked commands and 1,052.822 seconds
including queue and wrapper time. See the [pilot's per-case costs and raw
receipts](benchpress-pilot-2026-11-30/README.md#cost-under-the-shared-lock).

The v1 directory preserves the exact bytes used in the pilot. The SHA-256
identities recorded in the [build receipt](benchpress-pilot-2026-11-30/raw/build.txt)
also bind the existing process-tree probe. A workload or oracle change
requires a new version and comparison series.

The pilot measured one Release compiler revision. Its ranges describe
within-block spread. Base/candidate verdicts require complete matched
observations and a calibrated plan for the measured population.
The [Buster issue](https://github.com/buster14a/buster/issues/2038) tracks
automated nightly and author-requested acquisition.
