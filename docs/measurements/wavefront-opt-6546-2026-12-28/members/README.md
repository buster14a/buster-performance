# A separate fix for volatile members

The [first capture prototype](../README.md) and its parent both let the optimizer discard some required reads. A record body can be resolved during B1, after its initial snapshot of the fields. An embedded or deferred member could consequently lose its qualifier. This is related to [#6229](https://github.com/buster14a/buster/issues/6229). The [separate patch](patch.txt) applies to `d65ca5dab`. It is excluded from the compile-work results.

## The observable failure

[unused.c](unused.c) has six functions. In order, the expected memory references through the argument pointer are **1, 1, 1, 0, 2, 2**. The first three functions initialize an unused variable from a volatile object. The fourth has an ordinary source and should lose the unused read. The last two access the same volatile member twice. Defining `COMPLETE=1` makes the frontend finish the layouts with `sizeof` before it processes the functions.

The [object results](objects.tsv) count references via `%rdi` in each function's disassembly. The [IR results](flags.tsv) count the accesses explicitly marked volatile before dead-code elimination. A repeated access surviving optimization alone cannot tell us whether it was marked correctly.

| Revision | Missing unused reads of a direct field | Missing unused reads of a nested field | Missing unused reads of a volatile pointer |
| --- | ---: | ---: | ---: |
| Parent `614ae0361` | 6 / 16 | 16 / 16 | 16 / 16 |
| Demand `d65ca5dab` | 6 / 16 | 16 / 16 | 16 / 16 |
| Follow-up `ac2959606` | 0 / 16 | 0 / 16 | 0 / 16 |
| GCC and Clang combined | 0 / 16 | 0 / 16 | 0 / 16 |

Compare the [parent IR](parent.ir), [demand IR](demand.ir) and [corrected IR](follow.ir) with the [parent](parent.s), [demand](demand.s) and [corrected](follow.s) disassembly for O1 without early layout. The corrected compiler matches both independent compilers on all six counts in every mode.

The fix looks up the physical member when it has been added after the snapshot. It carries volatile through pointer and array layers, leaving the existing conservative alias class in place. This distinction matters for members brought in through another aggregate. The [negative control](negative.log) fails on twelve cases. With the change the [qualifier suite](positive.log) passes 157 checks, including [under MemorySanitizer](msan-qualifiers.log). Six separately recorded expression cases remain known failures.

## Effect on the original eight corpora

| Target | Units with different B1 dumps | Loads gaining volatile | Stores gaining volatile | Objects changed out of 1,862 |
| --- | ---: | ---: | ---: | ---: |
| [O1](updates-O1.txt) | 86 | 217 | 75 | 4 |
| [O2](updates-O2.txt) | 22 | 105 | 38 | 0 |
| O3 | — | — | — | 0 |

The raw [O1](ir-O1.sha256) and [O2](ir-O2.sha256) digests are compared with the original [manifests](../hashes/). For diagnosis [irdiff.c](../irdiff.c) reads each unequal pair and reserializes it after reversing the reported changes in memory. Restoring volatile bits alone reproduces every parent byte, including the checksum. None of the 435 instructions changes its alias class or call metadata. A variant that also assigned new alias classes changed thousands of instructions and was discarded.

At O1 the [eight changed functions](changed-functions.tsv) are in musl's cancellation paths and SQLite's WAL hash lookup and cleanup. Each function contains at least one corrected volatile access. The 268 additional fixtures all match at all three optimization levels.

## Repeat the targeted check

Build the drivers and binary readers as in [the method](../METHOD.md). The rows pair `-O1` and `-O2` with `-DCOMPLETE=0` and `-DCOMPLETE=1`, each with default aliasing and `-fno-strict-aliasing`. Both of Buster's tile settings, 0 and 64, are checked with `--opt-verify --opt-strict`. This example runs one combination from this directory.

```bash
"$cc" -O1 -std=c17 -w -DCOMPLETE=0 --opt-verify --opt-strict --tile-target 0 -c unused.c -o "$out.o"
objdump --no-show-raw-insn -dr "$out.o"
"$reader" --file unused.c -DCOMPLETE=0 --dump-fn drop_link "$out.ir"
```

Omit the Buster switches with [GCC and Clang](versions.txt). For the reader set `cfg.opt_level` in `b1_default_opt_cfg`. In the forced-off build set `cfg.strict_aliasing_explicit = true` and `cfg.strict_aliasing = false` there too. The standalone reader gets these settings from that configuration.
