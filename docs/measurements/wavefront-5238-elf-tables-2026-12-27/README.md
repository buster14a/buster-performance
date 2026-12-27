# Wavefront ELF table emission on the 9700X

[Issue #5238](https://github.com/buster14a/buster/issues/5238) asks where the remaining ELF writer time
goes after the section-copy changes in #5804.

* [Profile before implementation](PROFILE.md) covers stock cycles and copy callers, the 60% condition,
  inputs and output tables, and sampled memory addresses.
* [Tuning experiments](TUNING.md) compare changes to folding, name copies and record packing.
* [Reproduction and interpretation](METHOD.md) describes the detached probes and the measurements.
* The production programs are from [buster](https://github.com/buster14a/buster) with its own driver
  flags. The extra C and shell files are diagnostics and command lines for this record only.
  All corpora are external inputs selected by buster's pinned fetcher.
