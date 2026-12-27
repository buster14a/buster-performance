# Building the six programs

Across the six source-to-object builds, Clang -O2 took **77.41×** and GCC -O2 took **127.33×** the wall time of Buster -O2. That comparison excludes linking. On the four programs FTLC can build from the same C sources, the complete static build took 3.50× as long with FTLC -O3 as with Buster -O2. These are geometric means, with equal weight per program.

## How to read the times

All the build ratios on this page divide **peer time by Buster time**. Above one, Buster finishes the build sooner. [Execution time](RUNTIME.md) answers a separate question, with Buster in the numerator. The [fixed cost target](BUDGET.md) concerns compiling just the SQLite amalgamation with the project's cold compile procedure. None of the peer ratios relaxes the 1% gate for changes to Buster.

The Ryzen 7 9700X ran one process chain at a time on CPU 2. Each build starts from sources and writes the objects or executable. It uses warm filesystem caches and new compiler processes. I summed elapsed times within each build and took the median of those sums. Per-step medians need not add to the build median. The [plan](checks/build.plan), [commands](REPRODUCE.md#timing-the-builds), [tool](tools/compile.c), [raw samples and logs](builds) and [rounds and medians](builds/times.tsv) specify the work.

Every compiler ran in the same five full rounds per program. Both Buster drivers and both FTLC levels have ten additional rounds. The main rows below use all the observations for each compiler. The matched rows use only those five common rounds. Each round covers the same sources in the same order within each program. The compiler order rotates and reverses. Build times include the driver's child processes. Each successful turn ended with artifact checks. Rebuilt radlink objects were compared after [accounting for their build time](STAGING.md).

## C to object files

| Milliseconds | Buster -O2 | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 38.954 | 10.898 | 6391.528 | 11282.621 | 6826.753 | 14914.232 |
| Lua | 43.797 | 29.022 | 1373.147 | 2542.222 | 1402.869 | 3168.005 |
| bzip2 | 9.328 | 5.759 | 704.803 | 1015.389 | 718.530 | 1412.660 |
| zlib | 18.611 | 13.044 | 576.660 | 919.490 | 584.547 | 1191.223 |
| radbin | 27.301 | 11.319 | 3320.559 | 5540.991 | 5327.910 | 9093.958 |
| radlink | 47.503 | 14.101 | 6980.044 | 11033.134 | 11909.347 | 16203.467 |

SQLite covers `sqlite3.c` and `speedtest1.c`, Lua 33 translation units, bzip2 eight and zlib 16. The RAD tools each have one large translation unit. All six compiler settings used `-march=x86-64-v3` for the first four programs and `-march=x86-64` for RAD. There are 3,050 invocations over the 61 files. Buster used `-O2 --opt-strict`. The [untimed checks](STAGING.md) include verification. [The resulting programs](RUNTIME.md) were timed separately.

| Peer ms / Buster -O2 ms | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
| --- | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 0.28 | 164.08 | 289.64 | 175.25 | 382.87 |
| Lua | 0.66 | 31.35 | 58.05 | 32.03 | 72.33 |
| bzip2 | 0.62 | 75.55 | 108.85 | 77.03 | 151.43 |
| zlib | 0.70 | 30.99 | 49.41 | 31.41 | 64.01 |
| radbin | 0.41 | 121.63 | 202.96 | 195.15 | 333.10 |
| radlink | 0.30 | 146.94 | 232.26 | 250.71 | 341.11 |
| Geometric mean | 0.46 | 77.41 | 127.33 | 93.41 | 176.76 |
| Matched rounds only | 0.46 | 75.70 | 124.51 | 91.35 | 172.85 |

### Individual translation units

| Control | Measure | Buster -O2 | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | sqlite3.c | 36.417 | 9.659 | 6275.981 | 11018.478 | 6710.724 | 14622.793 |
| SQLite and driver | speedtest1.c | 2.537 | 1.214 | 115.459 | 263.618 | 116.046 | 291.439 |
| Lua | lvm.c | 3.288 | 1.823 | 146.902 | 385.242 | 158.292 | 399.314 |

### Buster's build variation and counters

| Buster -O2 | Matched ms | All ms | Min–max ms | User M cycles | M instructions | User ms | System ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 39.549 | 38.954 | 38.609–40.580 | 196.60 | 412.54 | 37.817 | 2.492 |
| Lua | 44.006 | 43.797 | 43.525–45.211 | 163.48 | 302.89 | 38.145 | 4.790 |
| bzip2 | 9.760 | 9.328 | 9.117–10.728 | 34.73 | 73.63 | 9.029 | 0.672 |
| zlib | 18.743 | 18.611 | 18.138–19.594 | 63.90 | 124.19 | 16.740 | 1.769 |
| radbin | 28.211 | 27.301 | 27.053–29.287 | 130.16 | 341.27 | 24.603 | 3.394 |
| radlink | 48.909 | 47.503 | 47.216–49.446 | 238.25 | 586.77 | 43.735 | 3.373 |

## C to a static executable

| Milliseconds | Buster -O2 | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 | FTLC -O3 | FTLC -O0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 59.381 | 31.434 | 6197.855 | 11109.823 | 6622.643 | 14576.897 | 730.328 | 123.580 |
| Lua | 66.920 | 52.076 | 1352.377 | 2510.625 | 1384.848 | 3123.915 | 256.058 | 50.260 |
| bzip2 | 26.686 | 22.486 | 658.711 | 1014.207 | 674.540 | 1367.179 | 66.762 | 11.992 |
| zlib | 35.850 | 30.198 | 563.514 | 913.708 | 571.480 | 1171.556 | 45.670 | 14.571 |

All four programs target baseline x86-64. Buster, Clang and GCC compiled each file separately. Each used the same staged Clang driver for the final static link. FTLC 0.4.24 compiles and links all the source files in a single invocation with `-j1`. The different numbers of process starts, libraries and linkers are part of this comparison. There are 3,270 invocations. The timing uses order zero for all builds. [The static runtime study](STATIC.md) checks other orders separately and describes the matching inputs, output checks and limitations.

| Peer ms / Buster -O2 ms | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 | FTLC -O3 | FTLC -O0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 0.53 | 104.37 | 187.09 | 111.53 | 245.48 | 12.30 | 2.08 |
| Lua | 0.78 | 20.21 | 37.52 | 20.69 | 46.68 | 3.83 | 0.75 |
| bzip2 | 0.84 | 24.68 | 38.01 | 25.28 | 51.23 | 2.50 | 0.45 |
| zlib | 0.84 | 15.72 | 25.49 | 15.94 | 32.68 | 1.27 | 0.41 |
| Geometric mean | 0.74 | 30.08 | 51.06 | 31.05 | 66.18 | 3.50 | 0.73 |
| Matched rounds only | 0.73 | 30.03 | 50.98 | 31.00 | 66.07 | 3.49 | 0.73 |

At the two unoptimized settings FTLC -O0 took **0.994×** Buster -O0's time, or 0.993× using only the five common rounds. The denominator for this comparison is the unoptimized Buster driver.

The unoptimized mean hides a reversal. SQLite took 3.93× as long to build with FTLC as with Buster. On bzip2 and zlib the **entire** FTLC -O0 build took less time than the common link step alone on the Buster objects. These link costs help explain why compiler-only and full-build ratios differ.

### Link costs

| Control | Measure | Buster -O2 | Buster -O0 | Clang -O2 | GCC -O2 | Clang -O3 | GCC -O3 | FTLC -O3 | FTLC -O0 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | Link only | 19.459 | 19.719 | 19.556 | 19.325 | 19.731 | 19.645 | — | — |
| Lua | Link only | 22.682 | 22.858 | 21.996 | 22.434 | 21.993 | 22.834 | — | — |
| bzip2 | Link only | 16.650 | 16.243 | 16.280 | 16.514 | 16.094 | 16.529 | — | — |
| zlib | Link only | 16.769 | 16.761 | 15.844 | 16.588 | 15.829 | 16.730 | — | — |

FTLC has no separate link sample. Subtracting another compiler's link time would not establish FTLC's time to produce objects.

### Buster's build variation and counters

| Buster -O2 | Matched ms | All ms | Min–max ms | User M cycles | M instructions | User ms | System ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| SQLite and driver | 59.469 | 59.381 | 58.575–60.457 | 257.98 | 514.49 | 46.259 | 12.839 |
| Lua | 66.909 | 66.920 | 66.442–67.311 | 231.14 | 427.63 | 51.027 | 14.885 |
| bzip2 | 26.508 | 26.686 | 26.123–27.122 | 84.99 | 160.73 | 15.644 | 10.894 |
| zlib | 36.290 | 35.850 | 35.564–36.645 | 114.03 | 212.42 | 26.859 | 8.403 |

## Cross-checks

The [reader](tools/rollup.c) agreed byte for byte under Clang, GCC and Clang with ASan and UBSan. Independent sums of the raw fields checked 10,556 reported numeric values. Across 25,280 counter readings, running time equaled enabled time. The user cycle ratios for Clang and GCC -O2 over Buster -O2 were 97.66× and 163.05× for objects. Including static links they were 44.79× and 78.11× for the four portable programs. FTLC -O3 consumed 5.34× as many user cycles as Buster -O2 on that set. Counters include each invocation's descendants. The wall comparisons also include kernel work and time waiting for the system.
