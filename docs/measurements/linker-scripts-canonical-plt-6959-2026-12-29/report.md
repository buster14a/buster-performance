`buster-ld`, head `44cef3e92` over its base `802d7571c` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `f99378f7dab600b2`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together. A row's limit is 1%, and 2% for each of the 18 noisy ones, whose mean has 1%.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.633 | 0.635 | 1.004 [0.999, 1.008] | 1.000 [0.994, 1.006] | 1.002 [0.995, 1.006] | 1.001 1.002 1.004 1.008 1.014 1.007 0.991 1.000 1.001 1.001 1.008 | 4839 | 1% | the same |
| hello, static | 1.981 | 1.989 | 1.004 [1.000, 1.007] | 0.998 [0.991, 1.005] | 1.004 [0.997, 1.011] | 1.002 1.001 1.006 1.004 1.004 | 753 | 1% | the same |
| SQLite `-O2` | 1.617 | 1.618 | 1.002 [0.997, 1.007] | 0.994 [0.983, 1.004] | 1.000 [0.991, 1.010] | 1.004 1.003 1.000 1.007 0.998 | 918 | 1% | the same |
| SQLite `-O2 -g` | 1.594 | 1.596 | 1.001 [0.995, 1.007] | 0.998 [0.994, 1.002] | 1.000 [0.996, 1.004] | 1.002 1.003 1.002 0.995 1.006 | 914 | 2% | the same |
| RAD Debugger `-O0 -g` | 2.366 | 2.365 | 1.001 [0.994, 1.007] | 1.003 [0.995, 1.011] | 0.996 [0.991, 1.001] | 0.994 1.000 1.004 1.005 0.999 | 622 | 1% | the same |
| 512 C objects `-O2` | 17.768 | 17.665 | 0.998 [0.982, 1.019] | 1.000 [0.980, 1.015] | 0.994 [0.977, 1.008] | 0.984 1.011 1.013 1.055 0.997 0.976 1.008 1.006 0.972 0.991 0.984 | 167 | 2% | the same |
| 512 C objects `-O2 -g` | 27.146 | 27.092 | 0.993 [0.977, 1.008] | 0.991 [0.970, 1.017] | 1.006 [0.984, 1.029] | 1.002 0.996 0.982 0.982 1.003 | 49 | 2% | the same |
| buster's 45 objects, static `-g` | 26.235 | 26.486 | 1.006 [0.993, 1.019] | 1.010 [0.985, 1.032] | 1.012 [0.971, 1.048] | 1.001 1.017 1.012 0.998 1.008 | 50 | 2% | the same |
| 128 C++ objects `-O2` | 10.709 | 10.860 | 1.012 [1.003, 1.027] | 1.003 [0.990, 1.020] | 1.003 [0.990, 1.019] | 1.003 1.012 0.990 1.014 0.979 1.019 0.993 1.032 1.027 1.021 1.063 1.018 1.057 1.003 0.997 1.027 1.006 1.024 1.005 1.010 | 508 | 2% | the same, *undecided* |
| 128 C++ objects `-O2 -g` | 54.859 | 54.595 | 0.996 [0.983, 1.018] | 0.994 [0.978, 1.008] | 1.000 [0.983, 1.012] | 0.985 1.005 0.990 1.006 1.012 | 20 | 2% | the same |
| Geometric mean | | | 1.002 | 0.999 | 1.002 | | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.390 | 0.391 | 1.001 [0.999, 1.003] | 0.999 [0.997, 1.002] | 0.998 [0.995, 1.002] | 1.000 1.002 1.001 1.001 1.002 | 3135 | 1% | the same |
| hello, static | 1.338 | 1.339 | 1.002 [1.000, 1.003] | 0.999 [0.998, 1.001] | 1.001 [0.999, 1.003] | 1.002 1.002 1.001 1.002 1.002 | 540 | 1% | the same |
| SQLite `-O2` | 0.994 | 0.996 | 1.001 [0.999, 1.003] | 1.000 [0.998, 1.001] | 1.000 [0.997, 1.003] | 1.001 1.002 1.001 0.999 1.002 | 1337 | 1% | the same |
| SQLite `-O2 -g` | 1.634 | 1.636 | 1.001 [0.999, 1.002] | 1.001 [0.999, 1.004] | 1.000 [0.998, 1.001] | 1.001 0.999 1.002 1.000 1.000 | 613 | 1% | the same |
| RAD Debugger `-O0 -g` | 2.832 | 2.835 | 1.001 [1.000, 1.002] | 1.000 [0.999, 1.002] | 1.000 [0.999, 1.001] | 1.002 1.000 1.002 1.001 1.001 | 340 | 1% | the same |
| 512 C objects `-O2` | 45.943 | 45.962 | 1.001 [0.998, 1.003] | 0.998 [0.993, 1.003] | 1.000 [0.996, 1.004] | 1.003 0.999 0.999 1.002 1.000 | 25 | 1% | the same |
| 512 C objects `-O2 -g` | 71.512 | 71.436 | 1.000 [0.989, 1.007] | 0.996 [0.986, 1.007] | 1.001 [0.987, 1.015] | 0.990 0.999 1.004 1.004 0.994 | 20 | 1% | the same |
| buster's 45 objects, static `-g` | 58.177 | 58.167 | 0.998 [0.990, 1.009] | 0.999 [0.982, 1.013] | 0.998 [0.987, 1.010] | 0.997 1.004 1.006 0.991 0.996 | 20 | 1% | the same |
| 128 C++ objects `-O2` | 29.083 | 29.126 | 1.002 [1.000, 1.004] | 1.001 [0.996, 1.004] | 1.001 [0.999, 1.004] | 1.002 1.001 1.002 1.001 1.003 | 40 | 1% | the same |
| 128 C++ objects `-O2 -g` | 155.329 | 155.045 | 0.997 [0.986, 1.008] | 1.004 [0.992, 1.012] | 0.995 [0.985, 1.005] | 1.002 1.004 0.995 0.998 0.985 | 20 | 1% | the same |
| Geometric mean | | | 1.000 | 1.000 | 1.000 | | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| a function's byte | synth_o | 0.176 | 0.175 | 0.993 [0.981, 1.007] | 0.998 [0.981, 1.011] | 0.997 [0.978, 1.012] | 0.995 0.979 0.998 0.997 1.001 | 100 | 2% | patched |
| a function's byte | buster_self | 0.129 | 0.129 | 1.002 [0.986, 1.013] | 0.998 [0.975, 1.020] | 0.997 [0.968, 1.021] | 1.001 0.994 1.002 0.988 1.013 | 60 | 2% | patched |
| a function's byte | synthcpp_g | 0.341 | 0.344 | 1.006 [0.993, 1.018] | 0.987 [0.946, 1.034] | 1.015 [0.991, 1.037] | 1.015 0.998 1.002 1.007 1.007 | 40 | 2% | patched |
| an unwind record | synth_o | 0.291 | 0.292 | 1.003 [0.990, 1.014] | 0.996 [0.979, 1.014] | 0.999 [0.984, 1.013] | 1.007 0.996 1.007 0.995 1.010 | 100 | 2% | patched |
| an unwind record | buster_self | 0.152 | 0.152 | 0.999 [0.981, 1.019] | 1.007 [0.988, 1.023] | 1.008 [0.992, 1.025] | 0.986 1.020 1.002 0.998 0.992 | 60 | 2% | patched |
| a letter of a string of its own | synth_o | 0.282 | 0.281 | 1.000 [0.989, 1.012] | 0.992 [0.979, 1.004] | 0.994 [0.977, 1.004] | 0.997 1.020 1.002 0.986 1.015 0.995 0.990 0.998 | 160 | 2% | patched |
| a letter of a string of its own | buster_self | 0.250 | 0.250 | 1.000 [0.990, 1.011] | 1.011 [0.995, 1.030] | 0.999 [0.971, 1.025] | 1.005 1.008 1.002 0.990 0.998 | 60 | 2% | patched |
| a letter of a string of its own | synthcpp_g | 0.335 | 0.332 | 0.992 [0.977, 1.007] | 0.999 [0.975, 1.025] | 0.997 [0.975, 1.012] | 0.988 1.018 0.967 1.005 0.997 0.993 0.982 0.986 | 64 | 2% | patched |
| a letter of a string that another object has | synth_o | 21.362 | 21.256 | 0.996 [0.985, 1.008] | 0.993 [0.971, 1.014] | 1.007 [0.986, 1.032] | 0.994 0.992 1.002 0.988 1.007 | 40 | 2% | linked in full |
| a letter of a string that another object has | buster_self | 29.198 | 29.199 | 1.000 [0.994, 1.006] | 1.005 [0.994, 1.014] | 0.998 [0.991, 1.007] | 1.001 0.997 1.004 0.999 1.002 | 40 | 1% | linked in full |
| a letter of a string that another object has | synthcpp_g | 53.154 | 53.180 | 1.001 [0.995, 1.008] | 0.999 [0.990, 1.008] | 1.001 [0.993, 1.009] | 1.006 0.997 0.997 1.003 0.997 1.001 1.003 1.000 | 32 | 2% | linked in full |
| a byte of a constant | buster_self | 29.236 | 29.310 | 1.004 [1.000, 1.008] | 1.000 [0.994, 1.009] | 0.997 [0.988, 1.004] | 1.006 1.005 1.002 1.008 1.006 1.001 0.998 1.009 | 64 | 1% | linked in full |
| a string that grows, `--incremental` | synth_o | 21.816 | 21.785 | 0.997 [0.984, 1.010] | 1.005 [0.987, 1.028] | 1.001 [0.987, 1.018] | 1.016 0.977 0.993 1.003 1.004 1.009 0.985 0.991 | 64 | 2% | linked in full |
| a string that grows, `--incremental` | buster_self | 29.970 | 30.012 | 1.002 [0.997, 1.006] | 1.002 [0.996, 1.008] | 1.000 [0.991, 1.016] | 1.004 1.002 1.000 1.001 1.002 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 54.172 | 54.156 | 0.999 [0.993, 1.005] | 0.997 [0.987, 1.007] | 0.996 [0.983, 1.009] | 1.008 0.996 1.004 0.998 0.996 1.002 0.999 0.995 | 32 | 2% | linked in full |

**Whole links: not within the limits.** Of 20 rows 0 are over theirs, 1 undecided after 20 holds and 0 at fault. Undecided: synthcpp_o-default.
**Relinks:** all 15 rows are within their limits, 3 within 1% and 12 noisy ones within 2%.
**Noisy rows together:** within 1%. The mean of all 18 ratios is 0.9997 [0.9967, 1.0031].

Compared: base `802d7571cefbcc7f0f9bc48eec88a727741b247b` with the tree `335e839b3906190ed91b8b8d685883c78ba184f5`, head `44cef3e9286afe77c13d232a4fe6307eadbef2f5` with the tree `26b115daafad70d71c99a2aca8bc345971e5316f`. The manifest `f99378f7dab600b2` has the hashes of what was compared.
