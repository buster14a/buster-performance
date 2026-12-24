# buster-ld's daemon checks a link's other files and searches (buster#6107), 2026-12-24

[buster#6316](https://github.com/buster14a/buster/pull/6316) makes the daemon check, before it gives a kept output again, every file that the
link read beside its inputs and every place where a search found nothing. The issue asks what that costs an unchanged relink of the
543-argument input.

**Partial: the first hold only.** The second hold and the C++ objects are still queued for the machine; this record gets them, and the raw
rounds, when they have run.

## Result

- **The 543-argument line's unchanged relink takes what it took:** 72.1 us, the difference within [-0.1, +0.0].
- **A small link's:** 0.2 us more of 12.1.
- **A thin archive of 512 objects:** 37.9 us more, about 74 ns a member. Main didn't look at the members, and gave the old output when one changed.
- **Ordinary links without a daemon:** within 0.2% of main's.

| Unchanged relink | Timed | main, us | here, us | here - main, us, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | the daemon's answer | 72.1 | 72.1 | -0.0 [-0.1, +0.0] | 5000 |
| 512 C objects (543 arguments) | the client, start to exit | 169.2 | 168.1 | -1.1 [-1.3, -0.8] | 5000 |
| one small object | the daemon's answer | 12.1 | 12.4 | +0.2 [+0.2, +0.2] | 5000 |
| one small object | the client, start to exit | 71.9 | 72.2 | +0.3 [+0.2, +0.4] | 5000 |
| 512 C objects in a thin archive | the daemon's answer | 12.5 | 50.4 | +37.9 [+37.8, +37.9] | 5000 |
| 512 C objects in a thin archive | the client, start to exit | 74.5 | 111.5 | +37.0 [+36.9, +37.2] | 5000 |

| Ordinary link | Lanes | main, ms | here, ms | here / main - 1, 95% | rounds |
| --- | --- | ---: | ---: | ---: | ---: |
| 512 C objects (543 arguments) | one | 43.496 | 43.540 | +0.10% [-0.05, +0.43] | 60 |
| 512 C objects (543 arguments) | default | 17.031 | 17.004 | -0.16% [-0.95, +0.47] | 150 |

## What was run

- **Host:** the Ryzen 7 9700X (`benchpress`), each hold under `exclusive.sh` (`scripts/queue.sh`, `scripts/queue2.sh`).
- **Builds:** main `c43eb09bad` and the branch's `aa1ef84682`, by `BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 ./build.sh --config Release --target
  buster-ld` with CI's toolchain in a container, each linked again at four 16-byte offsets of its code and read-only data (`scripts/pads.sh`,
  `sha256.txt`).
- **Inputs:** 512 C objects and 128 C++ objects of the generators in
  [linker-comparison-2026-12-06](../linker-comparison-2026-12-06/scripts/generators) (`synth.py 512 200`, `synth_cpp.py 128 40 64`), `-O2 -fPIE`
  with clang 23.1.8, linked as clang's driver links a PIE; the same C objects in a thin archive; and one small object.
- **Unchanged relinks:** `scripts/warm.sh`, a hold is five sets of eight fresh daemons, one for each build and offset. In each of 1,000 rounds
  `scripts/relink.c` times every daemon twice, in a new order: the client process, and a request that it sends itself, which is the daemon's own
  time. It fails if an output was written again.
- **Ordinary links:** `scripts/whole.sh`, with
  [gate6.c](../linker-daemon-merged-5900-2026-12-22/scripts/gate6.c): every arm once a round in a new order, writing the round's output files in turn.
- **Statistics:** `scripts/stats.py`: medians at each offset, averaged, and 95% intervals from resampling the rounds.

## Correctness

- `scripts/stale.sh`: one change between two identical lines, the daemon's second output against a fresh link's. 15 of 15 changes gave main's
  old output, and none this branch's (`results/stale.txt`). `tests/foreign/daemon.c` has them as checks.
- `scripts/coarse.sh`: an ordering file of one size rewritten right after each link, on a file system whose times are the clock's ticks. Without the
  rule for a file as young as its link, 15 of 1,500 outputs were old; with it, none (`results/coarse.txt`).
- The sanitizers' and the module's tests: `results/tests.txt`.
