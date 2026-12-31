# ELF writer integration at db7d37aef

[Buster #6605](https://github.com/buster14a/buster/pull/6605) at [db7d37aef](https://github.com/buster14a/buster/commit/db7d37aef) includes main through 1c5587696. The current relocation packer serves ordinary text, data and TLS. [The targeted relocation-tail and constant-string tests](6605-new.log) passed for vector and v3.

The default checks passed across staged runs on the vector host with Clang 23.1.4. No local QEMU result is claimed. CHECKOUT and TMP stand for local paths. Trailing spaces are trimmed.

- The [first run](u6605-next-primary.log) timed out in five concurrent self-test fixtures. Separate runs passed for the [batch](retry6605-next-batch.log), [driver](retry6605-next-driver.log), [Windows target types](retry6605-next-target.log) and [references](retry6605-next-references.log).
- The first [separate values run](retry6605-next-values.log) reported output failures. Two unfinished Clang vector outputs from interrupted fixtures occupied 5.5 GB on the temporary filesystem. Using a disk-backed temporary directory, [all 313 units and other checks passed](disk-6605-next-values.log).
- The [other compiler suites](u6605-next-tile.log), [optimizer](u6605-next-opt.log), [C++ and calls](u6605-next-cxx.log) passed.
- The [sanitizer driver](u6605-next-san.log) timed out during its self-test. A [separate driver run](isolated-6605-next-san.log) passed the self-test, then timed out in the all-values batch. On a dedicated CPU the [batch](final-sanitizer-batch.log) and [remaining checks](isolated-6605-next-batch.log) passed.

These results describe correctness checks. They do not update the earlier hardware measurements.
