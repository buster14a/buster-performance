`buster-ld`, head `31efed024` over its base `e0c6b1fbe` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `45b68f70521769c0`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.944 | 0.945 | 1.002 [0.993, 1.010] | 0.999 [0.983, 1.015] | 0.996 [0.984, 1.008] | 0.999 1.009 1.001 0.997 | 980 | the same |
| hello, static | 2.057 | 2.057 | 1.000 [0.991, 1.010] | 0.998 [0.988, 1.007] | 1.001 [0.996, 1.008] | 0.992 1.007 1.002 1.000 | 801 | the same |
| SQLite `-O2` | 1.764 | 1.764 | 0.998 [0.988, 1.009] | 1.001 [0.993, 1.010] | 0.999 [0.992, 1.006] | 1.001 1.002 1.002 0.989 | 846 | the same |
| SQLite `-O2 -g` | 1.991 | 1.992 | 1.000 [0.997, 1.003] | 0.998 [0.990, 1.006] | 0.998 [0.992, 1.004] | 1.001 1.001 1.001 0.997 | 2436 | the same |
| RAD Debugger `-O0 -g` | 2.629 | 2.633 | 1.003 [0.997, 1.009] | 0.998 [0.994, 1.003] | 1.002 [0.998, 1.008] | 1.006 1.014 1.003 1.008 0.996 0.996 1.006 0.993 | 1458 | the same |
| 512 C objects `-O2` | 18.136 | 18.167 | 1.001 [0.996, 1.006] | 0.999 [0.993, 1.006] | 1.000 [0.988, 1.012] | 1.005 1.001 0.998 1.000 | 550 | the same |
| 512 C objects `-O2 -g` | 27.480 | 27.488 | 1.002 [0.998, 1.005] | 1.004 [1.000, 1.008] | 0.999 [0.995, 1.004] | 1.000 0.999 1.011 1.004 0.997 1.000 1.000 1.003 | 816 | the same |
| buster's 45 objects, static `-g` | 26.175 | 26.185 | 1.002 [0.996, 1.007] | 1.000 [0.993, 1.008] | 1.003 [0.997, 1.008] | 1.005 1.002 1.003 0.997 | 421 | the same |
| 128 C++ objects `-O2` | 10.555 | 10.566 | 1.002 [0.998, 1.006] | 1.005 [1.000, 1.010] | 0.999 [0.993, 1.004] | 1.002 1.005 1.011 1.003 0.998 1.002 0.993 1.002 | 1535 | the same |
| 128 C++ objects `-O2 -g` | 54.667 | 54.613 | 0.999 [0.991, 1.006] | 1.000 [0.993, 1.008] | 0.999 [0.991, 1.008] | 1.005 0.998 0.998 0.993 | 230 | the same |
| Geometric mean | | | 1.001 | 1.000 | 1.000 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.484 | 0.485 | 0.999 [0.994, 1.007] | 0.992 [0.979, 1.006] | 1.000 [0.991, 1.010] | 0.999 1.002 0.999 0.996 | 1072 | the same |
| hello, static | 1.580 | 1.578 | 0.998 [0.992, 1.005] | 0.999 [0.994, 1.004] | 1.003 [0.995, 1.009] | 0.994 1.003 0.999 0.998 | 864 | the same |
| SQLite `-O2` | 1.173 | 1.174 | 1.002 [0.996, 1.007] | 1.000 [0.993, 1.007] | 1.000 [0.992, 1.008] | 1.000 1.001 0.999 1.006 | 932 | the same |
| SQLite `-O2 -g` | 1.855 | 1.859 | 1.001 [0.997, 1.004] | 0.997 [0.988, 1.007] | 1.002 [0.995, 1.010] | 0.998 1.002 1.000 1.002 | 825 | the same |
| RAD Debugger `-O0 -g` | 3.008 | 3.010 | 1.001 [0.999, 1.002] | 1.001 [0.998, 1.004] | 1.002 [0.997, 1.007] | 1.000 1.002 1.000 1.001 | 691 | the same |
| 512 C objects `-O2` | 45.932 | 45.913 | 1.000 [0.998, 1.001] | 1.000 [0.997, 1.003] | 0.999 [0.995, 1.002] | 0.999 0.999 1.001 1.000 | 84 | the same |
| 512 C objects `-O2 -g` | 70.230 | 70.236 | 1.000 [0.997, 1.004] | 1.000 [0.997, 1.003] | 1.000 [0.997, 1.002] | 0.998 1.001 1.000 1.003 | 56 | the same |
| buster's 45 objects, static `-g` | 57.449 | 57.436 | 1.000 [0.999, 1.001] | 1.000 [0.999, 1.001] | 1.000 [1.000, 1.001] | 0.999 1.000 1.001 1.000 | 68 | the same |
| 128 C++ objects `-O2` | 29.179 | 29.178 | 1.000 [0.999, 1.001] | 1.001 [0.999, 1.003] | 1.001 [1.000, 1.002] | 1.000 1.001 1.000 1.000 | 125 | the same |
| 128 C++ objects `-O2 -g` | 148.132 | 148.361 | 1.001 [0.995, 1.007] | 1.000 [0.996, 1.006] | 1.002 [0.999, 1.006] | 1.003 1.001 0.995 1.005 | 40 | the same |
| Geometric mean | | | 1.000 | 0.999 | 1.001 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.181 | 0.182 | 1.002 [0.995, 1.007] | 1.001 [0.995, 1.007] | 1.003 [0.998, 1.009] | 0.991 1.004 0.998 1.005 1.000 1.009 0.997 1.011 | 832 | patched |
| a function's byte | buster_self | 0.135 | 0.134 | 0.996 [0.989, 1.003] | 1.003 [0.993, 1.014] | 0.998 [0.989, 1.008] | 0.996 0.996 1.002 0.991 | 676 | patched |
| a function's byte | synthcpp_g | 0.338 | 0.339 | 1.003 [0.997, 1.008] | 0.995 [0.984, 1.007] | 1.000 [0.986, 1.014] | 0.999 1.005 1.002 1.005 | 396 | patched |
| an unwind record | synth_o | 0.299 | 0.300 | 1.003 [0.998, 1.007] | 1.002 [0.995, 1.007] | 0.999 [0.991, 1.008] | 1.001 1.002 1.010 1.009 1.000 0.998 0.999 1.000 | 832 | patched |
| an unwind record | buster_self | 0.158 | 0.157 | 0.999 [0.992, 1.007] | 1.001 [0.994, 1.006] | 1.000 [0.986, 1.015] | 1.004 0.997 0.994 1.002 | 672 | patched |
| a letter of a string of its own | synth_o | 0.293 | 0.292 | 0.998 [0.993, 1.002] | 0.997 [0.992, 1.004] | 1.000 [0.991, 1.009] | 0.996 0.997 0.999 0.999 | 1216 | patched |
| a letter of a string of its own | buster_self | 0.261 | 0.262 | 1.002 [0.997, 1.009] | 1.005 [0.997, 1.013] | 0.998 [0.985, 1.012] | 1.000 1.005 1.000 1.002 | 672 | patched |
| a letter of a string of its own | synthcpp_g | 0.335 | 0.335 | 0.999 [0.993, 1.005] | 0.999 [0.990, 1.008] | 1.005 [0.994, 1.016] | 0.998 1.001 0.998 0.997 | 392 | patched |
| a letter of a string that another object has | synth_o | 21.455 | 21.471 | 1.001 [0.994, 1.009] | 1.000 [0.993, 1.005] | 0.997 [0.992, 1.004] | 1.001 0.996 1.007 1.003 | 352 | linked in full |
| a letter of a string that another object has | buster_self | 29.238 | 29.256 | 0.999 [0.993, 1.006] | 1.003 [0.991, 1.016] | 1.004 [0.996, 1.013] | 1.005 0.998 1.000 0.995 | 80 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.767 | 52.742 | 1.000 [0.993, 1.006] | 1.002 [0.995, 1.009] | 1.001 [0.994, 1.008] | 0.999 0.996 1.006 0.997 | 48 | linked in full |
| a byte of a constant | buster_self | 29.079 | 29.099 | 1.000 [0.996, 1.004] | 1.002 [0.993, 1.011] | 0.999 [0.995, 1.003] | 1.001 1.003 0.998 0.999 | 80 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.858 | 21.937 | 1.004 [0.998, 1.008] | 1.001 [0.990, 1.012] | 1.002 [0.988, 1.016] | 1.005 1.003 1.002 1.003 | 336 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.847 | 29.870 | 1.001 [0.995, 1.007] | 1.002 [0.996, 1.006] | 1.000 [0.994, 1.007] | 1.002 0.998 0.999 1.006 | 80 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.595 | 53.531 | 0.998 [0.994, 1.003] | 1.001 [0.994, 1.007] | 0.995 [0.988, 1.004] | 0.997 0.997 1.002 0.997 | 48 | linked in full |

