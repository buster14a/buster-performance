`buster-ld`, head `c3d60e669` over its base `ce8d26ea8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `bd2a18aa26d09317`). A round has both builds at four places of their code, and main's a second time. Its ratio is that of the geometric means, and the head's is to both of main's. Each cell is the mean of the rounds without their lowest and highest fifth, with its 95% interval.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.936 | 0.940 | 1.005 [1.001, 1.009] | 1.001 [0.996, 1.005] | 1.008 1.002 1.005 | 1976 | the same |
| 512 C objects `-O2` | 17.819 | 17.833 | 0.996 [0.987, 1.005] | 1.002 [0.991, 1.012] | 0.994 0.998 | 250 | the same |
| 128 C++ objects `-O2 -g` | 53.831 | 53.602 | 0.998 [0.994, 1.002] | 0.995 [0.990, 1.001] | 0.997 0.998 | 104 | the same |
| Geometric mean | | | 1.000 | 0.999 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.513 | 0.519 | 1.016 [1.012, 1.020] | 1.003 [0.998, 1.008] | 1.012 1.016 1.020 | 2143 | the same, **over 1%** |
| 512 C objects `-O2` | 45.831 | 45.914 | 1.000 [0.999, 1.001] | 1.003 [1.002, 1.004] | 1.000 1.000 | 80 | the same |
| 128 C++ objects `-O2 -g` | 159.989 | 159.916 | 0.999 [0.996, 1.003] | 0.999 [0.995, 1.003] | 0.999 0.999 | 36 | the same |
| Geometric mean | | | 1.005 | 1.002 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | Path |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| a function's byte | synth_o | 0.285 | 0.253 | 0.944 [0.846, 1.054] | 0.984 [0.855, 1.131] | patched in 4 and 4 of 4 holds |
| a function's byte | buster_self | 0.208 | 0.245 | 1.109 [0.974, 1.263] | 1.158 [0.991, 1.354] | patched in 4 and 4 of 4 holds |
| a function's byte | synthcpp_g | 0.490 | 0.503 | 1.003 [0.954, 1.054] | 1.076 [1.026, 1.127] | patched in 4 and 4 of 4 holds |
| an unwind record | synth_o | 0.410 | 0.404 | 1.020 [0.914, 1.138] | 0.965 [0.840, 1.109] | patched in 4 and 4 of 4 holds |
| an unwind record | buster_self | 0.238 | 0.238 | 1.057 [0.884, 1.264] | 0.993 [0.873, 1.131] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synth_o | 0.347 | 0.346 | 1.031 [0.929, 1.144] | 0.957 [0.861, 1.063] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | buster_self | 0.282 | 0.298 | 1.056 [0.936, 1.191] | 1.065 [0.925, 1.226] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synthcpp_g | 0.542 | 0.509 | 0.984 [0.934, 1.037] | 0.978 [0.933, 1.024] | patched in 4 and 4 of 4 holds |
| a letter of a string that another object has | synth_o | 21.267 | 21.293 | 1.002 [0.990, 1.014] | 0.992 [0.975, 1.009] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | buster_self | 29.556 | 29.402 | 0.999 [0.995, 1.003] | 0.993 [0.986, 1.001] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | synthcpp_g | 53.462 | 53.243 | 0.997 [0.994, 1.001] | 0.996 [0.992, 1.001] | patched in 0 and 0 of 4 holds |
| a byte of a constant | buster_self | 29.582 | 29.396 | 0.994 [0.990, 0.998] | 1.001 [0.994, 1.007] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synth_o | 21.939 | 21.714 | 0.999 [0.989, 1.010] | 0.991 [0.980, 1.003] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | buster_self | 30.296 | 30.152 | 0.999 [0.994, 1.003] | 0.992 [0.986, 0.997] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synthcpp_g | 54.218 | 53.969 | 0.997 [0.994, 1.001] | 1.002 [0.996, 1.008] | patched in 0 and 0 of 4 holds |

**Not within the 1% gate**: 1 rows over it, 0 open.
