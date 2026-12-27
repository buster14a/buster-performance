# Static executables from C

On the 9700X the four programs from Buster -O2 took **1.277× the wall time of FTLC -O3**. The largest difference was Lua at 209.06 versus 134.05 ms. At -O0 Buster took 0.851× FTLC's time across the four. The comparisons use static executables throughout.

| Elapsed ms | SQLite speedtest1 | Lua, five scripts | bzip2 | zlib | Wall ratio | User cycles ratio |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Buster -O2 | 271.650 | 209.059 | 67.481 | 99.106 | 1.0000 | 1.0000 |
| Buster -O0 | 391.568 | 304.398 | 92.969 | 104.778 | 0.7563 | 0.7551 |
| Clang -O2 | 215.758 | 158.655 | 60.902 | 82.596 | 1.2187 | 1.2199 |
| GCC -O2 | 210.170 | 160.743 | 57.801 | 84.419 | 1.2320 | 1.2327 |
| Clang -O3 | 216.006 | 158.106 | 60.787 | 83.973 | 1.2149 | 1.2153 |
| GCC -O3 | 209.057 | 154.988 | 58.889 | 83.877 | 1.2412 | 1.2430 |
| FTLC -O3 | 218.668 | 134.046 | 58.498 | 83.324 | 1.2769 | 1.2758 |
| FTLC -O0 | 465.037 | 372.122 | 106.522 | 120.066 | 0.6436 | 0.6403 |

The first four numbers are absolute wall times. The final two columns divide Buster -O2 by that row's compiler, taking the geometric mean across four programs. Every compiler targets x86-64 on one worker. FTLC is [0.4.24 at `2233c5577`](https://github.com/rysana-os/ftlc/commit/2233c5577e30965c7735b2ea15bb3e5c34c0a0a5). It gets the same C sources and the same inputs and supplies its own runtime. The other compilers use the same staged glibc. FTLC works from all sources together, while the other drivers compile individual units and then link them. These differences are part of the end-to-end comparison.

## Comparing the two optimization levels

| Buster / FTLC | SQLite speedtest1 | Lua, five scripts | bzip2 | zlib | Four |
| --- | ---: | ---: | ---: | ---: | ---: |
| Buster -O2 / FTLC -O3 | 1.2423 | 1.5596 | 1.1536 | 1.1894 | 1.2769 |
| Buster -O0 / FTLC -O0 | 0.8420 | 0.8180 | 0.8728 | 0.8727 | 0.8511 |

These are Buster elapsed time / FTLC elapsed time. The -O0 row compares both unoptimized drivers. It has a different numerator from the -O0 entries above.

## Link order and counters

| Program | Buster -O2 / FTLC -O3 | Order 0 | Order 1 | Order 2 | User cycles | Instructions | Branches | Misses |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite speedtest1 | 1.2423 | 1.2435 | 1.2411 | — | 1.238 | 1.386 | 1.132 | 1.020 |
| Lua, five scripts | 1.5596 | 1.5700 | 1.5415 | 1.5676 | 1.559 | 1.608 | 1.441 | 1.443 |
| bzip2 | 1.1536 | 1.1415 | 1.1609 | 1.1584 | 1.153 | 1.611 | 1.212 | 1.011 |
| zlib | 1.1894 | 1.1857 | 1.1877 | 1.1948 | 1.190 | 1.786 | 1.208 | 1.177 |
| arithmetic | 1.4311 | 1.4466 | 1.4155 | 1.4313 | 1.430 | 1.486 | 1.153 | 10.683 |
| calls | 1.1311 | 1.1463 | 1.1274 | 1.1199 | 1.124 | 1.422 | 1.280 | 1.745 |
| closures | 1.6681 | 1.6771 | 1.6555 | 1.6716 | 1.672 | 1.727 | 1.465 | 1.473 |
| strings | 1.8146 | 1.8191 | 1.8043 | 1.8206 | 1.828 | 1.649 | 1.753 | 1.197 |
| tables | 1.6123 | 1.6218 | 1.5692 | 1.6467 | 1.606 | 1.691 | 1.491 | 1.009 |

The first four numbers divide Buster -O2 by FTLC -O3 in wall time. The last four divide their user counters. The first is a geometric mean over orders. In each order I took the median of eight interleaved rounds per compiler and script, then summed the five Lua script medians. Order zero is the build order. Order one reverses it. Order two permutes the sources or objects and applies only to programs with more than two units. Code addresses are free to differ. The orders describe a small set of placements.

* On Lua, Buster retired 5.57 billion instructions and FTLC retired 3.46 billion. The Buster -O2 / FTLC -O3 wall ratio was between 1.54 and 1.58 in every order.
* On `arithmetic` the large misprediction ratio comes from about 291,000 misses against 27,000. At 25.6–35 cycles per miss, the difference would cost roughly 6.8–9.2 million cycles against a user-cycle difference of 60.7 million. On `strings`, the cycle difference was 106.5 million with only about 94,000 extra misses. Fewer instructions and the cost of the different runtime libraries both warrant attention. The counters alone cannot separate them.
* FTLC -O3 took 134.05 ms on Lua against Clang -O2's 158.66. On SQLite it took 218.67 ms against Clang's 215.76. The Lua difference does not extend to every program.

[The raw samples and turn logs](static) have 512, 512 and 448 timed invocations. They all passed their output checks. I verified the interleaving and counter coverage and independently recomputed all 2,016 numeric entries in [the program report](static/programs.tsv). The four counters ran for all of their enabled time. The [staging checks](STAGING.md) include preflight tests, restrictions on FTLC, compression round trips and why the two RAD cases were excluded. The [procedure](REPRODUCE.md) covers the common target, link orders, libraries and measurements. Keep these results separate from the [dynamic comparison](RUNTIME.md).
