# ELF writer integration at db7d37aef

[Buster #6605](https://github.com/buster14a/buster/pull/6605) at [db7d37aef](https://github.com/buster14a/buster/commit/db7d37aef) includes main through 1c5587696. The current relocation packer serves ordinary text, data and TLS. [The targeted relocation-tail and constant-string tests](6605-new.log) passed for vector and v3.

The default checks passed across staged runs on the vector host with Clang 23.1.4. No local QEMU result is claimed. CHECKOUT and TMP stand for local paths. Trailing spaces are trimmed.

- The [first run](u6605-next-primary.log) timed out in five concurrent self-test fixtures. Separate runs passed for the [batch](retry6605-next-batch.log), [driver](retry6605-next-driver.log), [Windows target types](retry6605-next-target.log) and [references](retry6605-next-references.log).
- The first [separate values run](retry6605-next-values.log) reported output failures. Two unfinished Clang vector outputs from interrupted fixtures occupied 5.5 GB on the temporary filesystem. Using a disk-backed temporary directory, [all 313 units and other checks passed](disk-6605-next-values.log).
- The [other compiler suites](u6605-next-tile.log), [optimizer](u6605-next-opt.log), [C++ and calls](u6605-next-cxx.log) passed.
- The [sanitizer driver](u6605-next-san.log) timed out during its self-test. A [separate driver run](isolated-6605-next-san.log) passed the self-test, then timed out in the all-values batch. On a dedicated CPU the [batch](final-sanitizer-batch.log) and [remaining checks](isolated-6605-next-batch.log) passed.

These results describe correctness checks. They do not update the earlier hardware measurements.

## Module ownership and upper-lane controls

At [69a1e91d0](https://github.com/buster14a/buster/commit/69a1e91d0), the compiler implementation is unchanged from the staged checks. The module table explicitly assigns the two relocation helpers to `object`. The updated test distinguishes symbols and signed addends in the upper half of the 16-record input. It mixes kept and folded relocations at 127, 128 and 129 inputs, checks the order of the retained records, and makes two writes to the same location across the 128-input boundary. The last write must win. It checks untouched data beyond both outputs.

The targeted tests passed on [vector and v3](elf-drain.log) and [under ASan, UBSan and LSan](drain-sanitized.log). The harness called the driver’s `wf_test_rela_tails` and `wf_test_const_string_work`.

For the compiler module check I ran `modules check --area compiler --before PARENT_TABLE` with the table from `1c5587696` and the matching Clang and libclang 22 resource headers. The check still reports six inherited problems. The reports for [the parent](elf-modules-parent.log) and [the new table](elf-modules.log) match after normalizing table line numbers. [The previous table on the changed code](elf-modules-before.log) reported eight problems, including both new dependencies. The new table has no additional circle.
