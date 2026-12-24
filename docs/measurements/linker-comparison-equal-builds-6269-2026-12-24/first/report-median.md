`buster-ld`, head `c43eb09ba` over its base `98cfd653d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `874ae2bb0e9c9883`). A round has both builds at four places of their code, and main's a second time. Its ratio is that of the geometric means. Each cell is the median of the rounds with its 95% interval.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.948 | 0.946 | 0.997 [0.992, 1.003] | 1.002 [0.996, 1.006] | 0.993 1.001 | 1312 | the same |
| hello, static | 2.047 | 2.040 | 1.003 [0.996, 1.008] | 0.999 [0.993, 1.007] | 0.998 1.005 | 1080 | the same |
| SQLite `-O2` | 1.915 | 1.905 | 0.995 [0.990, 0.998] | 0.998 [0.991, 1.002] | 0.993 0.997 | 1103 | the same |
| SQLite `-O2 -g` | 2.007 | 2.006 | 1.002 [0.997, 1.009] | 1.000 [0.994, 1.007] | 1.008 1.007 0.997 1.000 | 2163 | the same |
| RAD Debugger `-O0 -g` | 2.621 | 2.619 | 1.000 [0.995, 1.005] | 1.001 [0.994, 1.008] | 1.000 1.000 | 985 | the same |
| 512 C objects `-O2` | 17.789 | 17.783 | 0.999 [0.994, 1.009] | 1.005 [0.999, 1.014] | 1.005 0.997 1.004 0.995 | 505 | the same |
| 512 C objects `-O2 -g` | 27.013 | 27.057 | 1.006 [1.001, 1.012] | 1.001 [0.995, 1.007] | 1.007 1.010 1.015 0.997 | 371 | the same, *open* |
| buster's 45 objects, static `-g` | 25.774 | 25.794 | 0.998 [0.990, 1.008] | 0.999 [0.989, 1.007] | 0.993 1.006 0.998 | 287 | the same |
| 128 C++ objects `-O2` | 10.421 | 10.458 | 1.000 [0.992, 1.010] | 1.005 [0.998, 1.015] | 1.000 1.006 0.998 | 528 | the same |
| 128 C++ objects `-O2 -g` | 53.814 | 54.061 | 1.001 [0.997, 1.010] | 1.004 [0.996, 1.009] | 1.002 0.999 | 104 | the same |
| Geometric mean | | | 1.000 | 1.001 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.507 | 0.505 | 0.997 [0.991, 1.003] | 1.002 [0.995, 1.009] | 0.994 1.000 | 1430 | the same |
| hello, static | 1.640 | 1.641 | 1.002 [0.998, 1.005] | 1.002 [0.999, 1.005] | 0.999 1.003 | 1148 | the same |
| SQLite `-O2` | 1.216 | 1.219 | 1.004 [0.998, 1.009] | 1.005 [1.000, 1.014] | 1.004 1.004 | 1237 | the same |
| SQLite `-O2 -g` | 1.924 | 1.920 | 0.997 [0.995, 1.000] | 1.001 [0.997, 1.004] | 0.997 0.997 | 1093 | the same |
| RAD Debugger `-O0 -g` | 3.065 | 3.066 | 1.001 [0.998, 1.003] | 1.001 [0.999, 1.003] | 1.000 1.001 | 920 | the same |
| 512 C objects `-O2` | 45.729 | 45.750 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.001] | 1.001 1.000 | 80 | the same |
| 512 C objects `-O2 -g` | 69.034 | 69.068 | 1.000 [0.999, 1.002] | 0.999 [0.998, 1.002] | 1.000 1.000 | 81 | the same |
| buster's 45 objects, static `-g` | 57.996 | 58.034 | 1.001 [0.998, 1.004] | 1.002 [0.999, 1.005] | 1.002 0.999 | 98 | the same |
| 128 C++ objects `-O2` | 29.161 | 29.154 | 1.001 [1.000, 1.001] | 1.001 [0.999, 1.002] | 1.001 1.001 | 80 | the same |
| 128 C++ objects `-O2 -g` | 158.376 | 159.339 | 1.001 [0.999, 1.004] | 0.999 [0.995, 1.004] | 1.003 0.999 | 36 | the same |
| Geometric mean | | | 1.000 | 1.001 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | Path |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| a function's byte | synth_o | 0.358 | 0.375 | 1.125 [0.991, 1.402] | 1.117 [0.969, 1.275] | patched in 4 and 4 of 4 holds |
| a function's byte | buster_self | 0.236 | 0.230 | 0.950 [0.734, 1.301] | 1.005 [0.848, 1.112] | patched in 4 and 4 of 4 holds |
| a function's byte | synthcpp_g | 0.567 | 0.497 | 0.884 [0.843, 0.937] | 0.963 [0.896, 1.040] | patched in 4 and 4 of 4 holds |
| an unwind record | synth_o | 0.456 | 0.464 | 1.051 [0.914, 1.282] | 1.045 [0.981, 1.325] | patched in 4 and 4 of 4 holds |
| an unwind record | buster_self | 0.265 | 0.257 | 0.980 [0.827, 1.258] | 0.960 [0.825, 1.042] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synth_o | 0.415 | 0.452 | 1.043 [0.912, 1.211] | 1.021 [0.972, 1.186] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | buster_self | 0.380 | 0.315 | 0.817 [0.734, 0.993] | 1.045 [0.963, 1.230] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synthcpp_g | 0.541 | 0.546 | 1.068 [0.970, 1.127] | 1.010 [0.938, 1.097] | patched in 4 and 4 of 4 holds |
| a letter of a string that another object has | synth_o | 21.413 | 21.315 | 0.992 [0.970, 1.005] | 0.991 [0.978, 1.000] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | buster_self | 29.649 | 29.412 | 0.996 [0.993, 1.001] | 0.988 [0.981, 0.997] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | synthcpp_g | 53.116 | 53.217 | 1.001 [0.996, 1.005] | 1.000 [0.997, 1.005] | patched in 0 and 0 of 4 holds |
| a byte of a constant | buster_self | 29.412 | 29.458 | 1.001 [0.996, 1.005] | 0.995 [0.991, 0.999] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synth_o | 21.641 | 21.750 | 1.007 [1.000, 1.018] | 0.987 [0.977, 0.999] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | buster_self | 30.095 | 30.000 | 0.993 [0.988, 0.998] | 0.999 [0.994, 1.001] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synthcpp_g | 54.159 | 53.660 | 0.990 [0.984, 1.001] | 0.995 [0.992, 1.000] | patched in 0 and 0 of 4 holds |

**Not within the 1% gate**: 0 rows over it, 1 open.

real	0m1.865s
user	0m0.204s
sys	0m0.050s
