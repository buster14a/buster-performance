# buster-ld's daemon checks a link's other files and searches (buster#6107), 2026-12-24

[buster#6316](https://github.com/buster14a/buster/pull/6316) makes the daemon check, before it gives a kept output again, every file that the
link read beside its inputs and every place where a search found nothing. The issue asks what that costs an unchanged relink of the
543-argument input. Everything here is of the pull request's head `1bb0299d24` against its merge base, main `c43eb09bad`, unless a line says
otherwise.

## Result

- **The 543-argument line's unchanged relink:** 0.4 us more of 71.7 in the daemon. The client's whole run shows no difference.
- **128 C++ objects and one small object:** 0.3 us more of 27.5, and 0.2 of 12.1.
- **A thin archive of 512 objects:** 38.0 us more, about 74 ns a member. Main didn't look at the members, and gave the old output when one changed.
- **Ordinary links without a daemon:** 0.2% more for the two large inputs on one lane, 0.2% less for the small one, no difference on default lanes.

| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | the daemon's answer | 71.7 | 72.1 | +0.4 [+0.3, +0.4] | 8000 |
| 512 C objects (543 arguments) | the client, start to exit | 166.2 | 166.1 | -0.1 [-0.3, +0.1] | 8000 |
| 128 C++ objects | the daemon's answer | 27.5 | 27.8 | +0.3 [+0.3, +0.3] | 8000 |
| 128 C++ objects | the client, start to exit | 96.4 | 96.5 | +0.1 [-0.0, +0.2] | 8000 |
| one small object | the daemon's answer | 12.1 | 12.3 | +0.2 [+0.1, +0.2] | 8000 |
| one small object | the client, start to exit | 71.5 | 71.6 | +0.1 [+0.0, +0.2] | 8000 |
| 512 C objects in a thin archive | the daemon's answer | 12.7 | 50.7 | +38.0 [+37.9, +38.0] | 8000 |
| 512 C objects in a thin archive | the client, start to exit | 74.1 | 111.1 | +37.0 [+36.9, +37.1] | 8000 |

| Ordinary link | Lanes | main, ms | here, ms | here / main - 1, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | one | 43.572 | 43.656 | +0.19% [+0.05, +0.29] | 120 |
| 512 C objects (543 arguments) | default | 17.068 | 17.053 | -0.09% [-0.66, +0.39] | 300 |
| 128 C++ objects | one | 28.868 | 28.928 | +0.21% [+0.11, +0.31] | 160 |
| 128 C++ objects | default | 10.426 | 10.380 | -0.44% [-0.97, +0.19] | 400 |
| one small object | one | 0.535 | 0.534 | -0.19% [-0.29, -0.09] | 2000 |
| one small object | default | 0.968 | 0.970 | +0.21% [-0.26, +0.78] | 2000 |

The intervals come from resampling the rounds, so they don't hold what differs between two sets of daemons. The two holds of the same binaries
(`results/per-hold.md`) show that: the daemon's difference was +0.2 and +0.5 us for the 543-argument line, and +0.5 and +0.1 for the C++ objects.

## What was run

- **Host:** the Ryzen 7 9700X (`benchpress`), eight holds under `exclusive.sh`, each under two minutes and all with exit 0 (`scripts/queue5.sh`,
  `results/queue5.log`; each hold's machine state and exit codes are in its `state.txt` and `check.txt`).
- **Builds:** `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target buster-ld` with CI's toolchain in a container,
  each linked again at four 16-byte offsets of its code and read-only data (`scripts/pads.sh`, `sha256.txt`).
- **Inputs:** 512 C objects and 128 C++ objects of the generators in
  [linker-comparison-2026-12-06](../linker-comparison-2026-12-06/scripts/generators) (`synth.py 512 200`, `synth_cpp.py 128 40 64`), `-O2 -fPIE`
  with clang 23.1.8, linked as clang's driver links a PIE; the same C objects in a thin archive; and one small object.
- **Unchanged relinks:** `scripts/warm.sh`, a hold is four sets of eight fresh daemons, one for each build and offset. In each of 1,000 rounds
  `scripts/relink.c` times every daemon twice, in a new order: the client process, and a request that it sends itself, which is the daemon's own
  time. It fails if an output was written again.
- **Ordinary links:** `scripts/whole.sh`, with
  [gate6.c](../linker-daemon-merged-5900-2026-12-22/scripts/gate6.c): every arm once a round in a new order, writing the round's output files in turn.
- **Statistics:** `scripts/stats.py results`: medians at each offset, averaged, and 95% intervals from resampling the rounds. `scripts/perhold.py
  results` gives each hold alone. Both read the raw rounds, which `ARCHIVED.tsv` says how to get back.

## Correctness

**One change between two identical lines** (`scripts/stale.sh`, `results/stale.txt`): the daemon's second output against a fresh link's. 15 of 15
changes gave main's old output, and none the head's. `tests/foreign/daemon.c` has them as checks.

**File systems whose times are the clock's ticks** (ramfs, `results/clock-tick.txt`): a file rewritten at its size within the tick (3.3 or 4 ms) of
the link that read it keeps its times. `scripts/young.c` makes such rewrites; the numbers are wrong outputs of 2,000:

| Rewritten | main | head |
| --- | ---: | ---: |
| an input, the same line again | 910 | 0 |
| an input, then another line | 898 | 0 |
| the output, by another line | 999 | 0 |

`tests/foreign/daemon.c` counts rewrites that really left the file's identity, size and times as they were, and goes on until it has 20 of each of
its four kinds. The head gives no wrong output, in the container and on the 9700X. An ordering file: 15 of 1,500 wrong without the rule, 0 with it
(`scripts/coarse.sh`, `results/coarse.txt`, on the first commit).

**File systems with whole seconds** (ext4 with 128-byte inodes, `results/whole-seconds.txt`): a separate rule, two seconds instead of one tick, and a
separate run, by hand, since mounting ext4 needs root. CI doesn't run it. Wrong outputs of 1,000:

| Rewritten | main | `8f780641`, the tick's rule alone | head |
| --- | ---: | ---: | ---: |
| an input, the same line again | 499 | 497 | 0 |
| an input, then another line | 499 | 496 | 0 |
| the output, by another line | 499 | 0 | 0 |

The daemon's test with `--coarse` there: 20 hidden rewrites of each kind, no wrong output on the head. On `8f780641` all 20 are wrong for an ordering
file and for both kinds of input.

**Tests on the head** (`results/tests.txt`): the daemon's 1,427 checks pass on the 9700X, and in a container with AddressSanitizer, ThreadSanitizer
and MemorySanitizer. `test-foreign --cross-check` passes.

**Planted faults** (`scripts/mutants.py`, on `8f780641`): without the rule for young inputs `young.c` counts 428 of 1,000 old outputs, without the
cache's 25, without the output's 499. With a file cache of 8 KB instead of 2 GB, main's code linked 0 of 20 lines as a fresh link does, and the
branch's 20 of 20.
