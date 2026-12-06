Q1
| | tokens | bodies | their tokens | ms | M cycles | the front | file scope | bodies | layout and file | bodies' share of the generator |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 716,136 | 2,674 | 568,641 | 13.04 | 66.96 | 28.47 (42.5%) | 5.34 (8.0%) | 32.90 (49.1%) | 0.36 (0.5%) | 85.3% |
| metagen | 586,884 | 973 | 196,668 | 9.59 | 44.52 | 25.34 (56.9%) | 7.49 (16.8%) | 11.06 (24.8%) | 0.53 (1.2%) | 58.1% |
| server | 645,039 | 1,065 | 232,227 | 10.77 | 50.52 | 28.14 (55.7%) | 8.55 (16.9%) | 13.26 (26.2%) | 0.53 (1.1%) | 59.4% |
| radbin | 997,795 | 1,689 | 542,261 | 16.88 | 80.93 | 41.15 (50.9%) | 10.03 (12.4%) | 28.06 (34.7%) | 0.70 (0.9%) | 72.4% |
| radlink | 1,172,709 | 2,623 | 696,721 | 20.25 | 98.53 | 46.99 (47.7%) | 11.06 (11.2%) | 39.76 (40.3%) | 0.77 (0.8%) | 77.1% |
| GUI | 6,302,683 | 3,494 | 1,654,228 | 56.37 | 278.47 | 134.03 (48.1%) | 52.60 (18.9%) | 89.55 (32.2%) | 1.88 (0.7%) | 62.2% |

Q1 wall ms: unit | front | file scope | bodies | rest
sqlite3 | 5.588 | 1.097 | 6.027 | 0.290
metagen_main | 5.624 | 1.597 | 2.062 | 0.221
raddbg_server_main | 6.176 | 1.806 | 2.473 | 0.231
radbin_main | 8.992 | 2.128 | 5.306 | 0.366
lnk | 10.077 | 2.339 | 7.346 | 0.401
raddbg_main | 27.769 | 10.420 | 16.887 | 1.174

Q2
| | body tokens | passed: M cycles | a token | a body | passed and recorded: M cycles | a token | a body | the walk alone, M cycles | of it the front | the walk less the front, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 568,641 | 0.74 | 1.30 | 277 | 1.31 | 2.31 | 491 | 33.57 | 27.79 | 1.14 |
    record wall ms 0.489; at the unit's cycles-per-ms 0.266; skip wall ms 0.134; skip total ms 7.080
| metagen | 196,668 | 0.22 | 1.11 | 224 | 0.43 | 2.18 | 441 | 32.84 | 24.95 | 1.62 |
    record wall ms 0.189; at the unit's cycles-per-ms 0.094; skip wall ms 0.039; skip total ms 7.407
| server | 232,227 | 0.25 | 1.06 | 232 | 0.49 | 2.10 | 458 | 36.58 | 27.77 | 1.81 |
    record wall ms 0.206; at the unit's cycles-per-ms 0.105; skip wall ms 0.044; skip total ms 7.884
| radbin | 542,261 | 0.49 | 0.90 | 289 | 0.99 | 1.83 | 588 | 51.04 | 40.44 | 2.15 |
    record wall ms 0.442; at the unit's cycles-per-ms 0.214; skip wall ms 0.088; skip total ms 11.008
| radlink | 696,721 | 0.72 | 1.04 | 276 | 1.41 | 2.03 | 539 | 58.04 | 46.07 | 2.46 |
    record wall ms 0.624; at the unit's cycles-per-ms 0.299; skip wall ms 0.131; skip total ms 12.319
| GUI | 1,654,228 | 1.25 | 0.75 | 357 | 2.58 | 1.56 | 740 | 184.93 | 131.15 | 10.54 |
    record wall ms 1.168; at the unit's cycles-per-ms 0.533; skip wall ms 0.226; skip total ms 37.896

