| run | what | sqlite3VdbeExec, M | edge tags, M | S+L, M | speedtest1 vs main, M |
| --- | --- | --- | --- | --- | --- |
| main | d1993a4b (tags on 6b4138cd) | 453.25 | 57.97 | 16.05 | +0.00 |
| rest4096 | rest, only where the range's hint is already memory (4096) | 453.25 | 57.97 | 16.05 | +0.00 |
| rest12288 | rest forced, values defined before the loop, uses <= 40, ungated (4096+8192) | 457.58 | 60.09 | 18.04 | +6.26 |
| rest28672 | rest forced, phis too, ungated (+16384) | 448.06 | 52.48 | 16.48 | -2.06 |
| d-rest | rest forced, phis too, gated by the union of allowed registers (552960) | 448.06 | 52.48 | 16.48 | -5.19 |
| r2-36864 | counter: handler ranges keep their own hint (32768), rest off | 452.60 | 58.50 | 14.87 | -0.66 |
| r2-61440 | rest (28672) + counter keeps own hint (32768) | 449.38 | 52.97 | 17.18 | -0.74 |
| r3-102400 | rest unforced + counter follows its first handler entry (4096+32768+65536) | 452.60 | 58.50 | 14.87 | -0.66 |
| r3-126976 | rest (28672) + counter follows its first handler entry (+32768+65536), web 32 | 466.94 | 69.74 | 18.21 | +16.82 |
| r4-262144 | slot webs join each phi's most frequent operand first (262144) alone | 453.25 | 57.97 | 16.05 | +0.00 |
| r4-389120 | 126976 + most frequent operand first | 446.41 | 48.92 | 18.21 | -3.72 |
| r4-258048 | 126976 + slot web 1024 | 444.96 | 47.76 | 18.21 | -5.16 |
| r5-913408 | 389120 gated | 446.41 | 48.92 | 18.21 | -6.84 |
| r5-782336 | 258048 gated | 444.96 | 47.76 | 18.21 | -8.29 |
| d-cap | slot web 64 alone | 453.25 | 57.97 | 16.05 | -0.00 |
| d-restcap | gated rest + slot web 64 | 448.06 | 52.47 | 16.48 | -5.19 |
| d-counter | gated counter (rest bound 0) + slot web 64 | 452.59 | 58.50 | 14.87 | -0.66 |
| d-all | gated rest + counter + slot web 64 (T = 40) | 444.96 | 47.76 | 18.21 | -8.29 |
| d-t10 | all, rest bound 10 uses | 457.41 | 61.05 | 16.98 | +4.16 |
| d-t25 | all, rest bound 25 uses | 452.16 | 55.21 | 17.64 | -1.09 |
| d-t100 | all, rest bound 100 uses | 444.96 | 47.76 | 18.21 | -8.29 |
| d-t250 | all, rest bound 250 uses | 445.39 | 47.79 | 18.48 | -7.86 |
| d-t1000 | all, rest bound 1000 uses | 452.68 | 53.80 | 20.13 | -0.57 |
| prod | production: crowding by the prepared allowed sets | 444.96 | 47.76 | 18.21 | -8.29 |
| prod2 | production: per-problem crowding, counters at every dispatch | 444.96 | 47.76 | 18.21 | -8.29 |
| prod3 | production (head): counters bounded by uses too | 444.96 | 47.76 | 18.21 | -8.29 |
