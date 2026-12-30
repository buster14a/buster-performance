`buster-ld`, head `670c94a2e` over its base `5314f69e8` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `bd79a608a4a27df0`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together. A row's limit is 1%, and 2% for each of the 18 noisy ones, whose mean has 1%.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.617 | 0.616 | 0.999 [0.994, 1.004] | 0.997 [0.982, 1.012] | 0.996 [0.988, 1.005] | 1.003 0.997 0.998 1.000 0.997 | 2287 | 1% | the same |
| hello, static | 2.001 | 1.998 | 0.999 [0.993, 1.005] | 0.998 [0.990, 1.007] | 0.998 [0.993, 1.004] | 0.992 1.000 1.000 1.001 1.001 | 750 | 1% | the same |
| SQLite `-O2` | 1.608 | 1.608 | 1.000 [0.993, 1.008] | 1.003 [0.997, 1.010] | 1.000 [0.995, 1.009] | 1.002 0.998 0.997 0.997 1.008 | 928 | 1% | the same |
| SQLite `-O2 -g` | 1.588 | 1.588 | 1.000 [0.996, 1.004] | 1.004 [1.000, 1.007] | 1.001 [0.996, 1.006] | 1.000 1.003 1.001 1.001 0.996 | 930 | 2% | the same |
| RAD Debugger `-O0 -g` | 2.358 | 2.349 | 0.999 [0.991, 1.007] | 1.000 [0.989, 1.011] | 0.999 [0.994, 1.006] | 0.997 1.001 0.992 1.006 1.001 | 620 | 1% | the same |
| 512 C objects `-O2` | 17.767 | 17.758 | 1.002 [0.988, 1.017] | 1.005 [0.981, 1.032] | 0.988 [0.967, 1.013] | 1.010 1.021 1.013 1.005 0.984 1.001 0.986 1.000 | 124 | 2% | the same |
| 512 C objects `-O2 -g` | 26.887 | 26.873 | 1.000 [0.989, 1.012] | 1.005 [0.989, 1.022] | 1.007 [0.983, 1.024] | 1.017 0.992 1.002 1.004 1.014 0.994 1.000 0.987 | 80 | 2% | the same |
| buster's 45 objects, static `-g` | 26.569 | 26.452 | 0.996 [0.964, 1.019] | 1.002 [0.911, 1.065] | 0.987 [0.963, 1.043] | 0.962 0.996 1.004 1.008 0.991 | 49 | 2% | the same |
| 128 C++ objects `-O2` | 10.545 | 10.589 | 1.002 [0.983, 1.019] | 1.000 [0.973, 1.042] | 0.995 [0.966, 1.031] | 0.982 1.000 1.002 1.011 1.010 | 129 | 2% | the same |
| 128 C++ objects `-O2 -g` | 54.153 | 54.443 | 1.006 [0.997, 1.013] | 0.999 [0.983, 1.008] | 1.007 [0.996, 1.018] | 1.011 1.018 1.009 0.993 0.999 1.007 0.998 1.004 | 32 | 2% | the same |
| Geometric mean | | | 1.001 | 1.001 | 0.998 | | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.386 | 0.386 | 0.998 [0.996, 1.001] | 1.001 [0.999, 1.003] | 0.999 [0.997, 1.002] | 0.997 0.998 0.999 1.002 0.998 | 3216 | 1% | the same |
| hello, static | 1.394 | 1.393 | 1.000 [0.998, 1.002] | 1.000 [0.999, 1.002] | 1.000 [0.998, 1.002] | 0.999 1.001 1.000 0.998 1.001 | 722 | 1% | the same |
| SQLite `-O2` | 0.990 | 0.990 | 1.000 [0.997, 1.003] | 1.000 [0.998, 1.002] | 1.000 [0.999, 1.002] | 0.998 1.002 1.002 0.999 0.999 | 1394 | 1% | the same |
| SQLite `-O2 -g` | 1.660 | 1.659 | 0.999 [0.998, 1.001] | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.001] | 0.999 1.000 0.999 0.998 0.999 | 740 | 1% | the same |
| RAD Debugger `-O0 -g` | 2.766 | 2.764 | 1.000 [0.998, 1.001] | 1.000 [0.997, 1.001] | 1.000 [0.998, 1.002] | 1.001 0.999 1.000 0.999 1.000 | 447 | 1% | the same |
| 512 C objects `-O2` | 45.979 | 45.882 | 0.998 [0.994, 1.003] | 0.999 [0.995, 1.003] | 1.001 [0.996, 1.006] | 1.002 0.998 1.000 0.997 0.994 | 25 | 1% | the same |
| 512 C objects `-O2 -g` | 70.442 | 70.440 | 0.998 [0.993, 1.004] | 0.999 [0.988, 1.017] | 1.002 [0.997, 1.010] | 0.996 0.993 1.000 0.998 1.000 | 20 | 1% | the same |
| buster's 45 objects, static `-g` | 56.946 | 56.861 | 0.999 [0.991, 1.008] | 0.996 [0.977, 1.008] | 1.002 [0.996, 1.008] | 0.998 0.994 1.008 0.995 1.003 | 20 | 1% | the same |
| 128 C++ objects `-O2` | 28.579 | 28.576 | 0.999 [0.998, 1.002] | 1.000 [0.996, 1.003] | 1.001 [0.997, 1.004] | 1.000 0.999 1.003 0.998 0.999 | 45 | 1% | the same |
| 128 C++ objects `-O2 -g` | 148.433 | 148.133 | 0.996 [0.984, 1.007] | 0.996 [0.985, 1.007] | 0.998 [0.991, 1.002] | 0.998 1.002 0.997 0.999 0.982 | 20 | 1% | the same |
| Geometric mean | | | 0.999 | 0.999 | 1.000 | | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| a function's byte | synth_o | 0.176 | 0.174 | 0.988 [0.963, 1.015] | 0.998 [0.979, 1.018] | 1.000 [0.985, 1.014] | 0.997 1.011 0.973 0.969 0.993 | 100 | 2% | patched |
| a function's byte | buster_self | 0.129 | 0.128 | 1.002 [0.983, 1.018] | 1.008 [0.978, 1.035] | 1.000 [0.974, 1.023] | 0.995 1.002 0.996 1.003 1.015 | 60 | 2% | patched |
| a function's byte | synthcpp_g | 0.342 | 0.342 | 0.999 [0.981, 1.018] | 0.992 [0.972, 1.017] | 1.001 [0.978, 1.024] | 1.003 0.978 1.002 1.028 0.993 1.002 0.981 1.015 | 64 | 2% | patched |
| an unwind record | synth_o | 0.290 | 0.290 | 0.998 [0.987, 1.009] | 0.998 [0.984, 1.014] | 1.001 [0.986, 1.017] | 0.992 1.008 1.001 0.997 0.991 | 100 | 2% | patched |
| an unwind record | buster_self | 0.152 | 0.152 | 1.001 [0.990, 1.013] | 1.003 [0.991, 1.015] | 1.006 [0.993, 1.024] | 1.023 0.994 0.989 1.002 1.010 1.005 0.996 0.993 | 96 | 2% | patched |
| a letter of a string of its own | synth_o | 0.281 | 0.280 | 0.998 [0.984, 1.011] | 1.004 [0.986, 1.021] | 1.001 [0.980, 1.029] | 1.011 0.989 0.999 0.999 0.990 | 100 | 2% | patched |
| a letter of a string of its own | buster_self | 0.248 | 0.247 | 0.999 [0.977, 1.020] | 1.000 [0.971, 1.021] | 0.997 [0.978, 1.015] | 1.000 1.000 1.001 1.016 0.976 | 60 | 2% | patched |
| a letter of a string of its own | synthcpp_g | 0.331 | 0.329 | 0.993 [0.974, 1.013] | 1.003 [0.964, 1.037] | 1.003 [0.970, 1.030] | 1.003 0.993 0.994 0.989 0.989 | 40 | 2% | patched |
| a letter of a string that another object has | synth_o | 21.253 | 21.288 | 1.001 [0.985, 1.017] | 0.994 [0.969, 1.015] | 0.989 [0.972, 1.006] | 1.009 1.015 0.997 0.995 0.994 | 40 | 2% | linked in full |
| a letter of a string that another object has | buster_self | 29.039 | 29.116 | 1.003 [0.998, 1.009] | 1.001 [0.993, 1.006] | 0.998 [0.992, 1.005] | 1.001 1.006 1.004 0.997 1.009 1.004 0.996 1.003 | 64 | 1% | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.721 | 52.721 | 1.000 [0.992, 1.008] | 1.000 [0.990, 1.009] | 1.002 [0.992, 1.012] | 1.002 0.998 0.999 1.000 1.008 0.994 1.002 1.002 | 32 | 2% | linked in full |
| a byte of a constant | buster_self | 28.870 | 28.878 | 1.000 [0.995, 1.006] | 1.002 [0.992, 1.013] | 1.002 [0.986, 1.013] | 0.996 1.005 1.000 0.997 1.002 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synth_o | 21.705 | 21.680 | 0.998 [0.986, 1.013] | 1.010 [0.981, 1.035] | 1.007 [0.972, 1.035] | 0.997 1.003 0.994 0.997 0.999 | 40 | 2% | linked in full |
| a string that grows, `--incremental` | buster_self | 29.760 | 29.779 | 1.001 [0.996, 1.007] | 0.999 [0.991, 1.007] | 1.000 [0.991, 1.010] | 1.004 1.003 1.003 0.995 1.001 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.635 | 53.659 | 1.001 [0.996, 1.005] | 0.998 [0.986, 1.009] | 1.002 [0.992, 1.011] | 0.997 0.999 1.000 1.002 1.005 0.997 1.001 1.007 | 32 | 2% | linked in full |

