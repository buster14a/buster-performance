# Whole programs on the Ryzen 7 9700X, December 27

[The optimizer plan](https://github.com/buster14a/buster/issues/5520) puts whole programs first. This updates [the scoreboard](https://github.com/buster14a/buster/issues/6092) at the exact main after the Mod 2 move, [`afae25a2c`](https://github.com/buster14a/buster/commit/afae25a2cfdcaa8aee6354ef988c7c01085ee021). It includes #5620's register work and #6539's static label storage. It excludes the separate [promotion branch](https://github.com/buster14a/buster/pull/6525). No new optimizer change is in these results.

**Buster -O2's six programs take 37.2% longer than Clang -O2's and 33.5% longer than GCC -O2's.** Buster -O2 saves 28.7% of the time taken by Buster -O0. The score counts SQLite, Lua, bzip2, zlib, radbin and radlink once each. The two RAD cases have the largest relative gaps.

| Buster -O2 / peer | Six programs, dynamic | SQLite + five Lua scripts, dynamic | Four programs, static |
|---|---:|---:|---:|
| Metric | Wall time | User cycles, #6092 weighting | Wall time |
| Buster -O0 | 0.7134 | 0.6823 | 0.7563 |
| Clang -O2 | 1.3718 | 1.2550 | 1.2187 |
| GCC -O2 | 1.3349 | 1.2851 | 1.2320 |
| Clang -O3 | 1.3772 | 1.2838 | 1.2149 |
| GCC -O3 | 1.3699 | 1.2760 | 1.2412 |
| FTLC -O3 | — | — | 1.2769 |

A ratio above one means Buster used more time or cycles. The six-program column uses the sum of five scripts as the Lua result. The #6092 column weights each script separately to update the 1.68× Clang -O2 cycles figure from December 22. In the static study, FTLC accepts the same four C programs but cannot build the unchanged RAD inputs. Static and dynamic builds use different targets and libraries.

**Building the programs.** In the [source-to-object comparison](BUILDS.md), Clang -O2 and GCC -O2 took 77.41× and 127.33× as long as Buster -O2. Including a static link for the four portable programs changes the comparison.

| Peer build time / Buster -O2 build time | Six programs to objects | Four static executables |
|---|---:|---:|
| Clang -O2 | 77.41 | 30.08 |
| GCC -O2 | 127.33 | 51.06 |
| Clang -O3 | 93.41 | 31.05 |
| GCC -O3 | 176.76 | 66.18 |
| FTLC -O3 | — | 3.50 |

These ratios put Buster in the denominator. The 6,320 build samples include one process per source file and a common static link for Buster, Clang and GCC where applicable. FTLC builds a complete static executable in one invocation. With both compilers at -O0, FTLC / Buster was 0.994 across the four builds and Buster / FTLC was 0.851 for their runtime.

## Revisions and evidence

I also rebuilt both drivers on the later [`4f3f37c27`](https://github.com/buster14a/buster/commit/4f3f37c276507f7566ebd900566d800da129f75e) main using the same build commands. The two compiler objects and two executables matched [all four hashes](checks/base-bin) byte for byte. The timings in this record refer to the first revision.

[Main moved again with #6552](https://github.com/buster14a/buster/pull/6552). The compiler binaries changed. [A complete rebuild](STAGING.md#checking-main-after-6552) at [`5fa706482`](https://github.com/buster14a/buster/commit/5fa706482c7a20bfcda6522cb5ef19ffd2a84f51) produced the same dynamic programs apart from radlink's build timestamp. I keep compile times tied to the measured revision.

* [The six whole programs](RUNTIME.md) include times in milliseconds, user counters, placement sensitivity, compiler defaults and the actual jumps in Lua at this revision.
* [The instruction counts](CLASSES.md) show where the executables differ and how often the direct jumps to Lua's shared indirect jump execute.
* [The four static programs](STATIC.md) include both FTLC levels, equivalent work and the effect of source or link order.
* [The fixed #5520 budget](BUDGET.md) covers SQLite as a single translation unit. Buster took 36.160 ms against Clang's 6,085.608 ms. The user and kernel counts sum to 199.17 million cycles against the original 251.9 million. The 1% gate on a compiler change is separate.
* [The published measurements](HISTORY.md) include the finished register design, promotion and static label storage. They use their own revisions and controls. [Seven cold-compile comparisons](HANDOFF.md) complete the data from the earlier handoff.
* [The reproduction steps](REPRODUCE.md), [input checks](STAGING.md) and [checks on previous records](RECHECK.md) give the sources, hashes, compiler options, verification procedures, hardware and raw data.

The reference versions are Clang 23.1.4, GCC 14.2.0 and FTLC 0.4.24. All work is single threaded. Every measured program passed its output checks. The eight dynamic layouts cover 3,200 samples. The static comparison covers another 1,472 across two or three orders. The older [loop and domain-specific compiler studies](../wavefront-opt-stage0-5520-2026-12-22/) retain their original revisions and dates.
