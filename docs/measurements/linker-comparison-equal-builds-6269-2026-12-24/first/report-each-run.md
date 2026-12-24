`buster-ld`, head `c43eb09ba` over its base `98cfd653d` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `874ae2bb0e9c9883`). A round has both builds at four places of their code, and main's a second time. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with its 95% interval. The head's is taken against each of main's two runs, and is the mean of both.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.949 | 0.946 | 0.998 [0.993, 1.002] | 1.001 [0.996, 1.006] | 0.997 0.998 | 1312 | the same |
| hello, static | 2.040 | 2.037 | 1.002 [0.997, 1.006] | 0.999 [0.994, 1.004] | 1.000 1.003 | 1080 | the same |
| SQLite `-O2` | 1.911 | 1.902 | 0.997 [0.994, 1.001] | 0.997 [0.992, 1.001] | 0.996 0.998 | 1103 | the same |
| SQLite `-O2 -g` | 2.007 | 2.007 | 0.999 [0.995, 1.004] | 1.000 [0.995, 1.005] | 1.002 1.004 0.992 0.999 | 2163 | the same |
| RAD Debugger `-O0 -g` | 2.616 | 2.615 | 0.999 [0.995, 1.003] | 1.001 [0.996, 1.005] | 0.999 1.000 | 985 | the same |
| 512 C objects `-O2` | 17.813 | 17.826 | 0.998 [0.993, 1.004] | 1.007 [1.000, 1.013] | 0.998 1.000 1.001 0.995 | 505 | the same |
| 512 C objects `-O2 -g` | 26.996 | 27.100 | 1.004 [0.999, 1.009] | 1.001 [0.995, 1.006] | 1.008 1.007 1.009 0.993 | 371 | the same |
| buster's 45 objects, static `-g` | 25.778 | 25.781 | 1.000 [0.995, 1.005] | 0.998 [0.991, 1.004] | 1.000 1.006 0.996 | 287 | the same |
| 128 C++ objects `-O2` | 10.437 | 10.474 | 0.999 [0.992, 1.005] | 1.006 [0.998, 1.014] | 0.993 1.001 1.002 | 528 | the same |
| 128 C++ objects `-O2 -g` | 53.858 | 54.033 | 1.004 [0.999, 1.008] | 1.002 [0.996, 1.008] | 1.003 1.005 | 104 | the same |
| Geometric mean | | | 1.000 | 1.001 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.507 | 0.505 | 0.996 [0.991, 1.001] | 1.003 [0.997, 1.009] | 0.995 0.996 | 1430 | the same |
| hello, static | 1.640 | 1.641 | 1.000 [0.997, 1.002] | 1.002 [0.998, 1.005] | 0.998 1.001 | 1148 | the same |
| SQLite `-O2` | 1.217 | 1.218 | 0.999 [0.994, 1.003] | 1.006 [1.001, 1.012] | 0.999 0.998 | 1237 | the same |
| SQLite `-O2 -g` | 1.929 | 1.925 | 0.998 [0.996, 1.001] | 1.000 [0.996, 1.003] | 0.999 0.998 | 1093 | the same |
| RAD Debugger `-O0 -g` | 3.065 | 3.068 | 1.000 [0.999, 1.002] | 1.001 [0.999, 1.002] | 1.001 1.000 | 920 | the same |
| 512 C objects `-O2` | 45.730 | 45.738 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.000] | 1.001 1.000 | 80 | the same |
| 512 C objects `-O2 -g` | 69.070 | 69.066 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.001] | 1.000 0.999 | 81 | the same |
| buster's 45 objects, static `-g` | 57.999 | 58.034 | 1.000 [0.998, 1.002] | 1.001 [0.999, 1.003] | 0.999 1.000 | 98 | the same |
| 128 C++ objects `-O2` | 29.140 | 29.143 | 1.000 [0.999, 1.001] | 1.001 [1.000, 1.002] | 1.001 0.999 | 80 | the same |
| 128 C++ objects `-O2 -g` | 158.548 | 158.787 | 1.002 [0.999, 1.004] | 0.999 [0.996, 1.002] | 1.002 1.002 | 36 | the same |
| Geometric mean | | | 0.999 | 1.001 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | Path |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| a function's byte | synth_o | 0.309 | 0.359 | 1.108 [0.984, 1.249] | 1.129 [0.989, 1.289] | patched in 4 and 4 of 4 holds |
| a function's byte | buster_self | 0.239 | 0.218 | 0.956 [0.815, 1.122] | 0.967 [0.844, 1.107] | patched in 4 and 4 of 4 holds |
| a function's byte | synthcpp_g | 0.560 | 0.500 | 0.926 [0.886, 0.968] | 0.959 [0.907, 1.014] | patched in 4 and 4 of 4 holds |
| an unwind record | synth_o | 0.420 | 0.472 | 1.053 [0.919, 1.207] | 1.105 [0.981, 1.244] | patched in 4 and 4 of 4 holds |
| an unwind record | buster_self | 0.258 | 0.251 | 1.026 [0.898, 1.171] | 0.929 [0.793, 1.088] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synth_o | 0.403 | 0.442 | 1.042 [0.937, 1.158] | 1.063 [0.950, 1.191] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | buster_self | 0.360 | 0.302 | 0.820 [0.732, 0.919] | 1.081 [0.945, 1.236] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synthcpp_g | 0.532 | 0.553 | 1.029 [0.981, 1.079] | 1.015 [0.959, 1.074] | patched in 4 and 4 of 4 holds |
| a letter of a string that another object has | synth_o | 21.621 | 21.341 | 0.992 [0.983, 1.002] | 0.988 [0.977, 0.999] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | buster_self | 29.658 | 29.477 | 1.003 [0.998, 1.007] | 0.989 [0.982, 0.995] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | synthcpp_g | 53.125 | 53.255 | 1.001 [0.999, 1.004] | 1.000 [0.995, 1.004] | patched in 0 and 0 of 4 holds |
| a byte of a constant | buster_self | 29.425 | 29.422 | 1.001 [0.997, 1.004] | 0.996 [0.992, 1.000] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synth_o | 21.625 | 21.782 | 1.016 [1.004, 1.028] | 0.985 [0.972, 0.999] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | buster_self | 30.121 | 30.004 | 0.994 [0.988, 0.999] | 0.998 [0.994, 1.002] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synthcpp_g | 54.119 | 53.599 | 0.995 [0.991, 0.998] | 0.995 [0.992, 0.998] | patched in 0 and 0 of 4 holds |

Within the 1% gate: 0 rows over it, 0 open.
