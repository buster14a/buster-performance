`buster-ld`, head `b419be935` over its base `e0c6b1fbe` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `8f07b4f5198e866c`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.616 | 0.614 | 0.996 [0.988, 1.004] | 1.000 [0.993, 1.009] | 0.999 [0.989, 1.009] | 1.001 1.003 0.990 0.993 0.994 | 2269 | the same |
| hello, static | 1.978 | 1.978 | 1.000 [0.992, 1.008] | 0.998 [0.987, 1.009] | 0.997 [0.990, 1.004] | 1.009 0.999 0.994 0.999 0.998 | 758 | the same |
| SQLite `-O2` | 1.605 | 1.608 | 1.001 [0.995, 1.008] | 1.001 [0.993, 1.007] | 0.999 [0.990, 1.008] | 1.001 1.002 1.002 1.007 0.994 | 928 | the same |
| SQLite `-O2 -g` | 1.592 | 1.591 | 0.999 [0.997, 1.002] | 1.000 [0.997, 1.004] | 1.000 [0.997, 1.002] | 1.001 1.000 0.998 0.999 0.999 | 2765 | the same |
| RAD Debugger `-O0 -g` | 2.369 | 2.363 | 1.000 [0.990, 1.008] | 1.002 [0.996, 1.010] | 0.999 [0.991, 1.008] | 0.998 0.990 1.006 1.001 1.001 | 615 | the same |
| 512 C objects `-O2` | 17.958 | 17.863 | 0.994 [0.974, 1.009] | 1.001 [0.987, 1.018] | 1.002 [0.984, 1.023] | 0.976 0.983 1.002 1.003 0.994 | 242 | the same |
| 512 C objects `-O2 -g` | 27.336 | 27.232 | 0.995 [0.986, 1.004] | 0.997 [0.984, 1.010] | 0.999 [0.972, 1.022] | 0.995 0.993 0.988 0.998 1.003 | 159 | the same |
| buster's 45 objects, static `-g` | 26.417 | 26.254 | 0.995 [0.988, 1.003] | 1.000 [0.991, 1.011] | 0.995 [0.982, 1.005] | 1.001 1.008 0.988 0.989 1.001 0.986 0.992 0.997 | 263 | the same |
| 128 C++ objects `-O2` | 10.998 | 10.899 | 0.990 [0.975, 1.006] | 1.003 [0.989, 1.018] | 0.999 [0.987, 1.011] | 0.994 0.986 0.985 1.007 1.009 0.991 0.990 0.959 | 621 | the same |
| 128 C++ objects `-O2 -g` | 54.987 | 54.766 | 0.996 [0.989, 1.001] | 1.003 [0.994, 1.012] | 0.999 [0.983, 1.016] | 0.994 0.995 0.997 1.001 0.991 | 75 | the same |
| Geometric mean | | | 0.997 | 1.001 | 0.999 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.383 | 0.381 | 0.996 [0.992, 1.000] | 1.000 [0.997, 1.004] | 0.999 [0.996, 1.002] | 1.000 0.996 0.995 0.995 0.994 | 3165 | the same |
| hello, static | 1.330 | 1.328 | 0.998 [0.996, 1.000] | 1.000 [0.999, 1.002] | 1.000 [0.999, 1.002] | 0.998 0.999 1.000 0.997 0.997 | 600 | the same |
| SQLite `-O2` | 0.988 | 0.986 | 0.998 [0.995, 1.000] | 1.000 [0.998, 1.002] | 0.999 [0.997, 1.001] | 0.996 0.996 0.998 0.999 1.000 | 1253 | the same |
| SQLite `-O2 -g` | 1.622 | 1.618 | 0.997 [0.996, 0.999] | 0.999 [0.996, 1.001] | 1.000 [0.998, 1.001] | 0.996 0.997 0.998 0.997 0.999 | 690 | the same |
| RAD Debugger `-O0 -g` | 2.846 | 2.844 | 0.999 [0.998, 1.001] | 1.000 [0.997, 1.003] | 1.000 [0.999, 1.001] | 1.000 0.999 0.999 0.998 1.001 | 340 | the same |
| 512 C objects `-O2` | 45.895 | 45.938 | 1.001 [0.997, 1.006] | 1.001 [0.993, 1.010] | 0.999 [0.994, 1.005] | 1.003 1.000 0.998 1.006 1.000 | 25 | the same |
| 512 C objects `-O2 -g` | 71.582 | 71.489 | 0.998 [0.985, 1.009] | 0.999 [0.979, 1.020] | 1.000 [0.993, 1.011] | 0.999 0.991 0.990 1.010 0.996 | 20 | the same |
| buster's 45 objects, static `-g` | 58.091 | 58.163 | 1.001 [0.994, 1.008] | 1.007 [0.996, 1.012] | 0.998 [0.993, 1.006] | 1.004 0.993 1.001 1.003 1.001 | 20 | the same |
| 128 C++ objects `-O2` | 29.148 | 29.144 | 0.999 [0.997, 1.002] | 1.000 [0.996, 1.003] | 0.999 [0.995, 1.002] | 0.998 1.001 0.999 1.000 1.001 | 40 | the same |
| 128 C++ objects `-O2 -g` | 156.179 | 155.888 | 0.999 [0.991, 1.007] | 1.004 [0.993, 1.011] | 0.998 [0.983, 1.010] | 1.001 0.997 1.000 0.999 0.998 | 20 | the same |
| Geometric mean | | | 0.999 | 1.001 | 0.999 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.176 | 0.176 | 0.997 [0.990, 1.007] | 0.993 [0.984, 1.005] | 1.000 [0.987, 1.014] | 0.989 1.011 1.004 0.993 0.998 1.003 0.989 0.995 | 160 | patched |
| a function's byte | buster_self | 0.128 | 0.128 | 1.000 [0.990, 1.009] | 0.995 [0.980, 1.003] | 0.998 [0.987, 1.010] | 0.999 0.996 1.004 1.000 1.000 | 180 | patched |
| a function's byte | synthcpp_g | 0.342 | 0.343 | 1.002 [0.996, 1.009] | 0.997 [0.987, 1.008] | 0.998 [0.988, 1.009] | 0.992 0.995 1.002 1.012 1.016 0.997 1.007 1.004 0.998 0.998 0.998 | 252 | patched |
| an unwind record | synth_o | 0.293 | 0.294 | 1.001 [0.993, 1.010] | 1.006 [0.997, 1.015] | 0.994 [0.982, 1.006] | 1.001 0.993 1.009 0.994 1.015 1.008 0.995 0.995 | 160 | patched |
| an unwind record | buster_self | 0.153 | 0.152 | 0.996 [0.986, 1.007] | 0.999 [0.980, 1.019] | 1.001 [0.992, 1.010] | 0.995 0.989 0.989 1.005 1.001 | 180 | patched |
| a letter of a string of its own | synth_o | 0.281 | 0.280 | 0.995 [0.985, 1.005] | 1.003 [0.988, 1.016] | 0.996 [0.984, 1.008] | 0.995 0.988 0.991 0.996 1.006 | 260 | patched |
| a letter of a string of its own | buster_self | 0.250 | 0.249 | 0.994 [0.986, 1.003] | 1.006 [0.992, 1.019] | 1.001 [0.991, 1.011] | 1.004 0.994 0.990 0.991 0.993 | 180 | patched |
| a letter of a string of its own | synthcpp_g | 0.336 | 0.335 | 0.999 [0.987, 1.010] | 1.003 [0.979, 1.030] | 1.002 [0.987, 1.017] | 1.008 0.994 1.005 0.991 0.995 | 104 | patched |
| a letter of a string that another object has | synth_o | 21.495 | 21.509 | 1.000 [0.993, 1.007] | 1.004 [0.995, 1.012] | 1.006 [0.989, 1.025] | 1.011 1.000 0.988 1.001 0.998 0.998 1.002 1.005 | 192 | linked in full |
| a letter of a string that another object has | buster_self | 29.305 | 29.230 | 0.997 [0.988, 1.009] | 0.996 [0.987, 1.008] | 1.009 [1.000, 1.020] | 0.994 0.991 1.009 0.998 0.997 | 40 | linked in full |
| a letter of a string that another object has | synthcpp_g | 53.108 | 53.013 | 0.999 [0.992, 1.005] | 1.003 [0.991, 1.015] | 1.004 [0.991, 1.017] | 0.998 0.995 0.997 1.008 0.997 1.003 0.995 0.990 | 32 | linked in full |
| a byte of a constant | buster_self | 29.119 | 29.200 | 1.001 [0.996, 1.008] | 1.002 [0.996, 1.010] | 1.004 [0.998, 1.013] | 1.000 1.010 0.993 1.007 0.998 1.000 0.998 1.005 | 64 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.910 | 21.928 | 0.999 [0.990, 1.009] | 1.009 [0.990, 1.025] | 0.997 [0.971, 1.022] | 0.998 1.007 0.991 1.002 0.996 | 120 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.984 | 29.964 | 0.998 [0.994, 1.003] | 0.999 [0.992, 1.006] | 1.000 [0.991, 1.008] | 0.993 1.000 0.999 1.000 1.000 | 40 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 54.252 | 54.243 | 1.000 [0.990, 1.009] | 1.000 [0.990, 1.010] | 1.002 [0.990, 1.013] | 1.002 0.995 0.997 1.001 1.000 1.002 1.004 0.998 | 32 | linked in full |

