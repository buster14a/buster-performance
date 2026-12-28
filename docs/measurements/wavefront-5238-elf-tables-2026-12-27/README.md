# Wavefront ELF table emission on the 9700X

[Handoff and outstanding work](HANDOFF.md) includes the later folding and prefetch trials.
[Issue #5238](https://github.com/buster14a/buster/issues/5238) asks where the remaining ELF writer time
goes after the section-copy changes in #5804.

* [Profile before implementation](PROFILE.md) covers stock cycles and copy callers, the 60% condition,
  inputs and output tables, and sampled memory addresses.
* [Experiments](TUNING.md) compare changes to folding, name copies and record packing, including
  the [metadata prefetch](TUNING.md#prefetching-the-metadata-first) that motivated further work.
* [First candidate](WRITER.md) explains the implementation at `7c257cc58`. The [writer results](RESULTS.md),
  [cold comparison](COLD.md) and [checks](CHECKS.md) apply to that revision and base `44984253b`.
* [Baseline reproduction](METHOD.md) and [candidate reproduction](REPRODUCE.md)
  describe the probes and measurements. The production programs are from
  [buster](https://github.com/buster14a/buster) with its own driver flags. The extra C and
  shell files are diagnostics and command lines for this record only. All corpora are external
  inputs selected by buster's pinned fetcher.
