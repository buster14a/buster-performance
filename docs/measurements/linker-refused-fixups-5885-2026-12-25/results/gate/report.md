`buster-ld`, head `e5a64e940` over its base `6453e1db8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `d243f0d1b117408e`). A round has both builds at four places of their code, and main's a second time. Its ratio is that of the geometric means, and the head's is to both of main's. Each cell is the mean of the rounds without their lowest and highest fifth, with its 95% interval.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.947 | 0.953 | 1.007 [1.005, 1.010] | 1.000 [0.997, 1.003] | 1.011 1.005 1.005 1.011 1.005 | 3277 | the same |
| hello, static | 2.115 | 2.105 | 0.996 [0.992, 1.001] | 0.998 [0.993, 1.003] | 0.995 0.999 | 1064 | the same |
| SQLite `-O2` | 1.904 | 1.910 | 1.003 [1.000, 1.007] | 1.002 [0.998, 1.006] | 1.004 1.002 | 1102 | the same |
| SQLite `-O2 -g` | 2.010 | 2.018 | 1.004 [1.000, 1.009] | 1.001 [0.996, 1.006] | 1.009 1.000 1.007 1.001 | 2160 | the same |
| RAD Debugger `-O0 -g` | 2.616 | 2.624 | 1.001 [0.997, 1.005] | 0.999 [0.995, 1.004] | 1.000 1.003 | 982 | the same |
| 512 C objects `-O2` | 17.969 | 17.971 | 0.995 [0.987, 1.003] | 0.998 [0.988, 1.009] | 0.994 0.997 | 250 | the same |
| 512 C objects `-O2 -g` | 27.046 | 27.065 | 1.001 [0.993, 1.010] | 0.997 [0.990, 1.005] | 0.998 1.005 | 186 | the same |
| buster's 45 objects, static `-g` | 25.746 | 25.749 | 1.001 [0.993, 1.009] | 0.992 [0.985, 1.000] | 1.004 0.997 | 192 | the same |
| 128 C++ objects `-O2` | 10.349 | 10.373 | 0.993 [0.984, 1.001] | 1.007 [0.997, 1.016] | 0.990 0.995 | 353 | the same |
| 128 C++ objects `-O2 -g` | 53.653 | 53.478 | 0.994 [0.990, 0.998] | 1.000 [0.995, 1.006] | 0.995 0.994 | 104 | the same |
| Geometric mean | | | 1.000 | 1.000 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.516 | 0.523 | 1.018 [1.013, 1.023] | 0.998 [0.992, 1.004] | 1.019 1.017 | 1424 | the same, **over 1%** |
| hello, static | 1.642 | 1.643 | 1.001 [0.999, 1.004] | 1.001 [0.998, 1.004] | 0.999 1.004 | 1146 | the same |
| SQLite `-O2` | 1.220 | 1.223 | 1.001 [0.997, 1.006] | 1.003 [0.997, 1.008] | 1.001 1.002 | 1236 | the same |
| SQLite `-O2 -g` | 1.924 | 1.926 | 1.003 [1.000, 1.007] | 1.000 [0.997, 1.004] | 1.005 1.002 | 1093 | the same |
| RAD Debugger `-O0 -g` | 3.068 | 3.073 | 1.001 [0.999, 1.003] | 1.000 [0.998, 1.002] | 1.000 1.002 | 740 | the same |
| 512 C objects `-O2` | 48.524 | 48.607 | 1.000 [0.999, 1.001] | 1.000 [0.999, 1.001] | 1.001 0.999 | 80 | the same |
| 512 C objects `-O2 -g` | 69.490 | 69.541 | 1.000 [0.999, 1.002] | 1.000 [0.999, 1.001] | 1.000 1.001 | 80 | the same |
| buster's 45 objects, static `-g` | 57.782 | 57.826 | 1.000 [0.997, 1.004] | 1.000 [0.996, 1.003] | 1.001 1.000 | 97 | the same |
| 128 C++ objects `-O2` | 29.306 | 29.315 | 1.001 [1.000, 1.001] | 1.000 [0.999, 1.001] | 1.001 1.000 | 80 | the same |
| 128 C++ objects `-O2 -g` | 157.231 | 157.126 | 1.000 [0.996, 1.003] | 1.004 [1.000, 1.008] | 0.998 1.000 | 36 | the same |
| Geometric mean | | | 1.003 | 1.000 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | Path |
| --- | --- | ---: | ---: | ---: | ---: | --- |
| a function's byte | synth_o | 0.361 | 0.288 | 0.855 [0.758, 0.965] | 1.002 [0.906, 1.109] | patched in 4 and 4 of 4 holds |
| a function's byte | buster_self | 0.256 | 0.222 | 0.957 [0.831, 1.103] | 0.892 [0.779, 1.022] | patched in 4 and 4 of 4 holds |
| a function's byte | synthcpp_g | 0.537 | 0.534 | 1.028 [0.973, 1.085] | 0.946 [0.908, 0.986] | patched in 4 and 4 of 4 holds |
| an unwind record | synth_o | 0.416 | 0.448 | 1.068 [0.937, 1.218] | 1.189 [1.059, 1.334] | patched in 4 and 4 of 4 holds |
| an unwind record | buster_self | 0.252 | 0.269 | 1.162 [1.009, 1.339] | 0.903 [0.768, 1.061] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synth_o | 0.392 | 0.439 | 1.176 [1.053, 1.314] | 0.925 [0.821, 1.041] | patched in 4 and 4 of 4 holds, **slower** |
| a letter of a string of its own | buster_self | 0.268 | 0.318 | 1.183 [1.052, 1.331] | 0.986 [0.849, 1.145] | patched in 4 and 4 of 4 holds |
| a letter of a string of its own | synthcpp_g | 0.517 | 0.536 | 1.031 [0.984, 1.081] | 1.023 [0.973, 1.075] | patched in 4 and 4 of 4 holds |
| a letter of a string that another object has | synth_o | 21.453 | 21.628 | 1.006 [0.994, 1.019] | 0.996 [0.983, 1.009] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | buster_self | 29.430 | 29.483 | 1.001 [0.996, 1.005] | 0.997 [0.993, 1.002] | patched in 0 and 0 of 4 holds |
| a letter of a string that another object has | synthcpp_g | 53.312 | 53.378 | 1.003 [0.999, 1.006] | 0.992 [0.989, 0.996] | patched in 0 and 0 of 4 holds |
| a byte of a constant | buster_self | 29.750 | 29.493 | 0.993 [0.989, 0.996] | 0.996 [0.991, 1.000] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synth_o | 21.512 | 21.626 | 1.006 [0.994, 1.018] | 1.021 [1.010, 1.032] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | buster_self | 30.015 | 29.973 | 0.996 [0.992, 1.000] | 0.999 [0.994, 1.004] | patched in 0 and 0 of 4 holds |
| a string that grows, `--incremental` | synthcpp_g | 53.575 | 53.322 | 0.998 [0.996, 1.001] | 0.999 [0.994, 1.004] | patched in 0 and 0 of 4 holds |

**Not within the 1% gate**: 1 rows over it, 0 open, and an edit above is worse.
