# Files with CR LF read as fast as before (buster#6945)

[buster#6945](https://github.com/buster14a/buster/pull/6945) gives files whose lines end with CR LF the lexer core, the directive reader and the
line count of every other file. Since buster#6858 each such file had a core of its own that was compiled as cold code, a scan of its own and the slow way for each
directive line: the RAD Debugger's units had become 2 to 4% slower.

Ryzen 7 9700X, `wf_bench --sweep` at eight placements, times after the build itself, below 1 is faster. The limit is 1.01 in every cell.

**`buster-cc`**, head `a07ecb289` over its base `0ec2b18bc` (all eight corpora):

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9941 (17 rounds) | 1.0054 (21 rounds) | 0.9999 (15 rounds) | 1.0037 (17 rounds) | 1.0041 (19 rounds) | 1.0051 (19 rounds) | 1.0007 (17 rounds) | 0.9982 (15 rounds) | **1.0014** | 1.0054 | 0.9978 | 2.78% |
| shell | 1.0001 (19 rounds) | 0.9996 (17 rounds) | 0.9992 (17 rounds) | 1.0052 (21 rounds) | 1.0021 (19 rounds) | 1.0052 (19 rounds) | 0.9951 (17 rounds) | 1.0074 | **1.0017** | 1.0074 | 1.0009 | 1.55% |
| lua33 | 0.9993 (17 rounds) | 1.0050 (19 rounds) | 0.9990 (17 rounds) | 1.0024 (17 rounds) | 1.0059 (23 rounds) | 1.0011 (15 rounds) | 0.9990 (15 rounds) | 0.9995 (17 rounds) | **1.0014** | 1.0059 | 1.0011 | 0.58% |
| musl1336 | 1.0068 | 1.0066 | 0.9987 (17 rounds) | 0.9977 (19 rounds) | 1.0015 (19 rounds) | 0.9991 (21 rounds) | 1.0059 (21 rounds) | 0.9948 (17 rounds) | **1.0014** | 1.0068 | 1.0001 | 0.70% |
| ctest220 | 1.0019 (21 rounds) | 0.9986 (19 rounds) | 0.9990 (17 rounds) | 1.0009 (19 rounds) | 1.0052 (23 rounds) | 0.9978 (19 rounds) | 0.9977 (19 rounds) | 1.0032 (21 rounds) | **1.0005** | 1.0052 | 1.0070 | 1.49% |
| raddbg | 0.9863 (17 rounds) | 0.9857 (15 rounds) | 0.9871 (15 rounds) | 0.9898 (19 rounds) | 0.9886 (19 rounds) | 0.9868 (15 rounds) | 0.9884 (15 rounds) | 0.9858 (19 rounds) | **0.9873** | 0.9898 | 1.0004 | 0.38% |
| radbin | 0.9883 (17 rounds) | 0.9909 (17 rounds) | 0.9891 (15 rounds) | 0.9912 (21 rounds) | 0.9901 (19 rounds) | 0.9854 (17 rounds) | 0.9871 (17 rounds) | 0.9882 (21 rounds) | **0.9888** | 0.9912 | 0.9982 | 1.38% |
| lnk | 0.9912 (17 rounds) | 0.9926 (17 rounds) | 0.9950 (17 rounds) | 0.9920 (21 rounds) | 0.9941 (17 rounds) | 0.9911 (15 rounds) | 0.9889 (15 rounds) | 0.9902 (23 rounds) | **0.9919** | 0.9950 | 0.9997 | 1.31% |

**`buster-opt -O2`**, head `5ce8cc1ba` (the same change with main `3ee23462c` merged) over `3ee23462c`:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 0.9992 (15 rounds) | 1.0055 (19 rounds) | 0.9984 (17 rounds) | 1.0036 (15 rounds) | 0.9963 (15 rounds) | 1.0000 (19 rounds) | 0.9974 (15 rounds) | 1.0029 (15 rounds) | **1.0004** | 1.0055 | 1.0009 | 0.49% |
| shell | 1.0006 (15 rounds) | 1.0033 (15 rounds) | 1.0009 (15 rounds) | 0.9984 (15 rounds) | 1.0004 (17 rounds) | 0.9988 (15 rounds) | 1.0021 (17 rounds) | 1.0028 (17 rounds) | **1.0009** | 1.0033 | 1.0008 | 1.11% |

Both are within the limit. The slowest cell reads 1.0074 (shell.c, `buster-cc`); raddbg, radbin and lnk gain 1.3, 1.1 and 0.8%.

The head that was reviewed last, `a8d2c164c`, has main `cca7475af` merged and one more caller of the line count. It wasn't timed again: neither side's hot code differs from what was measured by more than
main's own changes, which are on both sides.

`buster-cc/` and `buster-opt/` have what the command wrote: the raw samples, the log with the controls, the revisions and the manifest with the hashes of the inputs and programs.
