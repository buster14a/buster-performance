# Start check of the host CPU: what it costs the Zen 5 path (buster#5672, M1)

Measured on the 9700X (`benchpress`, Linux 6.18.50-2-lts) on 2026-12-21, every build and run under the shared lock,
one hold per command (`scripts/lock.sh`).

[buster#5672](https://github.com/buster14a/buster/issues/5672) makes `buster-wf-cc`, `buster-wf-opt` and `buster-ld`
read CPUID and XCR0 once when they start and select a version of the engine. Its first step (M1) adds the check
alone: this build still holds the Zen 5 version only. The question here is what the check costs a process on the
9700X, and whether adding it moves anything else.

- **Base:** buster `a83656758` (main).
- **Head:** the commit "Ask the CPU which version of the engine it runs before running any" of
  [buster#5703](https://github.com/buster14a/buster/pull/5703), measured on that base (as `2e3c0cf57`). On the
  pull request's branch it is `9fb8916c8`, the same diff rebased onto main `0c82cfd`.
- **Builds** (`scripts/build.sh`): the 9700X job's clang 23.1.4, `-O3 -march=znver5 -fno-strict-aliasing`, static
  `buster-wf-cc` linked with `-Wl,-e,wf_cc_start`, at three placements of the hot sections
  (`-DBUSTER_WF_HOT_PAD_BYTES=` 0, 16 and 1040; `wf_bench --check-placements` passes for both arms). Both arms from
  one script and one command line. SHA-256 of every binary in `raw/build.txt`.
- **Runs:** CPU 2 (its SMT sibling is offline), inputs in the page cache, objects to `/dev/shm`. Each run's file
  starts with the load average and the busiest processes.
- **`same`** is a second copy of the base's file: what two builds that are the same code read against each other.

## Result

### One process on a tiny unit (`scripts/start.sh`, `raw/start-p*.txt`, `scripts/summary.sh raw`)

`perf stat -r 300` a cell, five rounds in rotated order, each unit warmed once uncounted per binary. Median of the
five rounds; user cycles in millions and their ratio to the base's.

| Unit | Placement | base | head | same | head / base | same / base |
| --- | --- | --- | --- | --- | --- | --- |
| `int x;` | 0 | 0.0407 | 0.0406 | 0.0407 | 0.9975 | 1.0000 |
| `int x;` | 16 | 0.0405 | 0.0406 | 0.0406 | 1.0025 | 1.0025 |
| `int x;` | 1040 | 0.0410 | 0.0413 | 0.0411 | 1.0073 | 1.0024 |
| `#include <stdio.h>` | 0 | 0.6329 | 0.6308 | 0.6268 | 0.9967 | 0.9904 |
| `#include <stdio.h>` | 16 | 0.6244 | 0.6278 | 0.6262 | 1.0054 | 1.0029 |
| `#include <stdio.h>` | 1040 | 0.6279 | 0.6319 | 0.6304 | 1.0064 | 1.0040 |

- **User instructions:** `int x;` 12.5 k to 12.6 k at placements 0 and 1040, 12.7 k in both arms at 16: the check is
  about 100 instructions a process, at the counter's printed resolution. `#include <stdio.h>` 1.6383 M to 1.6385 M.
- **Page faults:** `int x;` 65 in both arms (64 for the head at placement 16); `#include <stdio.h>` 72 in both.
- **Kernel cycles:** `int x;` 0.169 to 0.175 M in every arm; `#include <stdio.h>` 0.642 to 0.650 M.
- The head's user cycles are inside what a copy of the base reads: on `int x;` -0.3% to +0.7% (0.0003 M; the copy
  0 to +0.3% here and -1.0% to +1.5% in the first run below), on `#include <stdio.h>` -0.3% to +0.6% (the copy
  -1.0% to +0.4%). Three CPUID leaves and one XGETBV are not resolved from zero by this measurement; a process on
  `int x;` costs 0.212 M cycles in all.

### `sqlite3.c` (`scripts/pair.sh`, `raw/pair-p*.txt`, samples in `raw/pair-p*.raw`)

`wf_bench --reps 31 --pair`, three arms, 9,507,037 bytes; the after-itself medians and ratios. The three arms write
the same object (`31fb1738695390c9`).

| Placement | base | head | same | head / base | same / base |
| --- | --- | --- | --- | --- | --- |
| 0 | 8.961 ms | 8.942 ms | 8.941 ms | 0.9978 | 0.9977 |
| 16 | 8.946 ms | 8.936 ms | 8.950 ms | 0.9989 | 1.0005 |
| 1040 | 8.920 ms | 8.924 ms | 8.947 ms | 1.0003 | 1.0030 |

`perf stat -r 15`: user instructions 104.6929 M to 104.6940 M (+1,100, 0.001%); user cycles 45.75 to 45.89 M in the
base's two rows a placement and 45.76 to 45.82 M in the head's; branch misses 0.656 to 0.661 M in every arm.

**The check costs nothing this measurement resolves, and the Zen 5 path's throughput is unchanged.**

## Why the engine's code doesn't move

The head in this record is the third form of the change. The first two read differently on `#include <stdio.h>`,
by placement and in both directions, and are kept as arms of the final run (`nested`, `moved`) and as runs of their
own (`raw-nested/`, `raw-moved/`, where the arm called `head` is that form).

| Form | What it did | `#include <stdio.h>` user cycles to base at 0, 16, 1040 |
| --- | --- | --- |
| `nested` (`raw-nested/`) | the check's function called the engine, under its own frame; `main` in the start section | 1.0155, 1.0046, 1.0061 |
| `nested` (as an arm of `raw-moved/`) | | 1.0161, 0.9962, 1.0033 |
| `nested` (as an arm of `raw/`) | | 1.0084, 1.0077, 1.0048 |
| `moved` (`raw-moved/`) | the entry calls the check, then the engine on its own aligned stack; `main` in the start section | 1.0103, 1.0074, 0.9955 |
| `moved` (as an arm of `raw/`) | | 1.0040, 1.0144, 0.9997 |
| head (`raw/`) | as `moved`, with `main` left in `.text` at its size | 0.9967, 1.0054, 1.0064 |
| `same` in the three runs | | 0.9992, 1.0011, 1.0027; 1.0016, 1.0024, 1.0010; 0.9904, 1.0029, 1.0040 |

- In the first two forms `main` (28 bytes, a 32-byte slot) left the unit's `.text` for the start section, so
  `memcpy` and every function after it up to the page-aligned hot sections sat 32 bytes lower: `memcpy` at
  `0x474140` instead of `0x474160`, a different half of its 64-byte line. Symbol addresses of the base's and each
  head's placement-0 binaries were compared with `nm -n`.
- In the head every function of the unit other than the check's own is at the base's address (945 text symbols
  compared in a local build of both), and `.data` and `.bss` start where they did. `.rodata` grows by the check's
  messages, which sit among the unit's string literals: later literals move, which is where the 200 to 1,100 more
  user instructions on `#include <stdio.h>` and `sqlite3.c` come from (the unit's string functions read in aligned
  64-byte blocks).
- `sqlite3.c` didn't separate the forms: the first form read 1.0006, 0.9993 and 0.9992 after itself, the copy
  1.0011, 1.0005 and 1.0009 (`raw-nested/pair-p*.txt`). The second form was not paired.
- The same binary reads up to 1% apart between runs on `#include <stdio.h>` (the base at placement 0: 0.6277,
  0.6287 and 0.6329 in the three runs), so the forms' differences are at the edge of what this resolves. The head
  was chosen because it leaves the addresses alone, not on these numbers.

## The CPUs' values the selection is tested on

`scripts/cpu_dump.c` prints what the selection reads. `buster-wf --test` runs the selection over these two, each with
every needed bit cleared in turn.

| Host | leaf 1 ECX | leaf 7.0 EBX | leaf 7.0 ECX | leaf 0x80000001 ECX | XCR0 | selected |
| --- | --- | --- | --- | --- | --- | --- |
| 9700X (AMD family 26, Linux 6.18.50-2-lts) | `0x7ed8320b` | `0xf1bf97ab` | `0x19405fde` | `0x75c237ff` | `0x2e7` | Zen 5 version |
| cloud session's container (Intel Xeon, family 6 model 167, under a hypervisor) | `0xfffa3203` | `0xf1bf2ffb` | `0x1b415f5e` | `0x00000121` | `0x602e7` | Zen 5 version |

## Files

- `scripts/lock.sh`, `build.sh`, `start.sh`, `pair.sh`: as run on the 9700X, in `~/buster-fast-bench/5672-claude/`
  (deleted afterwards). `start.sh` is the final run's, with five arms; the first run's had `base head same` in three
  rounds and the second's `base head same nested` in four. `summary.sh DIR` prints the medians above from a run's
  `start-p*.txt`.
- `raw/`: the final run. `raw-nested/`, `raw-moved/`: the first two forms' runs. Lines the lock printed while it
  waited for other sessions' holds were removed from these files; nothing else was.
- `raw/host.txt`: kernel, CPU, CPU 2's sibling list and `sqlite3.c`'s SHA-256.
