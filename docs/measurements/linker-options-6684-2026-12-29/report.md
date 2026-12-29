`buster-ld`, head `0d13556c6` over its base `e0c6b1fbe` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `e70e20c39c46e192`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.943 | 0.943 | 1.000 [0.991, 1.009] | 1.004 [0.996, 1.014] | 1.001 [0.994, 1.007] | 0.998 0.993 1.006 1.002 | 980 | the same |
| hello, static | 2.033 | 2.032 | 0.999 [0.991, 1.007] | 0.999 [0.991, 1.009] | 0.995 [0.985, 1.007] | 1.004 0.995 1.003 0.995 | 804 | the same |
| SQLite `-O2` | 1.816 | 1.806 | 0.997 [0.992, 1.001] | 1.001 [0.995, 1.008] | 1.001 [0.993, 1.008] | 0.996 0.994 0.998 0.999 | 837 | the same |
| SQLite `-O2 -g` | 1.984 | 1.989 | 1.003 [0.998, 1.007] | 0.999 [0.991, 1.007] | 1.003 [0.998, 1.008] | 1.007 1.001 1.001 1.002 | 2440 | the same |
| RAD Debugger `-O0 -g` | 2.625 | 2.622 | 1.001 [0.995, 1.008] | 1.000 [0.993, 1.005] | 1.002 [0.996, 1.009] | 1.001 0.996 1.004 1.005 | 732 | the same |
| 512 C objects `-O2` | 17.923 | 18.038 | 1.006 [1.002, 1.010] | 1.001 [0.997, 1.006] | 0.998 [0.993, 1.002] | 1.005 1.001 1.009 1.013 1.008 1.001 1.001 1.012 | 1109 | the same, *undecided* |
| 512 C objects `-O2 -g` | 27.458 | 27.526 | 1.002 [0.996, 1.007] | 1.000 [0.991, 1.009] | 0.997 [0.991, 1.003] | 1.000 1.005 0.998 1.005 | 408 | the same |
| buster's 45 objects, static `-g` | 26.504 | 26.420 | 0.997 [0.989, 1.005] | 1.003 [0.997, 1.010] | 0.997 [0.992, 1.003] | 0.997 0.991 1.003 0.997 | 419 | the same |
| 128 C++ objects `-O2` | 10.556 | 10.566 | 1.001 [0.997, 1.005] | 1.005 [1.000, 1.009] | 1.001 [0.995, 1.007] | 1.000 0.990 1.006 1.003 1.001 1.004 1.002 1.000 | 1537 | the same |
| 128 C++ objects `-O2 -g` | 54.496 | 54.467 | 0.999 [0.995, 1.003] | 1.001 [0.997, 1.004] | 1.000 [0.997, 1.003] | 0.998 1.001 0.996 1.001 | 231 | the same |
| Geometric mean | | | 1.000 | 1.001 | 0.999 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.483 | 0.484 | 1.002 [0.996, 1.007] | 0.997 [0.991, 1.004] | 1.000 [0.995, 1.005] | 1.006 0.998 0.987 1.005 1.000 1.001 1.005 1.009 | 2144 | the same |
| hello, static | 1.573 | 1.568 | 0.998 [0.994, 1.002] | 0.998 [0.991, 1.007] | 0.999 [0.993, 1.005] | 0.998 0.999 0.995 0.998 | 867 | the same |
| SQLite `-O2` | 1.177 | 1.176 | 1.000 [0.993, 1.008] | 0.995 [0.987, 1.000] | 0.995 [0.985, 1.005] | 1.004 0.996 0.997 1.005 | 931 | the same |
| SQLite `-O2 -g` | 1.879 | 1.881 | 1.001 [0.998, 1.003] | 0.999 [0.987, 1.011] | 1.001 [0.995, 1.007] | 1.002 1.000 0.999 1.001 | 821 | the same |
| RAD Debugger `-O0 -g` | 3.005 | 3.003 | 1.001 [0.999, 1.003] | 1.000 [0.997, 1.002] | 1.000 [0.998, 1.003] | 1.001 1.001 1.000 1.001 | 692 | the same |
| 512 C objects `-O2` | 45.731 | 45.814 | 1.002 [1.000, 1.004] | 1.002 [1.000, 1.004] | 0.999 [0.997, 1.001] | 1.001 1.004 1.000 1.002 | 84 | the same |
| 512 C objects `-O2 -g` | 70.349 | 70.361 | 1.000 [0.999, 1.002] | 1.000 [0.997, 1.003] | 1.001 [0.998, 1.003] | 1.001 0.999 1.000 1.000 | 56 | the same |
| buster's 45 objects, static `-g` | 57.428 | 57.418 | 1.000 [0.997, 1.001] | 1.000 [0.999, 1.002] | 1.001 [1.000, 1.001] | 1.000 0.997 1.000 1.000 | 68 | the same |
| 128 C++ objects `-O2` | 29.177 | 29.176 | 1.000 [0.999, 1.001] | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.001] | 1.000 1.000 0.999 1.001 | 125 | the same |
| 128 C++ objects `-O2 -g` | 148.171 | 148.209 | 1.001 [0.995, 1.006] | 1.000 [0.994, 1.003] | 1.002 [0.998, 1.006] | 1.003 0.999 0.996 1.003 | 40 | the same |
| Geometric mean | | | 1.000 | 0.999 | 1.000 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.182 | 0.182 | 0.999 [0.990, 1.008] | 0.996 [0.982, 1.011] | 1.002 [0.988, 1.015] | 0.992 1.005 1.002 0.996 | 416 | patched |
| a function's byte | buster_self | 0.135 | 0.135 | 1.000 [0.990, 1.009] | 1.001 [0.984, 1.017] | 0.999 [0.987, 1.012] | 1.004 1.005 0.994 0.995 | 672 | patched |
| a function's byte | synthcpp_g | 0.336 | 0.336 | 1.001 [0.995, 1.009] | 1.001 [0.986, 1.016] | 0.994 [0.985, 1.002] | 1.002 1.001 1.004 0.997 | 396 | patched |
| an unwind record | synth_o | 0.296 | 0.296 | 0.998 [0.991, 1.005] | 1.004 [0.996, 1.013] | 0.997 [0.978, 1.017] | 0.997 0.993 1.001 1.003 | 412 | patched |
| an unwind record | buster_self | 0.158 | 0.158 | 0.999 [0.991, 1.008] | 0.996 [0.990, 1.002] | 1.003 [0.998, 1.010] | 1.004 0.995 1.004 0.994 | 676 | patched |
| a letter of a string of its own | synth_o | 0.290 | 0.291 | 1.002 [0.997, 1.007] | 1.000 [0.995, 1.004] | 1.002 [0.998, 1.008] | 1.007 0.997 1.008 1.011 1.004 0.997 0.993 0.999 | 2440 | patched |
| a letter of a string of its own | buster_self | 0.261 | 0.260 | 0.998 [0.988, 1.009] | 0.997 [0.988, 1.007] | 1.002 [0.991, 1.013] | 1.007 0.993 0.998 0.995 | 672 | patched |
| a letter of a string of its own | synthcpp_g | 0.334 | 0.335 | 1.004 [1.000, 1.009] | 1.006 [0.995, 1.018] | 1.001 [0.995, 1.008] | 1.006 1.008 1.005 1.006 0.998 1.012 1.003 0.997 | 792 | patched |
| a letter of a string that another object has | synth_o | 21.495 | 21.437 | 0.997 [0.990, 1.003] | 1.003 [0.995, 1.012] | 0.997 [0.991, 1.004] | 1.001 0.991 0.998 0.996 | 352 | linked in full |
| a letter of a string that another object has | buster_self | 29.183 | 29.263 | 1.001 [0.997, 1.005] | 0.996 [0.991, 1.001] | 1.000 [0.996, 1.005] | 0.998 1.001 1.002 1.004 | 80 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.675 | 52.735 | 1.000 [0.994, 1.005] | 1.002 [0.995, 1.009] | 1.003 [0.996, 1.009] | 1.003 0.997 1.001 0.997 | 48 | linked in full |
| a byte of a constant | buster_self | 29.253 | 29.260 | 0.999 [0.996, 1.003] | 1.005 [0.995, 1.015] | 1.002 [0.994, 1.010] | 0.999 1.000 0.996 1.001 | 80 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.812 | 21.860 | 1.002 [0.998, 1.006] | 0.997 [0.989, 1.007] | 1.001 [0.991, 1.010] | 1.003 1.000 1.004 1.000 | 344 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.869 | 29.862 | 0.999 [0.996, 1.003] | 0.998 [0.993, 1.003] | 1.000 [0.996, 1.007] | 0.998 1.002 0.997 1.000 | 80 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.238 | 53.427 | 1.003 [0.999, 1.007] | 1.002 [0.995, 1.009] | 0.997 [0.990, 1.006] | 1.005 1.001 1.004 1.001 | 48 | linked in full |

