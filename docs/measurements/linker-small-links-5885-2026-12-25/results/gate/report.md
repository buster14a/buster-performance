`buster-ld`, head `a6835941d` over its base `e91559581` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `5effad4717b0d14e`). A round has both builds at four places of their code, and main's a second time. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with its 95% interval. The head's is taken against each of main's two runs, and is the mean of both.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.962 | 0.918 | 0.953 [0.949, 0.957] | 1.000 [0.995, 1.005] | 0.956 0.951 | 1314 | the same |
| hello, static | 2.117 | 2.118 | 0.999 [0.995, 1.003] | 1.004 [0.999, 1.009] | 0.999 0.999 | 1062 | the same |
| SQLite `-O2` | 1.921 | 1.861 | 0.970 [0.967, 0.973] | 0.998 [0.994, 1.002] | 0.969 0.971 | 1103 | the same |
| SQLite `-O2 -g` | 2.009 | 1.981 | 0.988 [0.983, 0.994] | 0.998 [0.991, 1.005] | 0.994 0.983 | 1083 | the same |
| RAD Debugger `-O0 -g` | 2.640 | 2.612 | 0.989 [0.985, 0.993] | 1.001 [0.995, 1.006] | 0.993 0.985 | 977 | the same |
| 512 C objects `-O2` | 17.968 | 17.881 | 0.990 [0.982, 0.998] | 1.006 [0.995, 1.017] | 0.998 0.983 | 250 | the same |
| 512 C objects `-O2 -g` | 27.122 | 27.186 | 1.002 [0.995, 1.008] | 1.002 [0.994, 1.010] | 1.004 0.999 | 184 | the same |
| buster's 45 objects, static `-g` | 25.599 | 25.508 | 0.997 [0.991, 1.003] | 0.994 [0.987, 1.000] | 1.003 0.992 | 194 | the same |
| 128 C++ objects `-O2` | 10.395 | 10.368 | 0.999 [0.992, 1.006] | 0.997 [0.989, 1.006] | 0.997 1.001 | 353 | the same |
| 128 C++ objects `-O2 -g` | 53.437 | 53.430 | 1.001 [0.996, 1.005] | 0.998 [0.993, 1.003] | 1.001 1.000 | 105 | the same |
| Geometric mean | | | 0.989 | 1.000 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.518 | 0.481 | 0.931 [0.926, 0.935] | 1.001 [0.995, 1.007] | 0.930 0.931 | 1428 | the same |
| hello, static | 1.643 | 1.641 | 0.999 [0.996, 1.001] | 0.999 [0.995, 1.002] | 0.998 0.999 | 1147 | the same |
| SQLite `-O2` | 1.211 | 1.166 | 0.962 [0.958, 0.966] | 1.003 [0.998, 1.009] | 0.962 0.962 | 1242 | the same |
| SQLite `-O2 -g` | 1.907 | 1.848 | 0.969 [0.966, 0.973] | 1.004 [1.000, 1.008] | 0.968 0.971 | 1100 | the same |
| RAD Debugger `-O0 -g` | 3.016 | 2.940 | 0.976 [0.974, 0.978] | 0.998 [0.996, 1.001] | 0.976 0.976 | 600 | the same |
| 512 C objects `-O2` | 45.692 | 45.658 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.001] | 1.001 0.998 | 80 | the same |
| 512 C objects `-O2 -g` | 69.175 | 69.109 | 1.000 [0.998, 1.001] | 1.000 [0.998, 1.001] | 1.001 0.998 | 80 | the same |
| buster's 45 objects, static `-g` | 55.400 | 55.359 | 1.000 [0.998, 1.001] | 1.001 [0.999, 1.003] | 0.999 1.000 | 91 | the same |
| 128 C++ objects `-O2` | 29.534 | 29.533 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.000] | 1.000 1.001 | 80 | the same |
| 128 C++ objects `-O2 -g` | 146.901 | 147.120 | 1.002 [1.000, 1.005] | 1.000 [0.997, 1.004] | 1.001 1.003 | 40 | the same |
| Geometric mean | | | 0.984 | 1.000 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | Path |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| a function's byte | synth_o | 0.313 | 0.286 | 0.935 [0.787, 1.111] | 0.986 [0.863, 1.125] | patched in 4 and 4 of 4 holds |
| a function's byte | buster_self | 0.221 | 0.213 | 1.000 [0.882, 1.134] | 0.933 [0.814, 1.068] | patched in 4 and 4 of 4 holds |
| a function's byte | synthcpp_g | 0.466 | 0.474 | 0.985 [0.938, 1.033] | 1.065 [1.018, 1.115] | patched in 4 and 4 of 4 holds |
| an unwind record | synth_o | 0.442 | 0.391 | 0.904 [0.789, 1.035] | 0.938 [0.803, 1.096] | patched in 4 and 4 of 4 holds |
| an unwind record | buster_self | 0.227 | 0.252 | 1.091 [0.947, 1.257] | 1.051 [0.906, 1.219] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synth_o | 0.438 | 0.427 | 1.003 [0.898, 1.119] | 0.881 [0.778, 0.997] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | buster_self | 0.310 | 0.363 | 1.100 [1.030, 1.175] | 1.078 [0.979, 1.187] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synthcpp_g | 0.544 | 0.526 | 0.954 [0.915, 0.995] | 1.010 [0.951, 1.072] | patched in 4 and 4 of 4 holds |
| a letter of a string that another object has | synth_o | 21.053 | 21.132 | 1.010 [1.000, 1.021] | 0.990 [0.977, 1.004] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | buster_self | 29.381 | 29.615 | 1.006 [1.001, 1.011] | 1.003 [0.997, 1.009] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | synthcpp_g | 53.427 | 53.691 | 1.005 [1.000, 1.009] | 0.996 [0.991, 1.001] | patched in 0 and 0 of 4 holds |
| a byte of a constant | buster_self | 29.594 | 29.485 | 0.996 [0.992, 0.999] | 0.998 [0.992, 1.005] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synth_o | 21.497 | 21.244 | 0.984 [0.975, 0.993] | 1.004 [0.989, 1.018] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | buster_self | 30.086 | 30.226 | 1.002 [0.998, 1.006] | 1.001 [0.996, 1.007] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synthcpp_g | 53.819 | 53.923 | 1.007 [1.004, 1.010] | 0.986 [0.982, 0.990] | patched in 0 and 0 of 4 holds |

Within the 1% gate: 0 rows over it, 0 open.