**Whole links:** within 1%, all 20 rows.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 0.9964 0.9880 1.0042
evidence result speed buster-ld hello_pie-one within 0.9960 0.9922 0.9997
evidence result speed buster-ld hello_static-default within 0.9999 0.9916 1.0082
evidence result speed buster-ld hello_static-one within 0.9984 0.9964 1.0004
evidence result speed buster-ld sqlite_o-default within 1.0007 0.9946 1.0077
evidence result speed buster-ld sqlite_o-one within 0.9978 0.9951 1.0004
evidence result speed buster-ld sqlite_g-default within 0.9995 0.9975 1.0015
evidence result speed buster-ld sqlite_g-one within 0.9974 0.9961 0.9987
evidence result speed buster-ld raddbg-default within 0.9999 0.9900 1.0079
evidence result speed buster-ld raddbg-one within 0.9994 0.9979 1.0012
evidence result speed buster-ld synth_o-default within 0.9943 0.9737 1.0088
evidence result speed buster-ld synth_o-one within 1.0014 0.9968 1.0059
evidence result speed buster-ld synth_g-default within 0.9949 0.9856 1.0042
evidence result speed buster-ld synth_g-one within 0.9980 0.9852 1.0093
evidence result speed buster-ld buster_self-default within 0.9950 0.9876 1.0031
evidence result speed buster-ld buster_self-one within 1.0012 0.9940 1.0079
evidence result speed buster-ld synthcpp_o-default within 0.9901 0.9745 1.0056
evidence result speed buster-ld synthcpp_o-one within 0.9994 0.9970 1.0020
evidence result speed buster-ld synthcpp_g-default within 0.9956 0.9894 1.0015
evidence result speed buster-ld synthcpp_g-one within 0.9988 0.9910 1.0067
evidence result speed buster-ld text-synth_o within 0.9972 0.9898 1.0067
evidence result speed buster-ld text-buster_self within 1.0002 0.9901 1.0087
evidence result speed buster-ld text-synthcpp_g within 1.0023 0.9957 1.0089
evidence result speed buster-ld fde-synth_o within 1.0009 0.9930 1.0097
evidence result speed buster-ld fde-buster_self within 0.9961 0.9856 1.0068
evidence result speed buster-ld letter-synth_o within 0.9952 0.9854 1.0053
evidence result speed buster-ld letter-buster_self within 0.9941 0.9862 1.0031
evidence result speed buster-ld letter-synthcpp_g within 0.9987 0.9872 1.0098
evidence result speed buster-ld shared-synth_o within 1.0002 0.9934 1.0072
evidence result speed buster-ld shared-buster_self within 0.9970 0.9880 1.0088
evidence result speed buster-ld shared-synthcpp_g within 0.9988 0.9922 1.0054
evidence result speed buster-ld constant-buster_self within 1.0013 0.9958 1.0078
evidence result speed buster-ld grown-synth_o within 0.9990 0.9903 1.0085
evidence result speed buster-ld grown-buster_self within 0.9983 0.9938 1.0033
evidence result speed buster-ld grown-synthcpp_g within 0.9999 0.9905 1.0094
evidence input links 3961b433fb9872aa

Compared: base `e0c6b1fbe1df9c3a02f333fe59e630254b242e7d` with the tree `aa5767b78a06734e8e2d69fb2d509e4e4861b88b`, head `b419be935c050d6822c5c529c72a43c8d9696fe8` with the tree `45ed49c9a84f4de8cba48b0c5922779d6cda4d81`. The manifest `8f07b4f5198e866c` has the hashes of what was compared.
evidence base e0c6b1fbe1df9c3a02f333fe59e630254b242e7d aa5767b78a06734e8e2d69fb2d509e4e4861b88b
evidence head b419be935c050d6822c5c529c72a43c8d9696fe8 45ed49c9a84f4de8cba48b0c5922779d6cda4d81
evidence program base buster-ld+0 3fd3a9b6b7cfac96
evidence program base buster-ld+1 4dd382d251db8b99
evidence program base buster-ld+2 e28c30990b85e93f
evidence program base buster-ld+3 4685d9fa47d0bd98
evidence program head buster-ld+0 a7de40abe97bb897
evidence program head buster-ld+1 2c904eebf49c3a6b
evidence program head buster-ld+2 a9326364eacf4527
evidence program head buster-ld+3 69f435dbc16e16e2
evidence end