**Whole links: not within 1%.** Of 20 rows 0 are over it, 1 undecided after 8 holds and 0 at fault. Undecided: synth_o-default.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0001 0.9910 1.0088
evidence result speed buster-ld hello_pie-one within 1.0016 0.9958 1.0068
evidence result speed buster-ld hello_static-default within 0.9991 0.9914 1.0071
evidence result speed buster-ld hello_static-one within 0.9977 0.9938 1.0016
evidence result speed buster-ld sqlite_o-default within 0.9965 0.9922 1.0008
evidence result speed buster-ld sqlite_o-one within 1.0004 0.9934 1.0078
evidence result speed buster-ld sqlite_g-default within 1.0028 0.9982 1.0075
evidence result speed buster-ld sqlite_g-one within 1.0005 0.9975 1.0034
evidence result speed buster-ld raddbg-default within 1.0013 0.9949 1.0078
evidence result speed buster-ld raddbg-one within 1.0006 0.9991 1.0026
evidence result speed buster-ld synth_o-default undecided 1.0063 1.0023 1.0104
evidence result speed buster-ld synth_o-one within 1.0016 0.9997 1.0039
evidence result speed buster-ld synth_g-default within 1.0017 0.9960 1.0071
evidence result speed buster-ld synth_g-one within 1.0002 0.9987 1.0015
evidence result speed buster-ld buster_self-default within 0.9970 0.9890 1.0053
evidence result speed buster-ld buster_self-one within 0.9996 0.9971 1.0014
evidence result speed buster-ld synthcpp_o-default within 1.0008 0.9967 1.0049
evidence result speed buster-ld synthcpp_o-one within 1.0000 0.9992 1.0008
evidence result speed buster-ld synthcpp_g-default within 0.9992 0.9954 1.0027
evidence result speed buster-ld synthcpp_g-one within 1.0006 0.9948 1.0060
evidence result speed buster-ld text-synth_o within 0.9987 0.9896 1.0079
evidence result speed buster-ld text-buster_self within 0.9995 0.9904 1.0087
evidence result speed buster-ld text-synthcpp_g within 1.0012 0.9953 1.0086
evidence result speed buster-ld fde-synth_o within 0.9982 0.9913 1.0054
evidence result speed buster-ld fde-buster_self within 0.9992 0.9908 1.0078
evidence result speed buster-ld letter-synth_o within 1.0018 0.9967 1.0072
evidence result speed buster-ld letter-buster_self within 0.9982 0.9882 1.0086
evidence result speed buster-ld letter-synthcpp_g within 1.0043 1.0002 1.0087
evidence result speed buster-ld shared-synth_o within 0.9966 0.9900 1.0035
evidence result speed buster-ld shared-buster_self within 1.0014 0.9973 1.0054
evidence result speed buster-ld shared-synthcpp_g within 1.0001 0.9942 1.0047
evidence result speed buster-ld constant-buster_self within 0.9988 0.9956 1.0035
evidence result speed buster-ld grown-synth_o within 1.0016 0.9981 1.0060
evidence result speed buster-ld grown-buster_self within 0.9994 0.9960 1.0026
evidence result speed buster-ld grown-synthcpp_g within 1.0027 0.9988 1.0066
evidence input links 3961b433fb9872aa

Compared: base `e0c6b1fbe1df9c3a02f333fe59e630254b242e7d` with the tree `aa5767b78a06734e8e2d69fb2d509e4e4861b88b`, head `0d13556c66c995dd1b0b48098e57605a9e6825e5` with the tree `9b060cdcf6d3f4e34f789fa76ac535c16da4f13c`. The manifest `e70e20c39c46e192` has the hashes of what was compared.
evidence base e0c6b1fbe1df9c3a02f333fe59e630254b242e7d aa5767b78a06734e8e2d69fb2d509e4e4861b88b
evidence head 0d13556c66c995dd1b0b48098e57605a9e6825e5 9b060cdcf6d3f4e34f789fa76ac535c16da4f13c
evidence program base buster-ld+0 3fd3a9b6b7cfac96
evidence program base buster-ld+1 4dd382d251db8b99
evidence program base buster-ld+2 e28c30990b85e93f
evidence program base buster-ld+3 4685d9fa47d0bd98
evidence program head buster-ld+0 1a4bfe855841855d
evidence program head buster-ld+1 fc567f9b9722fb24
evidence program head buster-ld+2 7b60f747cc8a0e71
evidence program head buster-ld+3 6a9d2440f32f6760
evidence end
