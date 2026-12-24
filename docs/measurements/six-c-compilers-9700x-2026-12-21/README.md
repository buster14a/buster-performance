# Reference benchmark: six C compilers, single-threaded compilation on Ryzen 7 9700X

Reference measurement for [buster14a/buster#5707](https://github.com/buster14a/buster/issues/5707).
This is a measurement record, not a compiler change. It compares **GCC 16.2.1**, **Clang 23.1.1**,
**TinyCC 0.9.28rc**, **Buster Wavefront** (`buster-wf-cc` at `095f41335f2e78a7b631d8c641a2730604937694`),
**Cuik** (`a7677f74e5391dcc7fdedad61468f4f207c9998f`) and **Lance** (`57f7747cd6293cc7879cf0f073938a82f767c5a6`)
on source-to-object compilation of Buster's pinned portfolio on Benchpress (Ryzen 7 9700X, Linux
6.18.50-2-lts, glibc 2.44).

The headline is nonoptimizing source-to-object compilation on one pinned physical core (CPU 2):

- SQLite 3.53.2 amalgamation (`sqlite3.c`) and shell (`shell.c`);
- Lua 5.4.8, 33 translation units (`lua33`): fresh process per TU, and a separate native batch row;
- musl 1.2.5, 1,336 basename-unique translation units (`musl1336`): fresh process per TU and a separate
  native batch row;
- c-testsuite at `5c7275656d751de0e68b2d340a95b5681858ed07`, 220 single-exec programs (`ctest220`): fresh
  process per TU and a separate native batch row.

The RAD Debugger at `5b0d5f67a46af5fffa52322e95a116dabf393103` supplies five unity sources
(`raddbg_main.c`, `radbin_main.c`, `lnk.c`, `raddbg_server_main.c`, `metagen_main.c`). They are reported in
a **separate unity table**, never mixed into the non-unity headline. Preprocessing-only, syntax-only,
link, JIT and generated-code execution results are not in the headline.

`cells.tsv` is the machine-readable result table: one row per compiler/row/mode (including partial,
unsupported and batch-failed statuses, and the separately labeled matched-subset rows). Its columns are
`group`, `row`, `project`, `unity`, `mode`, `compiler`, `status`, `tu_total`, `tu_compiled`, `tu_run`,
`source_bytes_total`, `source_bytes_run`, `rounds`, `wall_ms_median`, `wall_ms_min`, `wall_ms_max`, `gbs`,
`user_ms_median`, `sys_ms_median`, `cycles_median`, `instructions_median`, `maxrss_kb_median`,
`object_files`, `object_bytes`, `validation`, `validation_checked`, `validation_usable`, `time_vs_clang`,
`speed_vs_clang` and `detail`; `-` marks a field not measured for that row. Raw samples are in `raw/`,
exact flags in `flags/`, manifests and hashes in `manifests/` and `manifest.tsv`, and the harness and
analysis sources in `scripts/`.

## What this record supports