**Whole links:** within 1%, all 20 rows.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0018 0.9929 1.0098
evidence result speed buster-ld hello_pie-one within 0.9990 0.9940 1.0065
evidence result speed buster-ld hello_static-default within 1.0002 0.9907 1.0098
evidence result speed buster-ld hello_static-one within 0.9985 0.9924 1.0046
evidence result speed buster-ld sqlite_o-default within 0.9985 0.9880 1.0088
evidence result speed buster-ld sqlite_o-one within 1.0015 0.9958 1.0067
evidence result speed buster-ld sqlite_g-default within 1.0001 0.9967 1.0034
evidence result speed buster-ld sqlite_g-one within 1.0006 0.9967 1.0042
evidence result speed buster-ld raddbg-default within 1.0026 0.9969 1.0087
evidence result speed buster-ld raddbg-one within 1.0007 0.9991 1.0023
evidence result speed buster-ld synth_o-default within 1.0009 0.9960 1.0058
evidence result speed buster-ld synth_o-one within 0.9997 0.9981 1.0014
evidence result speed buster-ld synth_g-default within 1.0017 0.9980 1.0054
evidence result speed buster-ld synth_g-one within 1.0002 0.9970 1.0038
evidence result speed buster-ld buster_self-default within 1.0017 0.9963 1.0073
evidence result speed buster-ld buster_self-one within 0.9999 0.9990 1.0006
evidence result speed buster-ld synthcpp_o-default within 1.0022 0.9977 1.0064
evidence result speed buster-ld synthcpp_o-one within 1.0000 0.9993 1.0008
evidence result speed buster-ld synthcpp_g-default within 0.9986 0.9911 1.0062
evidence result speed buster-ld synthcpp_g-one within 1.0013 0.9947 1.0074
evidence result speed buster-ld text-synth_o within 1.0019 0.9947 1.0073
evidence result speed buster-ld text-buster_self within 0.9963 0.9892 1.0032
evidence result speed buster-ld text-synthcpp_g within 1.0027 0.9969 1.0080
evidence result speed buster-ld fde-synth_o within 1.0028 0.9982 1.0068
evidence result speed buster-ld fde-buster_self within 0.9994 0.9917 1.0067
evidence result speed buster-ld letter-synth_o within 0.9977 0.9934 1.0019
evidence result speed buster-ld letter-buster_self within 1.0019 0.9970 1.0092
evidence result speed buster-ld letter-synthcpp_g within 0.9986 0.9927 1.0045
evidence result speed buster-ld shared-synth_o within 1.0010 0.9938 1.0091
evidence result speed buster-ld shared-buster_self within 0.9995 0.9928 1.0063
evidence result speed buster-ld shared-synthcpp_g within 0.9997 0.9928 1.0063
evidence result speed buster-ld constant-buster_self within 1.0004 0.9963 1.0044
evidence result speed buster-ld grown-synth_o within 1.0036 0.9976 1.0078
evidence result speed buster-ld grown-buster_self within 1.0011 0.9950 1.0074
evidence result speed buster-ld grown-synthcpp_g within 0.9984 0.9943 1.0026
evidence input links 3961b433fb9872aa

Compared: base `e0c6b1fbe1df9c3a02f333fe59e630254b242e7d` with the tree `aa5767b78a06734e8e2d69fb2d509e4e4861b88b`, head `31efed0245d933bf81d911aab9b56156266c36d2` with the tree `3f5f4f6a9727df08bed40eefa6de263f39b115b7`. The manifest `45b68f70521769c0` has the hashes of what was compared.
evidence base e0c6b1fbe1df9c3a02f333fe59e630254b242e7d aa5767b78a06734e8e2d69fb2d509e4e4861b88b
evidence head 31efed0245d933bf81d911aab9b56156266c36d2 3f5f4f6a9727df08bed40eefa6de263f39b115b7
evidence program base buster-ld+0 3fd3a9b6b7cfac96
evidence program base buster-ld+1 4dd382d251db8b99
evidence program base buster-ld+2 e28c30990b85e93f
evidence program base buster-ld+3 4685d9fa47d0bd98
evidence program head buster-ld+0 52f2665790d2d419
evidence program head buster-ld+1 6744897ae89f1260
evidence program head buster-ld+2 081d2a489e80722c
evidence program head buster-ld+3 3ae990169fa759fe
evidence end
