# buster-wf-cc: splices in digraphs and with blanks, unclosed comments (buster #5937, #5980, #6185), 2026-12-23

Main `413a64d2e` against `481b115c2` on the Ryzen 7 9700X, under its lock, with the scripts of
[the record of #5968](../wavefront-5968-splice-comment-2026-12-23/README.md): eight pads in both arms, eight fresh copies an arm.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | main again, mean | main copies' spread, max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0051 | 1.0026 | 1.0005 | 1.0027 | 1.0049 | 0.9938 | 1.0014 | 1.0006 | **1.0014** | 1.0000 | 3.55% |
| lua33 | 1.0015 | 1.0108 | 0.9991 | 1.0022 | 1.0010 | 0.9987 | 0.9960 | 1.0091 | **1.0023** | 1.0008 | 0.74% |
| musl1336 | 0.9959 | 1.0019 | 0.9970 | 0.9967 | 1.0018 | 1.0025 | 0.9958 | 1.0047 | **0.9995** | 1.0009 | 1.06% |
| ctest220 | 1.0069 | 1.0110 | 1.0064 | 1.0045 | 1.0065 | 1.0094 | 1.0065 | 1.0103 | **1.0077** | 1.0075 | 0.82% |
| raddbg | 1.0023 | 1.0023 | 1.0044 | 1.0020 | 0.9999 | 0.9986 | 1.0019 | 0.9997 | **1.0014** | 1.0001 | 0.41% |
| radbin | 1.0026 | 1.0052 | 1.0047 | 1.0016 | 1.0016 | 1.0017 | 0.9997 | 1.0021 | **1.0024** | 1.0004 | 1.25% |
| lnk | 1.0057 | 1.0034 | 1.0035 | 0.9995 | 0.9993 | 1.0005 | 1.0008 | 1.0003 | **1.0016** | 1.0001 | 1.90% |

c-testsuite and Lua again in the order main, head, head, main, which cancels an arm's place in the round (`abba*.sh`), mean of the
heads over the mean of the mains:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| ctest220 | 0.9989 | 1.0034 | 1.0008 | 0.9996 | 0.9994 | 1.0025 | 0.9992 | 1.0025 | **1.0008** |
| lua33 | 1.0017 | 1.0116 | 0.9973 | 1.0024 | 1.0007 | 0.9983 | 0.9952 | 1.0076 | **1.0018** |

Lua's 1.0116 at p528 repeats, and is where the code landed: the changed functions moved what follows them, so the arms' layouts differ at
each pad, the ratios fall on both sides of 1, and the instructions are the same at every pad.

At p0 (`perf.log`, main to head): `sqlite3.c` 101.94 M to 102.38 M user instructions (+0.43%), 45.07 M cycles both; Lua 85.58 M to
85.71 M (+0.16%), 37.60 M to 37.59 M cycles; c-testsuite 21.34 M to 21.37 M (+0.14%), 9.29 M to 9.30 M cycles.

Every mean is within the 1% gate. The objects of `sqlite3.c`, Lua, c-testsuite and musl are byte-identical.

## The final head, `79fda6ab2`

The review of buster#6214 asked to recover Lua's p528. The first head had inlined a directive scan twice (`wf_warp_directive_line`
1,896 to 3,913 bytes) and grown `wf_lex_tile_core` from 4,232 to 5,080, which moved the hot expander behind it by 832 bytes in its
page. `79fda6ab2` keeps one copy (2,065) and moves the rare checks to the tail section (4,418; 192 bytes). `head-79fda6ab2/` is the
whole experiment again against main `413a64d2e`, eight fresh copies an arm.

Standard order:

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | main again, mean | main copies' spread, max |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0025 | 0.9959 | 0.9997 | 1.0005 | 1.0045 | 0.9973 | 1.0031 | 1.0011 | **1.0006** | 0.9998 | 2.84% |
| lua33 | 1.0077 | 1.0017 | 1.0032 | 0.9996 | 1.0000 | 0.9961 | 0.9937 | 1.0085 | **1.0013** | 1.0006 | 1.11% |
| musl1336 | 0.9990 | 1.0006 | 0.9962 | 0.9993 | 1.0033 | 1.0002 | 0.9971 | 1.0034 | **0.9999** | 1.0004 | 0.88% |
| ctest220 | 1.0067 | 1.0083 | 1.0103 | 1.0024 | 1.0075 | 1.0080 | 1.0036 | 1.0079 | **1.0068** | 1.0068 | 0.94% |
| raddbg | 1.0029 | 0.9996 | 1.0003 | 1.0003 | 1.0018 | 1.0007 | 0.9998 | 0.9995 | **1.0006** | 0.9999 | 1.65% |
| radbin | 1.0008 | 0.9974 | 1.0038 | 0.9997 | 1.0014 | 1.0009 | 1.0017 | 1.0010 | **1.0008** | 0.9994 | 1.48% |
| lnk | 1.0019 | 0.9998 | 1.0061 | 1.0009 | 1.0030 | 0.9988 | 1.0022 | 1.0009 | **1.0017** | 1.0004 | 0.63% |

Order main, head, head, main (`abba2.sh`), for `buster-wf-cc` and for `buster-wf-opt -O2` built from the same trees at the same pads:

```text
ab-ctest.log p0:1.0004 p528:1.0028 p1056:1.0017 p1584:0.9979 p2112:1.0021 p2640:1.0013 p3168:0.9975 p3696:1.0038 mean 1.0009
ab-lua-O2.log p0:1.0005 p528:1.0000 p2112:1.0025 p2640:1.0015 p1056:1.0008 p1584:1.0007 p3168:0.9983 p3696:0.9987 mean 1.0004
ab-lua.log p0:1.0063 p528:1.0026 p1056:0.9999 p1584:0.9996 p2112:1.0006 p2640:0.9943 p3168:0.9947 p3696:1.0076 mean 1.0007
ab-sqlite-O2.log p0:0.9995 p528:1.0044 p1056:0.9995 p1584:0.9947 p2112:1.0026 p2640:1.0035 p3168:0.9984 p3696:0.9947 mean 0.9997
```

Every balanced placement is within 0.8%, Lua's p528 at 1.0026. In the standard order c-testsuite reads 1.0103 at p1056 where main against
itself averages 1.0068; balanced it reads 1.0017. At p0: `sqlite3.c` 101.94 M to 102.33 M instructions (+0.39%), Lua 85.58 M to 85.70 M
(+0.14%), c-testsuite 21.34 M to 21.37 M (+0.12%).