Q4 ways
`sqlite3.c`
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 32.90 | 0.00 | 0.00 | 0.00 | 0.28 | 5.34 | 66.96 (+0.0%) | 13.04 |
| each body recorded, then compiled at once, nothing merged (`defer:1`) | 33.02 | 0.91 | 0.49 | 0.00 | 0.29 | 5.57 | 69.38 (+3.6%) | 13.73 |
| all at the unit's end, in source order, nothing merged (`defer:0`; the object differs) | 31.69 | 1.41 | 0.51 | 0.00 | 0.28 | 4.99 | 67.32 (+0.5%) | 13.56 |
| each body recorded, compiled at once and merged (`deferkeyed:1`) | 33.21 | 0.91 | 0.59 | 1.85 | 0.34 | 5.63 | 71.26 (+6.4%) | 14.12 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 32.22 | 1.31 | 0.53 | 1.86 | 0.34 | 5.17 | 70.17 (+4.8%) | 14.31 |
| in batches of 64, each batch shuffled, merged (`deferkeyed:64:x:1`) | 33.37 | 0.87 | 0.58 | 1.88 | 0.33 | 5.10 | 70.97 (+6.0%) | 14.04 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 34.01 | 1.31 | 0.74 | 1.96 | 0.35 | 5.17 | 72.25 (+7.9%) | 14.65 |
metagen
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 11.06 | 0.00 | 0.00 | 0.00 | 0.19 | 7.49 | 44.52 (+0.0%) | 9.59 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 11.01 | 0.43 | 0.19 | 0.92 | 0.21 | 7.43 | 45.71 (+2.7%) | 10.05 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 12.13 | 0.43 | 0.25 | 0.95 | 0.22 | 7.39 | 46.78 (+5.1%) | 10.22 |
server
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 13.26 | 0.00 | 0.00 | 0.00 | 0.21 | 8.55 | 50.52 (+0.0%) | 10.77 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 13.14 | 0.48 | 0.21 | 1.01 | 0.23 | 8.35 | 51.69 (+2.3%) | 11.17 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 14.53 | 0.49 | 0.28 | 1.03 | 0.23 | 8.42 | 53.44 (+5.8%) | 11.55 |
radbin
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 28.06 | 0.00 | 0.00 | 0.00 | 0.30 | 10.03 | 80.93 (+0.0%) | 16.88 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 27.86 | 1.00 | 0.38 | 2.50 | 0.34 | 9.90 | 83.64 (+3.3%) | 18.10 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 30.67 | 0.99 | 0.56 | 2.68 | 0.37 | 9.89 | 86.71 (+7.1%) | 18.66 |
radlink
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 39.76 | 0.00 | 0.00 | 0.00 | 0.36 | 11.06 | 98.53 (+0.0%) | 20.25 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 38.70 | 1.42 | 0.60 | 2.70 | 0.46 | 11.09 | 102.35 (+3.9%) | 21.84 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 42.87 | 1.41 | 0.99 | 2.95 | 0.48 | 11.14 | 106.77 (+8.4%) | 22.57 |
GUI
| | bodies, M | recording, M | switching to the record, M | the merge, M | layout, M | file scope, M | total, M | ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| in place (the unchanged compile) | 89.55 | 0.00 | 0.00 | 0.00 | 1.07 | 52.60 | 278.47 (+0.0%) | 56.37 |
| all at the unit's end, in source order, merged (`deferkeyed:0`) | 90.16 | 2.62 | 0.98 | 8.65 | 1.40 | 52.86 | 292.14 (+4.9%) | 60.62 |
| all at the unit's end, shuffled, merged (`deferkeyed:0:x:1`) | 98.93 | 2.58 | 2.31 | 9.02 | 1.47 | 52.38 | 301.00 (+8.1%) | 62.06 |

Q4 units
| | tied bodies | their tokens | their cycles: in place, M | from the record, M | free bodies: in place, M | at the end in source order | shuffled | calls made fixups | strings journaled | merge, M | merge, ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 79 of 2,674 | 15.5% | 4.97 (15.1%) | 5.54 (+11.4%) | 27.86 | 26.69 (-4.2%) | 28.44 (+2.1%) | 9,968 | 1,903 | 1.96 | 0.51 |
    merge parts M (ms): code 1.22 (0.342), strings 0.74 (0.167), symbols 0.00 (0.001); layout 0.35 against 0.28; functions moved 2673, symbols moved 0
| metagen | 15 of 973 | 5.0% | 0.76 (6.9%) | 1.03 (+35.2%) | 10.22 | 9.89 (-3.3%) | 11.06 (+8.2%) | 2,179 | 795 | 0.95 | 0.26 |
    merge parts M (ms): code 0.58 (0.169), strings 0.36 (0.093), symbols 0.01 (0.001); layout 0.22 against 0.19; functions moved 973, symbols moved 0
| server | 16 of 1,065 | 10.1% | 1.69 (12.7%) | 2.16 (+27.6%) | 11.54 | 10.97 (-5.0%) | 12.36 (+7.1%) | 2,787 | 1,138 | 1.03 | 0.29 |
    merge parts M (ms): code 0.63 (0.185), strings 0.40 (0.103), symbols 0.01 (0.001); layout 0.23 against 0.21; functions moved 1065, symbols moved 0
| radbin | 20 of 1,689 | 14.0% | 3.65 (13.0%) | 4.16 (+13.8%) | 24.41 | 23.61 (-3.3%) | 26.26 (+7.6%) | 10,101 | 7,871 | 2.68 | 0.69 |
    merge parts M (ms): code 1.21 (0.364), strings 1.46 (0.325), symbols 0.01 (0.002); layout 0.37 against 0.30; functions moved 1689, symbols moved 0
| radlink | 31 of 2,623 | 9.1% | 3.50 (8.8%) | 3.86 (+10.4%) | 36.09 | 34.73 (-3.8%) | 38.81 (+7.6%) | 14,462 | 7,121 | 2.95 | 0.77 |
    merge parts M (ms): code 1.47 (0.449), strings 1.48 (0.323), symbols 0.01 (0.002); layout 0.48 against 0.36; functions moved 2622, symbols moved 0
| GUI | 79 of 3,494 | 25.0% | 20.48 (22.9%) | 22.61 (+10.4%) | 68.97 | 67.32 (-2.4%) | 75.91 (+10.1%) | 34,800 | 30,747 | 9.02 | 2.26 |
    merge parts M (ms): code 3.43 (1.074), strings 5.57 (1.183), symbols 0.01 (0.002); layout 1.47 against 1.07; functions moved 3494, symbols moved 0