**Whole links:** all 20 rows are within their limits, 14 within 1% and 6 noisy ones within 2%.
**Relinks:** all 15 rows are within their limits, 3 within 1% and 12 noisy ones within 2%.
**Noisy rows together:** within 1%. The mean of all 18 ratios is 0.9991 [0.9952, 1.0028].
evidence result speed buster-ld hello_pie-default within 0.9992 0.9945 1.0040
evidence result speed buster-ld hello_pie-one within 0.9985 0.9958 1.0014
evidence result speed buster-ld hello_static-default within 0.9990 0.9928 1.0046
evidence result speed buster-ld hello_static-one within 0.9998 0.9976 1.0018
evidence result speed buster-ld sqlite_o-default within 1.0002 0.9930 1.0079
evidence result speed buster-ld sqlite_o-one within 1.0000 0.9970 1.0031
evidence result speed buster-ld sqlite_g-default within 1.0005 0.9960 1.0044
evidence result speed buster-ld sqlite_g-one within 0.9991 0.9980 1.0005
evidence result speed buster-ld raddbg-default within 0.9994 0.9915 1.0070
evidence result speed buster-ld raddbg-one within 0.9996 0.9983 1.0008
evidence result speed buster-ld synth_o-default within 1.0023 0.9878 1.0170
evidence result speed buster-ld synth_o-one within 0.9981 0.9937 1.0025
evidence result speed buster-ld synth_g-default within 1.0001 0.9892 1.0117
evidence result speed buster-ld synth_g-one within 0.9982 0.9925 1.0040
evidence result speed buster-ld buster_self-default within 0.9964 0.9643 1.0190
evidence result speed buster-ld buster_self-one within 0.9993 0.9908 1.0080
evidence result speed buster-ld synthcpp_o-default within 1.0024 0.9832 1.0189
evidence result speed buster-ld synthcpp_o-one within 0.9994 0.9975 1.0024
evidence result speed buster-ld synthcpp_g-default within 1.0056 0.9968 1.0132
evidence result speed buster-ld synthcpp_g-one within 0.9965 0.9839 1.0071
evidence result speed buster-ld text-synth_o within 0.9880 0.9633 1.0151
evidence result speed buster-ld text-buster_self within 1.0016 0.9829 1.0184
evidence result speed buster-ld text-synthcpp_g within 0.9990 0.9805 1.0181
evidence result speed buster-ld fde-synth_o within 0.9975 0.9868 1.0088
evidence result speed buster-ld fde-buster_self within 1.0006 0.9905 1.0129
evidence result speed buster-ld letter-synth_o within 0.9980 0.9844 1.0105
evidence result speed buster-ld letter-buster_self within 0.9993 0.9772 1.0200
evidence result speed buster-ld letter-synthcpp_g within 0.9934 0.9743 1.0129
evidence result speed buster-ld shared-synth_o within 1.0011 0.9852 1.0170
evidence result speed buster-ld shared-buster_self within 1.0026 0.9983 1.0089
evidence result speed buster-ld shared-synthcpp_g within 0.9997 0.9918 1.0078
evidence result speed buster-ld constant-buster_self within 1.0002 0.9946 1.0057
evidence result speed buster-ld grown-synth_o within 0.9983 0.9861 1.0129
evidence result speed buster-ld grown-buster_self within 1.0009 0.9959 1.0068
evidence result speed buster-ld grown-synthcpp_g within 1.0009 0.9965 1.0049
evidence input links 4913f586e57baa81
evidence result speed buster-ld together within 0.9991 0.9952 1.0028

Compared: base `5314f69e880d337dabe4587f6babb21209ba233b` with the tree `09534e187b9b82911f5ff715c6343cde2e5516bc`, head `670c94a2eb50d66e3240ee147c45612eda0155c7` with the tree `9438394ec33068ab8e6a0f105cc20c4203d203e2`. The manifest `bd79a608a4a27df0` has the hashes of what was compared.
evidence base 5314f69e880d337dabe4587f6babb21209ba233b 09534e187b9b82911f5ff715c6343cde2e5516bc
evidence head 670c94a2eb50d66e3240ee147c45612eda0155c7 9438394ec33068ab8e6a0f105cc20c4203d203e2
evidence program base buster-ld+0 bae54e521d063962
evidence program base buster-ld+1 4fe6af2d213468d3
evidence program base buster-ld+2 754e0460972218f3
evidence program base buster-ld+3 d763dd1f87ee507a
evidence program head buster-ld+0 d5bc829ff2d90a12
evidence program head buster-ld+1 11e809f00e5806d9
evidence program head buster-ld+2 016437ec6b2e7d42
evidence program head buster-ld+3 cedebdd3cb81902c
evidence end