Corrected on 2026-12-24 after the
[methodology review](https://github.com/buster14a/buster/issues/5707#issuecomment-7935819024); only this text
changed, not the measurements.

- **It supports the large ratios on the complete rows.** Clang's median time is 21.6 to 494.9 times Buster's: 21.6
  for Lua with a fresh process per unit, and at least 36 on every other complete row.
- **It cannot support a 1% claim,** nor a ranking of arms that are close to each other. It has 3 to 5 measured
  rounds, one layout and one file of Buster, and a control that depends on what ran before it (below).
- **The matched subsets rank nothing.** They keep 154 of 220 c-testsuite units, 16 of 1,336 musl units and 3 of 33
  Lua units. Their tables stay as a record of what was measured.

## Results

### Headline result

On every complete non-unity project row, Buster Wavefront 0C has the lowest median wall time:
`sqlite3` 10.14 ms (0.937 GB/s) against Clang 536.27 ms (52.9× faster), GCC 1,846.78 ms and TCC
36.38 ms; `shell` 3.98 ms (0.297 GB/s) against Clang 163.24 ms (41.1×); Lua fresh 26.80 ms against Clang
579.28 ms (21.6×) and Lua batch 8.62 ms against 572.49 ms (66.4×); c-testsuite fresh 32.56 ms against
1,747.45 ms (53.7×) and batch 3.36 ms against 1,661.44 ms (494.9×); musl fresh 334.46 ms against
12,173.28 ms (36.4×) and batch 28.40 ms against 11,838.90 ms (416.8×). (The three Buster musl-batch
measured rounds read 28.04, 28.40 and 53.56 ms; the discarded warmup read 31.78 ms.) GCC is faster than Clang on musl
fresh/batch (0.72×/0.71× wall), but slower on SQLite, the shell and Lua; TCC is faster than
Clang on every complete row (0.10× down to 0.02×).

The RAD Debugger unity rows are separate and not comparable in GB/s to non-unity rows (their small
manifest `.c` files include the rest of the source tree and headers): Buster is 35.10 ms on `raddbg`
(77.9× faster than Clang's 2,734.01 ms), 10.50 ms on `radbin` (45.7×), 13.24 ms on `lnk` (60.9×),
7.32 ms on `raddbg_server` (37.1×) and 6.27 ms on `metagen` (36.2×); GCC is 1.9–3.4× slower than Clang.

The same-binary control (`clang-control` = `/usr/bin/clang`, separate output directory) is **confounded by what
ran before it** and does not measure this run's noise. The rotation puts it directly after `clang`, the same
executable, in every round except those where it goes first. Its median over Clang's is 0.989–1.005 on the
complete headline rows, and 1.004 (`ctest220`, 154 TUs), 0.965 (`musl1336`, 16 TUs) and 0.880 (`lua33`, 3 TUs)
on the matched subsets. On the two smallest subsets that is mostly the predecessor. Each round's control time over
Clang's median, from `raw/timing-*.tsv`:

| Matched row | After `clang` (4 rounds) | After `gcc` (1 round) |
| --- | --- | --- |
| `lua33`, 3 TUs | 0.860–0.882 | 0.996 |
| `musl1336`, 16 TUs | 0.964–0.968 | 1.005 |

The complete rows show no such large effect (single rounds read 0.987–1.008 after any predecessor), but one or two
rounds after another arm are too few to separate it from noise there. The ratios quoted above are far larger than
either. The perf-counter columns
come from the separate one-round counter pass (user+kernel cycles/instructions over the process tree);
for example Buster's `sqlite3` run is 55.2 M cycles / 110.2 M instructions against Clang's 2,947.8 M /
6,326.3 M, matching its 53× wall advantage. Full per-cell values, both ratios and min–max spread, are in
`cells.tsv`.

### Non-unity complete rows: fresh process per TU (single-TU rows included)
| Row | TUs | Source bytes | Compiler | Wall ms median (min–max) | GB/s | vs Clang time | CPU user / sys ms | Cycles M / Instr M | Peak RSS | Objects (n, bytes) | Validation |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| sqlite3 | 1 | 9507037 | gcc | 1846.776 (1842.050–1856.038) | 0.005148 | 3.44× | 1816.0 / 26.7 | 10249.1 / 23422.9 | 302.9 MB | 1 / 1.48 MB | pass |
| sqlite3 | 1 | 9507037 | clang | 536.268 (533.771–537.663) | 0.0177 | 1.00× | 513.6 / 20.0 | 2947.8 / 6326.3 | 184.9 MB | 1 / 1.54 MB | pass |
| sqlite3 | 1 | 9507037 | clang-control | 534.150 (533.183–535.614) | 0.0178 | 1.00× | 510.7 / 20.0 | 2932.4 / 6326.4 | 184.9 MB | 1 / 1.54 MB | pass |
| sqlite3 | 1 | 9507037 | tcc | 36.380 (36.147–36.848) | 0.261 | 0.07× | 32.9 / 3.3 | 201.2 / 481.1 | 12.6 MB | 1 / 2.06 MB | pass |
| sqlite3 | 1 | 9507037 | buster | 10.143 (10.070–10.225) | 0.937 | 0.02× | 10.1 / 0.0 | 55.2 / 110.2 | 23.2 MB | 1 / 1.57 MB | pass |
| shell | 1 | 1182638 | gcc | 484.289 (482.191–484.849) | 0.002442 | 2.97× | 473.4 / 9.9 | 2677.5 / 6574.8 | 129.8 MB | 1 / 579.6 KB | pass |
| shell | 1 | 1182638 | clang | 163.242 (162.957–164.244) | 0.007245 | 1.00× | 151.3 / 9.9 | 886.2 / 1931.4 | 122.2 MB | 1 / 632.6 KB | pass |
| shell | 1 | 1182638 | clang-control | 163.350 (163.281–163.793) | 0.007240 | 1.00× | 151.7 / 9.9 | 884.5 / 1935.7 | 122.2 MB | 1 / 632.6 KB | pass |
| shell | 1 | 1182638 | tcc | 11.742 (11.735–11.788) | 0.101 | 0.07× | 8.8 / 2.9 | 65.0 / 163.8 | 12.3 MB | 1 / 787.6 KB | pass |
| shell | 1 | 1182638 | buster | 3.976 (3.925–4.059) | 0.297 | 0.02× | 2.0 / 2.0 | 21.5 / 41.0 | 13.2 MB | 1 / 611.6 KB | pass |
| lua33 | 33 | 702440 | gcc | 846.766 (846.519–847.666) | 0.000830 | 1.46× | 798.3 / 46.0 | 4659.4 / 11018.9 | 71.3 MB | 33 / 572.6 KB | pass |
| lua33 | 33 | 702440 | clang | 579.282 (579.061–580.385) | 0.001213 | 1.00× | 467.0 / 104.5 | 3085.7 / 5547.4 | 106.8 MB | 33 / 622.9 KB | pass |
| lua33 | 33 | 702440 | clang-control | 576.051 (574.141–580.464) | 0.001219 | 0.99× | 458.2 / 108.4 | 3105.8 / 5549.6 | 106.8 MB | 33 / 622.9 KB | pass |
| lua33 | 33 | 702440 | tcc | 55.361 (55.245–55.427) | 0.0127 | 0.10× | 50.5 / 4.1 | 308.2 / 679.0 | 12.3 MB | 33 / 685.3 KB | pass |
| lua33 | 33 | 702440 | buster | 26.799 (26.621–27.088) | 0.0262 | 0.05× | 23.3 / 3.0 | 150.0 / 287.6 | 12.3 MB | 33 / 599.6 KB | pass |
| ctest220 | 220 | 99776 | clang | 1747.452 (1733.437–1763.474) | 0.000057 | 1.00× | 1187.1 / 539.3 | 9165.5 / 15728.2 | 100.2 MB | 220 / 383.7 KB | pass |
| ctest220 | 220 | 99776 | clang-control | 1739.387 (1727.922–1747.617) | 0.000057 | 1.00× | 1166.5 / 557.5 | 9153.0 / 15722.5 | 100.2 MB | 220 / 383.7 KB | pass |
| ctest220 | 220 | 99776 | tcc | 93.016 (92.825–93.175) | 0.001073 | 0.05× | 83.4 / 5.9 | 663.4 / 1402.0 | 42.6 MB | 220 / 426.8 KB | pass |
| ctest220 | 220 | 99776 | buster | 32.564 (32.345–33.019) | 0.003064 | 0.02× | 29.1 / 1.3 | 337.8 / 907.9 | 42.6 MB | 220 / 484.6 KB | pass |
| musl1336 | 1336 | 1440360 | gcc | 8770.703 (8763.373–8770.896) | 0.000164 | 0.72× | 7757.2 / 956.2 | 57085.8 / 156838.3 | 290.0 MB | 1336 / 3.05 MB | pass |
| musl1336 | 1336 | 1440360 | clang | 12173.284 (12161.666–12184.135) | 0.000118 | 1.00× | 8546.9 / 3524.7 | 80672.2 / 132818.4 | 290.0 MB | 1336 / 2.38 MB | pass |
| musl1336 | 1336 | 1440360 | clang-control | 12041.719 (12014.513–12132.188) | 0.000120 | 0.99× | 8354.4 / 3641.3 | 80641.8 / 132828.6 | 290.0 MB | 1336 / 2.38 MB | pass |
| musl1336 | 1336 | 1440360 | buster | 334.464 (334.006–335.222) | 0.004306 | 0.03× | 300.7 / 16.7 | 8872.2 / 27267.3 | 290.0 MB | 1336 / 3.72 MB | pass |

### Native batch rows: one invocation for the fixed TU manifest
| Row | TUs | Source bytes | Compiler | Wall ms median (min–max) | GB/s | vs Clang time | CPU user / sys ms | Cycles M / Instr M | Peak RSS | Objects (n, bytes) | Validation |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| lua33 | 33 | 702440 | gcc | 836.480 (836.052–836.840) | 0.000840 | 1.46× | 791.3 / 43.6 | 4600.3 / 10927.8 | 71.3 MB | 33 / 572.6 KB | pass |
| lua33 | 33 | 702440 | clang | 572.491 (570.268–573.030) | 0.001227 | 1.00× | 458.6 / 106.7 | 3040.4 / 5481.3 | 105.0 MB | 33 / 622.9 KB | pass |
| lua33 | 33 | 702440 | clang-control | 567.808 (565.787–577.138) | 0.001237 | 0.99× | 436.4 / 125.0 | 3051.4 / 5483.8 | 105.0 MB | 33 / 622.9 KB | pass |
| lua33 | 33 | 702440 | tcc | 42.842 (42.766–42.976) | 0.0164 | 0.07× | 39.4 / 3.3 | 237.6 / 591.0 | 12.3 MB | 33 / 685.3 KB | pass |
| lua33 | 33 | 702440 | buster | 8.624 (8.593–8.757) | 0.0815 | 0.02× | 8.5 / 0.0 | 47.8 / 99.6 | 15.3 MB | 33 / 599.6 KB | pass |
| ctest220 | 220 | 99776 | clang | 1661.438 (1660.163–1672.075) | 0.000060 | 1.00× | 1145.1 / 510.3 | 8594.9 / 14680.9 | 98.5 MB | 220 / 383.7 KB | pass |
| ctest220 | 220 | 99776 | clang-control | 1662.008 (1657.373–1665.671) | 0.000060 | 1.00× | 1119.0 / 538.1 | 8655.4 / 14679.5 | 98.4 MB | 220 / 383.7 KB | pass |
| ctest220 | 220 | 99776 | tcc | 34.072 (33.815–34.444) | 0.002928 | 0.02× | 27.1 / 6.7 | 188.8 / 558.0 | 58.8 MB | 220 / 426.8 KB | pass |
| ctest220 | 220 | 99776 | buster | 3.357 (3.283–3.454) | 0.0297 | 0.00× | 3.3 / 0.0 | 19.9 / 33.8 | 58.8 MB | 220 / 484.6 KB | pass |
| musl1336 | 1336 | 1440360 | gcc | 8350.291 (8347.055–8355.247) | 0.000172 | 0.71× | 7264.2 / 1060.3 | 45016.6 / 129659.0 | 53.0 MB | 1336 / 3.05 MB | pass |
| musl1336 | 1336 | 1440360 | clang | 11838.895 (11805.964–11850.738) | 0.000122 | 1.00× | 8425.5 / 3329.3 | 62229.3 / 108791.8 | 106.9 MB | 1336 / 2.38 MB | pass |
| musl1336 | 1336 | 1440360 | clang-control | 11899.317 (11802.945–11922.738) | 0.000121 | 1.01× | 8521.4 / 3319.9 | 62123.2 / 108779.4 | 106.8 MB | 1336 / 2.38 MB | pass |
| musl1336 | 1336 | 1440360 | buster | 28.401 (28.044–53.559) | 0.0507 | 0.00× | 21.0 / 7.0 | 154.1 / 341.5 | 30.2 MB | 1336 / 3.72 MB | pass |

### RAD Debugger unity source rows (separate from the non-unity headline)
| Row | TUs | Source bytes | Compiler | Wall ms median (min–max) | GB/s | vs Clang time | CPU user / sys ms | Cycles M / Instr M | Peak RSS | Objects (n, bytes) | Validation |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| raddbg | 1 | 44272 | gcc | 5190.493 (5184.260–5205.168) | 0.000009 | 1.90× | 5115.4 / 66.5 | 28724.4 / 78457.8 | 755.1 MB | 1 / 7.15 MB | pass |
| raddbg | 1 | 44272 | clang | 2734.007 (2732.168–2738.566) | 0.000016 | 1.00× | 2657.9 / 70.0 | 15039.4 / 43085.4 | 551.8 MB | 1 / 7.00 MB | pass |
| raddbg | 1 | 44272 | clang-control | 2737.776 (2729.981–2745.436) | 0.000016 | 1.00× | 2633.7 / 93.1 | 15060.5 / 43124.4 | 551.6 MB | 1 / 7.00 MB | pass |
| raddbg | 1 | 44272 | buster | 35.103 (34.778–35.317) | 0.001261 | 0.01× | 25.2 / 9.5 | 188.7 / 512.7 | 67.3 MB | 1 / 7.68 MB | pass |
| radbin | 1 | 2597 | gcc | 1646.040 (1644.476–1647.319) | 0.000002 | 3.43× | 1615.6 / 26.6 | 9118.1 / 24569.1 | 402.7 MB | 1 / 1.54 MB | pass |
| radbin | 1 | 2597 | clang | 480.587 (478.768–483.642) | 0.000005 | 1.00× | 456.5 / 20.0 | 2653.6 / 5974.3 | 194.1 MB | 1 / 1.02 MB | pass |
| radbin | 1 | 2597 | clang-control | 479.566 (479.241–480.495) | 0.000005 | 1.00× | 456.8 / 20.0 | 2638.3 / 5976.4 | 194.1 MB | 1 / 1.02 MB | pass |
| radbin | 1 | 2597 | buster | 10.504 (10.388–10.524) | 0.000247 | 0.02× | 10.3 / 0.0 | 57.3 / 133.4 | 26.0 MB | 1 / 1.09 MB | pass |
| lnk | 1 | 324871 | gcc | 2732.209 (2726.450–2735.769) | 0.000119 | 3.39× | 2688.3 / 34.4 | 15147.9 / 40404.1 | 414.0 MB | 1 / 2.50 MB | pass |
| lnk | 1 | 324871 | clang | 805.728 (805.182–809.399) | 0.000403 | 1.00× | 770.5 / 33.4 | 4430.9 / 9663.5 | 220.3 MB | 1 / 1.87 MB | pass |
| lnk | 1 | 324871 | clang-control | 805.021 (802.499–807.799) | 0.000404 | 1.00× | 776.2 / 26.7 | 4432.7 / 9679.7 | 220.3 MB | 1 / 1.87 MB | pass |
| lnk | 1 | 324871 | buster | 13.236 (13.134–13.501) | 0.0245 | 0.02× | 9.9 / 3.3 | 75.1 / 164.6 | 26.6 MB | 1 / 1.68 MB | pass |
| raddbg_server | 1 | 25605 | gcc | 782.913 (781.904–784.061) | 0.000033 | 2.88× | 760.7 / 20.1 | 4337.3 / 10875.4 | 248.9 MB | 1 / 557.5 KB | pass |
| raddbg_server | 1 | 25605 | clang | 271.491 (270.921–272.136) | 0.000094 | 1.00× | 249.9 / 20.0 | 1479.1 / 3345.9 | 157.2 MB | 1 / 325.5 KB | pass |
| raddbg_server | 1 | 25605 | clang-control | 271.053 (270.291–271.437) | 0.000094 | 1.00× | 249.7 / 20.0 | 1476.5 / 3343.5 | 157.2 MB | 1 / 325.5 KB | pass |
| raddbg_server | 1 | 25605 | buster | 7.323 (7.294–7.385) | 0.003497 | 0.03× | 7.3 / 0.0 | 39.6 / 80.4 | 27.3 MB | 1 / 379.2 KB | pass |
| metagen | 1 | 26984 | gcc | 691.159 (691.059–691.945) | 0.000039 | 3.04× | 663.5 / 26.8 | 3817.6 / 9627.0 | 233.1 MB | 1 / 470.0 KB | pass |
| metagen | 1 | 26984 | clang | 226.986 (226.578–227.399) | 0.000119 | 1.00× | 209.1 / 16.6 | 1242.9 / 2853.3 | 150.6 MB | 1 / 221.8 KB | pass |
| metagen | 1 | 26984 | clang-control | 226.980 (226.705–227.651) | 0.000119 | 1.00× | 215.7 / 10.0 | 1240.8 / 2858.1 | 150.7 MB | 1 / 221.8 KB | pass |
| metagen | 1 | 26984 | buster | 6.274 (6.249–6.739) | 0.004301 | 0.03× | 3.1 / 3.1 | 36.1 / 67.6 | 24.9 MB | 1 / 249.6 KB | pass |

### Matched-subset rows (partial rows compared only on the common validated TU set)
| Row | TUs | Source bytes | Compiler | Wall ms median (min–max) | GB/s | vs Clang time | CPU user / sys ms | Cycles M / Instr M | Peak RSS | Objects (n, bytes) | Validation |
| --- | ---: | ---: | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| ctest220 | 154 | 34789 | gcc | 826.960 (826.367–828.474) | 0.000042 | 0.70× | 719.2 / 103.7 | 4620.9 / 13570.4 | 58.8 MB | 154 / 242.3 KB | runtime-validated |
| ctest220 | 154 | 34789 | clang | 1178.687 (1175.303–1188.969) | 0.000030 | 1.00× | 798.1 / 376.7 | 6437.3 / 10854.6 | 96.2 MB | 154 / 207.7 KB | runtime-validated |
| ctest220 | 154 | 34789 | clang-control | 1183.754 (1176.883–1201.300) | 0.000029 | 1.00× | 818.6 / 354.4 | 6413.0 / 10853.2 | 96.2 MB | 154 / 207.7 KB | runtime-validated |
| ctest220 | 154 | 34789 | tcc | 61.870 (61.737–61.905) | 0.000562 | 0.05× | 55.7 / 3.5 | 492.2 / 1094.1 | 58.8 MB | 154 / 227.2 KB | runtime-validated |
| ctest220 | 154 | 34789 | buster | 20.727 (20.548–21.155) | 0.001678 | 0.02× | 18.4 / 1.0 | 275.4 / 769.0 | 58.8 MB | 154 / 262.3 KB | runtime-validated |
| ctest220 | 154 | 34789 | cuik | 124.941 (118.688–619.920) | 0.000278 | 0.11× | 91.4 / 14.3 | 740.2 / 1382.4 | 58.8 MB | 154 / 134.8 KB | runtime-validated |
| ctest220 | 154 | 34789 | lance | 311.810 (311.249–311.853) | 0.000112 | 0.26× | 285.5 / 18.2 | 1858.0 / 6787.8 | 58.8 MB | 154 / 4.07 MB | runtime-validated |
| lua33 | 3 | 12761 | gcc | 22.088 (22.062–22.261) | 0.000578 | 0.66× | 18.1 / 3.8 | 117.4 / 273.4 | 40.9 MB | 3 / 6.0 KB | elf-valid |
| lua33 | 3 | 12761 | clang | 33.525 (33.367–34.032) | 0.000381 | 1.00× | 23.2 / 10.1 | 176.4 / 274.1 | 94.2 MB | 3 / 5.3 KB | elf-valid |
| lua33 | 3 | 12761 | clang-control | 29.499 (28.827–33.390) | 0.000433 | 0.88× | 19.9 / 8.7 | 154.4 / 274.0 | 94.3 MB | 3 / 5.3 KB | elf-valid |
| lua33 | 3 | 12761 | tcc | 2.920 (2.895–2.941) | 0.004370 | 0.09× | 2.9 / 0.0 | 16.4 / 32.6 | 12.3 MB | 3 / 6.0 KB | elf-valid |
| lua33 | 3 | 12761 | buster | 1.729 (1.706–1.811) | 0.007381 | 0.05× | 1.7 / 0.0 | 9.8 / 16.6 | 12.3 MB | 3 / 6.5 KB | elf-valid |
| lua33 | 3 | 12761 | cuik | 5.606 (5.555–5.871) | 0.002276 | 0.17× | 4.1 / 1.4 | 31.7 / 56.3 | 13.9 MB | 3 / 3.7 KB | elf-valid |
| lua33 | 3 | 12761 | lance | 55.855 (55.797–56.233) | 0.000228 | 1.67× | 51.6 / 4.0 | 306.0 / 1168.7 | 53.1 MB | 3 / 113.9 KB | elf-valid |
| musl1336 | 16 | 3163 | gcc | 71.806 (71.789–72.035) | 0.000044 | 0.60× | 59.6 / 11.7 | 401.4 / 1075.3 | 58.8 MB | 16 / 21.5 KB | elf-valid |
| musl1336 | 16 | 3163 | clang | 120.272 (120.101–121.751) | 0.000026 | 1.00× | 80.3 / 38.9 | 652.1 / 1067.3 | 91.7 MB | 16 / 14.0 KB | elf-valid |
| musl1336 | 16 | 3163 | clang-control | 116.060 (115.979–120.835) | 0.000027 | 0.96× | 87.6 / 27.4 | 624.2 / 1068.1 | 91.7 MB | 16 / 14.0 KB | elf-valid |
| musl1336 | 16 | 3163 | tcc | 5.506 (5.464–5.568) | 0.000574 | 0.05× | 5.2 / 0.0 | 46.8 / 101.4 | 58.8 MB | 16 / 19.9 KB | elf-valid |
| musl1336 | 16 | 3163 | buster | 2.113 (2.082–2.146) | 0.001497 | 0.02× | 1.8 / 0.1 | 28.1 / 75.8 | 58.8 MB | 16 / 22.9 KB | elf-valid |
| musl1336 | 16 | 3163 | cuik | 12.123 (12.070–35.337) | 0.000261 | 0.10× | 10.5 / 1.3 | 82.0 / 148.2 | 58.8 MB | 16 / 10.2 KB | elf-valid |
| musl1336 | 16 | 3163 | lance | 9.928 (9.635–10.164) | 0.000319 | 0.08× | 9.0 / 0.0 | 67.5 / 192.5 | 58.8 MB | 16 / 402.9 KB | elf-valid |

### Same-binary control, confounded by its predecessor (`clang-control` / `clang` time ratios)

These are not a noise estimate: the control mostly ran directly after `clang` (see "Headline result").

sqlite3 single: clang-control/clang = 0.9960 (clang 536.268 ms, control 534.150 ms)
shell single: clang-control/clang = 1.0007 (clang 163.242 ms, control 163.350 ms)
lua33 fresh: clang-control/clang = 0.9944 (clang 579.282 ms, control 576.051 ms)
ctest220 fresh: clang-control/clang = 0.9954 (clang 1747.452 ms, control 1739.387 ms)
musl1336 fresh: clang-control/clang = 0.9892 (clang 12173.284 ms, control 12041.719 ms)
lua33 batch: clang-control/clang = 0.9918 (clang 572.491 ms, control 567.808 ms)
ctest220 batch: clang-control/clang = 1.0003 (clang 1661.438 ms, control 1662.008 ms)
musl1336 batch: clang-control/clang = 1.0051 (clang 11838.895 ms, control 11899.317 ms)
matched-ctest220 ctest220: clang-control/clang = 1.0043
matched-lua33 lua33: clang-control/clang = 0.8799
matched-musl1336 musl1336: clang-control/clang = 0.9650

## Coverage and explicit statuses

`cells.tsv` contains all 85 full-manifest compiler/row/mode cells (49 single-TU cells + 21 fresh
many-TU cells + 15 native batch cells, from 10 source rows × 7 compiler arms) plus the 21 matched-subset
cells plus 6 explicit batch-unsupported limitation rows (112 rows in total). The same-binary control arm
(`clang-control`) is the same `/usr/bin/clang` executable as `clang`, in its own output directories; its
ratios to `clang` are confounded by what ran before it and are no noise estimate.

| Project / row | What it is | Compilers with complete results |
| --- | --- | --- |
| SQLite `sqlite3` | `sqlite3.c`, 9,507,037 B, `-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION` | GCC, Clang, TCC, Buster |
| SQLite `shell` | `shell.c`, 1,182,638 B, `-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MATH_FUNCTIONS` | GCC, Clang, TCC, Buster |
| Lua `lua33` | 33 `src/*.c` units, 702,440 B, `-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX` | GCC, Clang, TCC, Buster (fresh and batch) |
| musl `musl1336` | 1,336 basename-unique units, 1,440,360 B, freestanding C99 | GCC, Clang, Buster (fresh and batch); TCC partial |
| c-testsuite `ctest220` | 220 single-exec units, 99,776 B, `-c` | Clang, TCC, Buster (fresh and batch); GCC partial |
| RAD `raddbg` / `radbin` / `lnk` / `raddbg_server` / `metagen` (unity) | five unity targets at `5b0d5f6` | GCC, Clang, Buster |
| Cuik | C11 compiler at `a7677f7` | partial on c-testsuite (184/220 compiled, 177 usable) and Lua (4/33 compiled); unsupported/failed on SQLite, shell, musl (193/1336), RAD |
| Lance | C-like compiler at `57f7747` | partial on c-testsuite (176/220 compiled, 169 usable) and Lua (8/33 compiled), musl (40/1336 compiled); unsupported/failed on SQLite, shell, RAD |

Partial rows appear only as explicit counts/statuses and, where a common TU set exists across all six
compilers, in the separately labeled matched-subset table. No partial row is compared with a complete row
on unequal manifests.

### Failure and limitation notes

- **GCC / c-testsuite:** GCC 16.2.1's default language mode (`gnu23`) rejects `00209.c` (`too many arguments
  to function 'fp'`) while the other compilers accept it; GCC compiled 219/220 fresh units, and its batch
  invocation exits nonzero on that TU. GCC is therefore partial (219/220) and appears in the matched
  c-testsuite subset row.
- **TCC / musl:** TCC refuses 84 of 1,336 units (complex numbers and unsupported extensions; the first
  failure is `unknown constraint 'x'` in `src/math/x86_64/fabs.c`), so fresh musl is partial (1,252/1,336)
  and its 1,336-input batch invocation fails. TCC is included in the matched musl subset when it exists.
- **Cuik:** its upstream preprocessor expands predefined macros inside angle-bracket header names
  (`linux` is predefined as `1`), so system headers such as `<linux/ioctl.h>` and
  `<bits/fcntl-linux.h>` fail; it also rejects `-std`, `-nostdinc`, `-O0` and `-w`, crashes on some inputs
  (including `-c` with several inputs) and does not implement enough C11/GNU extensions for Lua. Its
  compiled objects that do exist were link/run validated where possible. Logs in `logs/failures/`.
- **Lance:** supports only a subset of C; it fails on SQLite, shell, RAD (`#error Compiler not supported`),
  most Lua and musl units, and emits wrong results for some c-testsuite programs (169/176 compiled objects
  produced the expected runtime output). Multi-input `-c` is explicitly refused.
- **TCC, Cuik, Lance / RAD Debugger:** RAD's `base_context_cracking.h` requires `__GNUC__`/`__clang__`
  (or MSVC); all three fail at its compiler guard at line 107 (TCC and Lance report
  `#error Compiler not supported`; Cuik also rejects the `-I` paths and reports its preprocessor error
  there; logs in `logs/failures/radbin.*.single.txt`). These are explicit unsupported statuses.
- **Batch support:** GCC, Clang and Buster support a single-invocation batch row for every many-TU
  project; TCC supports it for Lua and c-testsuite but its musl batch fails on unsupported units; Cuik and
  Lance do not support multi-input object emission. A failed batch is listed as `batch-failed` with the
  fresh count in `cells.tsv` and is not silently dropped.

### Coverage matrix (full-manifest rows, all compiler/project/mode pairs)
| Row | Mode | gcc | clang | clang-control | tcc | buster | cuik | lance |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | single | complete | complete | complete | complete | complete | unsupported | unsupported |
| shell | single | complete | complete | complete | complete | complete | unsupported | unsupported |
| raddbg | single | complete | complete | complete | unsupported | complete | unsupported | unsupported |
| raddbg_server | single | complete | complete | complete | unsupported | complete | unsupported | unsupported |
| radbin | single | complete | complete | complete | unsupported | complete | unsupported | unsupported |
| lnk | single | complete | complete | complete | unsupported | complete | unsupported | unsupported |
| metagen | single | complete | complete | complete | unsupported | complete | unsupported | unsupported |
| lua33 | fresh | complete | complete | complete | complete | complete | partial 4/33, 0 validated | partial 8/33, 0 validated |
| lua33 | batch | complete | complete | complete | complete | complete | batch unsupported | batch unsupported |
| ctest220 | fresh | partial 219/220, 219 validated | complete | complete | complete | complete | partial 184/220, 177 validated | partial 176/220, 169 validated |
| ctest220 | batch | batch failed (219/220 individually) | complete | complete | complete | complete | batch unsupported | batch unsupported |
| musl1336 | fresh | complete | complete | complete | partial 1252/1336, 1252 validated | complete | partial 193/1336, 193 validated | partial 40/1336, 40 validated |
| musl1336 | batch | complete | complete | complete | batch failed (1252/1336 individually) | complete | batch unsupported | batch unsupported |

`batch unsupported` marks compilers with no multi-input `-c` mode (Cuik aborts on several inputs; Lance
refuses) with an explicit limitation instead of an omitted comparison.

### Portfolio inventory

The pinned benchmark portfolio used here is the set Buster's `9700x.yml` `c030` Wavefront measurement and
its `fetch-wavefront.sh` corpora define (SQLite amalgamation, Lua 33 units, musl 1,336 units, c-testsuite
220 units, RAD Debugger's `raddbg_main.c`, `radbin_main.c` and `lnk.c`), extended with the SQLite shell
source and the remaining two RAD unity targets (`raddbg_server_main.c`, `metagen_main.c`) from the same
pinned trees. That covers every project row named in the issue at the selected main commit.

The older compiler-portfolio v1 synthetic/process cases (`startup`, `headers-preprocess`,
`headers-check`, `many-units`, `sqlite-debug`, `musl-objects`, `buster-check`, `skewed-units`,
`tier1-object`, `cold-runtime`) are not additional source projects: they are preprocessing-only, syntax-
only, link, generated-fixture, `-g`, or tier1-strict rows. Per the issue's headline rule they are excluded
from the non-unity headline; the 8-module `musl-objects` selection is contained in `musl1336`, and
`sqlite-object`/`shell` are covered by the full rows above. No compiler/project pair is omitted without an
explicit status in `cells.tsv`.

## Measurement method

### Pinned sources and compilers

- **Host:** Benchpress, AMD Ryzen 7 9700X 8-core (16 logical CPUs; CPU 10 offline), Linux 6.18.50-2-lts,
  glibc 2.44. CPU 2 is the pinned physical core; its `thread_siblings_list` is `2` alone (sibling offline).
  Every build, qualification, timing, perf and validation run went through
  `~/buster-fast-bench/exclusive.sh` with our owner/title/link: one hold for the Buster build, five bounded
  qualification holds, one validation hold, one fast timing+perf hold, one bounded 7-minute hold for the
  remaining four timing+perf blocks and object inventory while the shared queue was busy (under the
  10-minute CI wait), and one short post-timing validation hold. No analysis or sleep ran inside a hold.
  The recorded lock receipt, host topology, governors, THP policy, `perf_event_paranoid=-1`, tool
  versions/hashes and manifest hashes are in `identities.txt`.
- **System compilers (recorded by executable SHA-256):** `/usr/bin/gcc` 16.2.1 20260810, `/usr/bin/clang`
  23.1.1, TinyCC 0.9.28rc built from upstream `tinycc/tinycc` commit
  `43c7708b85681a2fd4451c8a541af4494a8919b2` with `./configure --prefix=/home/david/5707-ref/tcc && make
  install`.
- **Third-party compilers built away from Benchpress:** Cuik at
  `a7677f74e5391dcc7fdedad61468f4f207c9998f` (submodules NBHM `2a58f06…`, mimalloc `f2712f4…`), built
  with `luajit build.lua -x64 -driver` on the staging host; Lance at
  `57f7747cd6293cc7879cf0f073938a82f767c5a6`, built with `make build` (`gcc -O0 -g`). Binaries were copied
  to Benchpress and run from the staged tree.
- **Buster Wavefront:** built on Benchpress from `buster/main` at
  `095f41335f2e78a7b631d8c641a2730604937694` (`git archive`; see `scripts/build-buster.sh`):
  `/usr/bin/clang -O3 -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -fno-stack-protector
  -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info
  -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc`. It is the production
  single-threaded 0C driver (no `--wf-pipe`, no tier1 flag). `-fno-stack-protector` is Buster's pinned
  build policy; without it the pre-glibc driver would touch the stack canary before TLS exists.
- **Corpora:** SQLite 3.53.2 / musl 1.2.5 from the frozen `preprocessor-391e729af658` archive
  (`ceb39bf9…`); Lua 5.4.8 release archive SHA-256 `4f18ddae…`; c-testsuite `5c727565…`; RAD Debugger
  `5b0d5f67…`. Exact source lists, per-row byte counts, SHA-256 digests and key file hashes are in
  `manifest.tsv`, `inputs.sha256` and `identities.txt`; manifests in `manifests/` are relative to the staged
  input root.

### Harness and protocol

- `scripts/cellbench.c` pins itself to CPU 2 once, verifies affinity, and runs each plan cell in rotated arm
  order (cyclic rotation by round). Timing uses `posix_spawn` and `wait4`; wall is `CLOCK_MONOTONIC_RAW`
  from release (before spawn) to `wait4` return. For a fresh-process-per-TU cell the harness runs each TU's
  command sequentially on the one CPU, reports `wall_ns` as the sum of the per-process walls and `span_ns`
  as first release through last `wait4` (raw samples keep both; headline uses `wall_ns`). A single-TU or
  batch cell is one process. User and system CPU time come from `wait4` rusage summed per cell; peak RSS is
  the maximum of the processes' `ru_maxrss`. `stdout`/`stderr` go to `/dev/null`.
- **Order and repetitions:** one untimed warmup round precedes measured rounds; arms rotate each round.
  The rotation is cyclic, so an arm keeps the same predecessor except in a round where it goes first, and with
  3 or 5 measured rounds not every arm reaches every position. The `clang-control` arm runs the byte-
  identical `/usr/bin/clang` in a separate output directory, as a same-binary control. Blocks and rounds:
  `fast` (SQLite, Lua, RAD: 5 measured rounds), `ctest-fresh` (5), `ctest-batch-matched` (5),
  `musl-fresh` (3), `musl-batch` (3); all with one warmup. The raw TSVs preserve every sample, including
  warmups, in run order.
- **Counters:** a separate `--perf` pass runs every cell once (one measured round) after the timing pass.
  It opens hardware `PERF_TYPE_HARDWARE` `cycles` and `instructions` with `inherit=1` and
  `enable_on_exec=1` on each freshly forked child before releasing it to `exec`; the counters therefore
  include the child's process tree (e.g. GCC's `cc1`/`as`) and both user and kernel modes. The timing pass
  never opens perf events. Missing/invalid counters are recorded as failures, never as zero.
- **Filesystem, page cache and outputs:** inputs live in `/home/david/5707-ref/inputs` (btrfs, warmed by
  reading the portfolio trees before each block); outputs and temporary files go to the agreed tmpfs
  filesystem under `/dev/shm/5707-ref/work/timing/out`. Before each block the harness removes that block's
  prior output files; the warmup creates them and measured rounds overwrite the same per-arm paths, the
  warm recipe convention of Buster's other Benchpress records. No compiler cache, no parallel frontend
  work, no other timed workload runs in the hold. Object files are not deleted after timing, so object
  counts and sizes are measured from the timed outputs.
- **GB/s definition:** decimal GB/s = primary `.c` source bytes in the run manifest divided by median wall
  time in seconds (`source_bytes_run / (wall_ms_median / 1000) / 1e9`); this is the `gbs` column of
  `cells.tsv` (`-` when untimed). Headers are not in the numerator; the headline counts only `.c` bytes.
  For fresh many-TU cells the source bytes are the sum of the fixed TU manifest, and the wall is the sum of
  the fresh process walls; for batch cells the same bytes are divided by the one-invocation wall. Unity RAD
  rows use their manifest `.c` file bytes and exclude the sources and headers those files include, so their
  GB/s is not comparable to non-unity rows. Wall includes process creation, compilation and object writing
  to tmpfs; validation and linking are outside the timed interval.
- **Uncertainty and ratios:** cells report median with min–max across measured rounds. `time_vs_clang` is
  the cell median wall divided by the matched Clang median wall (lower is faster); `speed_vs_clang` is its
  reciprocal. Ratios are printed for the same group/row/mode only; partial rows are compared only in the
  matched-subset group. The same-binary control is confounded by its predecessor, so no noise floor was
  measured (see Results).
- **Qualification before timing:** `scripts/qualify.sh` compiled every cell's manifest with bounded waits
  for Cuik/Lance and recorded per-TU success; `scripts/validate.sh` then ran the correctness checks below
  outside the timed interval. `scripts/make-selection.sh` includes complete cells only when validation
  passed, and builds matched TU subsets (intersection of validated/compiled lists across the six non-control
  compilers) for partial rows. `scripts/summarize.c` joins qualification, validation, raw timing/perf,
  object inventory and manifests into `cells.tsv`.

### Validation checks (outside the timed interval)

Validation objects come from qualification outputs, compiled with the exact same argv as the timed cells.
Links use `/usr/bin/clang -no-pie -Wl,--no-eh-frame-hdr`; TCC objects also link its runtime archive
`libtcc1.a` (required for `__va_arg`/`__floatundidf`, as TCC's own driver does). `-Wl,--no-eh-frame-hdr`
keeps GNU ld from rejecting TCC's overlapping FDE `.eh_frame` tables; this affects only the validation link,
not object emission or timing.

- **SQLite `sqlite3`:** link the object with the portfolio v1 `sqlite-query.c` probe and `-lm`; run it; exit
  0 proves version `3.53.2`, in-memory SQL and a 42 result.
- **SQLite `shell`:** link `shell.o` + `sqlite3.o` (same compiler) with `clang`, `-lm`; run
  `shell -batch -noinit :memory: 'select 6*7, sqlite_version();'`; must print `42|3.53.2`.
- **Lua `lua33`:** link all 33 objects with `clang`, `-lm -ldl`; run the five `lua-scripts` (arithmetic,
  calls, closures, strings, tables) and compare stdout to a Clang `-O0` reference build; exit 0 required.
- **musl `musl1336`:** every compiled object must be a non-empty ELF64 x86-64 `ET_REL` (checked by
  `elfcheck.c`); plus a run set `strverscmp.c`, `crypt_sha256.c`, `bsearch.c` linked with a Clang-compiled
  driver and compared to the Clang `-O0` build's output.
- **c-testsuite `ctest220`:** each compiled object is linked with `clang ... -lm`, run with a 10 s timeout,
  and stdout compared byte-for-byte with the case's `.expected` file; a non-zero exit or mismatch marks that
  TU unusable. The validated lists feed the matched c-testsuite subset.
- **RAD Debugger:** each of the five objects is linked with `clang` plus BLAKE3 assembly and the RAD link
  libraries (`-lpthread -lm -lrt -ldl`, and X11/Xext/Xfixes/Xrandr/GL/EGL/freetype for `raddbg`). For
  compilers whose metagen links, `metagen` is run on a copy of `src/` with generated directories removed and
  its regenerated tree compared recursively to Clang `-O0` metagen's output (GCC and Buster pass; Clang
  is the reference; all five objects link for GCC, Clang and Buster).
- **Matched subsets:** the matched c-testsuite TUs are drawn from the runtime-validated lists (each TU
  linked and matched its `.expected` file) and their table/`cells.tsv` rows are labeled
  `runtime-validated`, with `validation_checked` and `validation_usable` equal to all 154 matched TUs; the
  matched musl and Lua subsets are the intersection of compiled objects and are checked only as non-empty
  ELF64 x86-64 relocatable objects by `elfcheck.c` (not as full-program runs), so their rows are labeled
  `elf-valid`.

## Replaying the record

The record scripts are self-contained C and Bash; no binaries or source trees are committed. On a host
with Benchpress's toolchain and lock:

```sh
# On a staging host (network allowed): fetch pinned inputs and build third-party tools away from Benchpress.
#   The exact pins and hashes are in identities.txt / inputs.sha256.
bash tools/ci/fetch-wavefront.sh /tmp/wf-inputs   # from Buster at 095f41335f2e78a7b631d8c641a2730604937694
# Seed /home/david/5707-ref with bin/{cellbench,cuik,lance}, tcc/, inputs/{lua,c-testsuite,raddebugger},
# inputs/corpus -> preprocessor-391e729af658, and scripts/ (see Replaying the record/staging below).
# On Benchpress, with the shared lock:
bash /home/david/5707-ref/scripts/build-buster.sh /home/david/5707-ref /home/david/5707-ref/work/logs/buster-build.log
bash /home/david/5707-ref/scripts/make-manifests.sh /home/david/5707-ref
bash /home/david/5707-ref/scripts/run-qualification.sh /home/david/5707-ref
# This run split timing into two bounded holds because the shared queue was busy:
#   make-selection.sh ROOT WORK/qual WORK/timing; split the plan into blocks;
#   scripts/run-fast.sh ROOT; scripts/run-timing-remaining.sh ROOT
# (scripts/run-timing.sh ROOT is the one-command equivalent that runs all five blocks in turn.)
clang -std=c17 -O2 -Wall -Wextra -Werror scripts/summarize.c -o summarize
./summarize work/timing/plan.tsv work/qual/qual-status.tsv work/qual/validation/validation.tsv \
    work/manifest.tsv work/timing/raw work/timing/object-stats.tsv cells.tsv
```

The exact compile/flags per row and compiler are in `flags/` (`<row>.<compiler>.flags`, one argument per
line) and the generated command files are the tab-separated argv lines produced by
`scripts/make-commands.sh`; `scripts/make-commands.sh`, `scripts/make-selection.sh`,
`scripts/run-qualification.sh`, `scripts/run-fast.sh`, `scripts/run-timing-remaining.sh` and
`scripts/run-timing.sh` are the generator and queue drivers. The raw samples in `raw/` are `timing-*.tsv`
and `perf-*.tsv` with the cellbench columns (every warmup and measured round in run order);
`raw/object-stats.tsv` is the per-cell `elfcheck` inventory; `raw/blocks.tsv` lists each timing block,
its rounds, timing/perf exit statuses and timestamp; `raw/qualification.tsv`, `validation.tsv` and `logs/` hold the qualification,
validation, failure, host and execution receipts.

Staging commands used for the third-party tools (run away from Benchpress):

```sh
git clone https://github.com/tinycc/tinycc && git -C tinycc checkout 43c7708b85681a2fd4451c8a541af4494a8919b2
(cd tinycc && ./configure --prefix=/home/david/5707-ref/tcc && make -j8 && make install)
git clone https://github.com/RealNeGate/Cuik && git -C Cuik checkout a7677f74e5391dcc7fdedad61468f4f207c9998f
(cd Cuik && git submodule update --init --recursive && luajit build.lua -x64 -driver)
git clone https://codeberg.org/thesalt/lance && git -C lance checkout 57f7747cd6293cc7879cf0f073938a82f767c5a6
(cd lance && make build)
clang -std=c17 -O2 -Wall -Wextra -Werror -static scripts/cellbench.c -o bin/cellbench
```

Seed `/home/david/5707-ref` with `bin/`, `tcc/`, `scripts/`, `inputs/{lua,c-testsuite,raddebugger}`
(from the pinned fetches; `inputs.sha256` lists their files) and `inputs/corpus` as a symlink to
`preprocessor-391e729af658`; unpack the Buster source archive at `095f41335f2e78a7b631d8c641a2730604937694`
into `buster/`. `build-buster.sh` builds `buster/build/buster-wf-cc` with the exact command recorded in
`identities.txt`; `host-receipt.sh` records the host/tool hashes (its manifest/script sections are
replaced by `manifest.tsv` and the record script hashes in `identities.txt`). Each block in
`run-qualification.sh` / `run-timing.sh` / `run-fast.sh` / `run-timing-remaining.sh` calls
`exclusive.sh` itself, so no outer hold spans a series.
