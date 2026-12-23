# buster-wf-cc: splices in comment ends, before #define names and in pragmas (buster #5968, #5969, #5970), 2026-12-23

Main `9dd989d2e` against head `c03b28053` on the Ryzen 7 9700X, under its lock. The change adds one AND a vector to the
comment scans, and one compare a comment where the lexer finds one whole in a 64-byte block or leaves one open at its end.

- `build.sh` builds both trees at the eight standard pads with the staged Clang, the Zen 5 flags and each tree's
  `drivers.flags`. `wf_bench` is head's with `--copies 4` in place of 1. `--check-placements`: distinct in each arm. The
  changed functions moved what follows them, so pads differ between the arms and only the ratios over the sweep count.
- `run.sh` is one hold: the seven corpora at one pad, main, head and main again, 11 rounds, each arm twice in a row, CPU 2.
  `hold.sh` took the eight holds. The logs keep the summaries, without the samples.
- `perf.sh` counted p0 in one hold (`perf.log`).

Head to main, after itself, each arm the mean of 4 fresh copies:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | main again, mean | main copies' spread, max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9996 | 1.0070 | 1.0045 | 1.0004 | 1.0015 | 1.0049 | 1.0049 | 1.0025 | **1.0032** | 1.0004 | 1.16% |
| lua33 | 0.9961 | 1.0044 | 1.0050 | 1.0046 | 1.0021 | 1.0049 | 1.0093 | 1.0011 | **1.0034** | 1.0020 | 0.67% |
| musl1336 | 0.9967 | 1.0033 | 1.0044 | 0.9983 | 1.0026 | 1.0026 | 1.0018 | 0.9977 | **1.0009** | 1.0002 | 0.98% |
| ctest220 | 1.0068 | 1.0084 | 1.0083 | 1.0032 | 1.0056 | 1.0125 | 1.0115 | 1.0067 | **1.0079** | 1.0063 | 1.02% |
| raddbg | 1.0027 | 0.9975 | 1.0006 | 1.0021 | 1.0034 | 1.0006 | 1.0022 | 0.9982 | **1.0009** | 1.0001 | 1.66% |
| radbin | 1.0019 | 1.0035 | 1.0011 | 0.9987 | 1.0032 | 1.0015 | 1.0030 | 0.9961 | **1.0011** | 0.9999 | 0.78% |
| lnk | 0.9982 | 1.0017 | 0.9997 | 0.9993 | 1.0007 | 1.0002 | 1.0023 | 0.9993 | **1.0002** | 0.9986 | 2.12% |

User instructions at p0 (15 runs, three rounds, equal to within 300): `sqlite3.c` 101,399,295 to 101,749,515 (+0.35%), Lua's 33 units
85,274,162 to 85,389,389 (+0.14%), c-testsuite 21,285,135 to 21,308,777 (+0.11%). Branch misses: 643.7 K to 640.2 K, 482.6 K to
474.6 K, 104.7 K to 104.4 K.

Every corpus is within the 1% gate. The objects of `sqlite3.c`, Lua, c-testsuite and musl are byte-identical.

## Second sweep: head `97ae888ad`, 8 fresh copies an arm

The review of buster#6184 asked for c-testsuite's placements above 1% again. The head had changed as well, so `head-97ae888ad/`
repeats the whole sweep, with `--copies 8`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | main again, mean | main copies' spread, max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0054 | 1.0050 | 1.0031 | 0.9953 | 1.0043 | 1.0055 | 1.0035 | 1.0003 | **1.0028** | 1.0003 | 1.12% |
| lua33 | 1.0031 | 1.0071 | 1.0014 | 1.0018 | 1.0022 | 1.0011 | 1.0056 | 1.0002 | **1.0028** | 1.0002 | 2.37% |
| musl1336 | 1.0059 | 1.0029 | 1.0050 | 0.9997 | 0.9996 | 1.0045 | 1.0032 | 0.9994 | **1.0025** | 1.0004 | 1.05% |
| ctest220 | 1.0086 | 1.0058 | 1.0083 | 1.0032 | 1.0086 | 1.0092 | 1.0109 | 1.0095 | **1.0080** | 1.0064 | 1.38% |
| raddbg | 1.0045 | 0.9987 | 0.9984 | 0.9981 | 1.0018 | 1.0025 | 0.9996 | 0.9972 | **1.0001** | 1.0001 | 1.16% |
| radbin | 1.0045 | 1.0016 | 1.0006 | 1.0007 | 1.0015 | 1.0044 | 1.0006 | 0.9963 | **1.0013** | 1.0002 | 1.22% |
| lnk | 1.0029 | 1.0004 | 0.9989 | 0.9973 | 1.0038 | 1.0061 | 1.0013 | 0.9947 | **1.0007** | 0.9994 | 3.24% |

c-testsuite still reads above 1% at one placement, and main against itself reads 1.0064 there at every placement alike: the round's
first arm is faster, whatever its code. `abba.sh` therefore runs the arms main, head, head, main (8 copies each, 25 rounds), so
that the place in the round cancels. Mean of the two heads over the mean of the two mains, p0 to p3696:
1.0028, 1.0023, 1.0015, 0.9987, 1.0036, 1.0008, 1.0040, 1.0021; mean **1.0020**, highest 1.0040, with the second main at 1.0055 to
1.0090 of the first. That agrees with the counts at p0 above (+0.11% instructions, +0.2% cycles).
