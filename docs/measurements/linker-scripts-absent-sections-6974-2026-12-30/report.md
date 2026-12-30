`buster-ld`, head `aa61b7ff5` over its base `ef7f31cd4` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `3b480d070728300e`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together. A row's limit is 1%, and 2% for each of the 18 noisy ones, whose mean has 1%.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.637 | 0.633 | 0.995 [0.986, 1.004] | 1.001 [0.988, 1.015] | 1.001 [0.993, 1.009] | 0.997 1.004 0.994 0.990 0.989 | 2200 | 1% | the same |
| hello, static | 2.007 | 2.006 | 0.999 [0.991, 1.006] | 0.996 [0.988, 1.005] | 0.997 [0.990, 1.006] | 1.003 0.995 0.992 1.003 1.000 | 744 | 1% | the same |
| SQLite `-O2` | 1.627 | 1.625 | 0.998 [0.990, 1.006] | 0.998 [0.985, 1.004] | 0.997 [0.988, 1.007] | 0.998 1.002 0.991 1.005 0.994 | 916 | 1% | the same |
| SQLite `-O2 -g` | 1.585 | 1.584 | 1.000 [0.996, 1.002] | 1.000 [0.995, 1.003] | 1.000 [0.995, 1.003] | 0.999 1.001 0.998 0.999 1.002 | 929 | 2% | the same |
| RAD Debugger `-O0 -g` | 2.370 | 2.361 | 0.997 [0.987, 1.006] | 1.001 [0.990, 1.010] | 1.005 [0.998, 1.011] | 0.996 0.986 0.996 1.003 1.001 | 610 | 1% | the same |
| 512 C objects `-O2` | 17.583 | 17.768 | 1.008 [0.997, 1.020] | 0.994 [0.973, 1.017] | 0.996 [0.979, 1.014] | 1.019 0.998 0.995 1.001 1.032 1.006 1.004 1.029 1.001 1.017 0.993 | 169 | 2% | the same |
| 512 C objects `-O2 -g` | 26.788 | 26.853 | 1.003 [0.990, 1.016] | 1.015 [1.000, 1.030] | 0.999 [0.981, 1.018] | 0.990 1.017 0.992 1.015 1.018 1.008 1.000 0.985 | 80 | 2% | the same |
| buster's 45 objects, static `-g` | 26.496 | 26.546 | 1.002 [0.986, 1.012] | 0.991 [0.972, 1.010] | 0.990 [0.972, 1.015] | 1.005 0.976 1.007 1.012 0.997 1.009 0.989 0.996 | 79 | 2% | the same |
| 128 C++ objects `-O2` | 10.612 | 10.493 | 0.989 [0.973, 1.006] | 0.995 [0.968, 1.023] | 1.014 [0.988, 1.050] | 0.987 1.000 0.992 0.987 0.982 | 128 | 2% | the same |
| 128 C++ objects `-O2 -g` | 54.055 | 54.266 | 1.004 [0.985, 1.018] | 1.003 [0.977, 1.033] | 0.995 [0.977, 1.018] | 1.018 0.989 0.998 0.996 1.009 | 20 | 2% | the same |
| Geometric mean | | | 1.000 | 0.999 | 0.999 | | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.393 | 0.392 | 0.997 [0.995, 0.999] | 0.999 [0.997, 1.002] | 1.000 [0.997, 1.001] | 0.997 0.999 0.997 0.996 0.997 | 3122 | 1% | the same |
| hello, static | 1.392 | 1.390 | 0.998 [0.997, 1.001] | 0.999 [0.997, 1.001] | 1.000 [0.998, 1.002] | 1.001 0.998 0.999 0.999 0.997 | 621 | 1% | the same |
| SQLite `-O2` | 0.997 | 0.995 | 0.997 [0.996, 0.999] | 1.001 [0.999, 1.003] | 0.999 [0.998, 1.001] | 0.997 0.997 0.997 0.997 0.997 | 1371 | 1% | the same |
| SQLite `-O2 -g` | 1.685 | 1.682 | 0.998 [0.996, 1.001] | 1.001 [0.999, 1.003] | 1.001 [0.999, 1.003] | 0.997 0.997 1.000 0.997 1.000 | 580 | 1% | the same |
| RAD Debugger `-O0 -g` | 2.781 | 2.778 | 0.999 [0.998, 1.000] | 1.000 [0.998, 1.001] | 1.001 [0.999, 1.002] | 0.999 0.998 0.999 0.999 0.999 | 322 | 1% | the same |
| 512 C objects `-O2` | 45.852 | 45.803 | 0.999 [0.996, 1.003] | 1.000 [0.996, 1.005] | 1.000 [0.997, 1.004] | 0.996 1.002 1.000 0.999 0.998 | 25 | 1% | the same |
| 512 C objects `-O2 -g` | 70.098 | 70.011 | 1.000 [0.995, 1.005] | 1.001 [0.996, 1.007] | 0.996 [0.990, 1.008] | 0.995 1.000 1.005 0.999 0.999 | 20 | 1% | the same |
| buster's 45 objects, static `-g` | 56.446 | 56.572 | 1.002 [0.993, 1.009] | 1.005 [0.999, 1.012] | 1.000 [0.992, 1.010] | 1.005 1.003 1.006 0.999 0.993 | 20 | 1% | the same |
| 128 C++ objects `-O2` | 28.528 | 28.501 | 0.999 [0.998, 1.000] | 1.000 [0.998, 1.001] | 1.001 [0.999, 1.002] | 1.000 0.999 0.999 0.999 0.998 | 45 | 1% | the same |
| 128 C++ objects `-O2 -g` | 147.190 | 146.866 | 0.998 [0.991, 1.004] | 1.002 [0.991, 1.009] | 1.001 [0.996, 1.006] | 0.997 0.996 1.002 0.992 0.996 | 20 | 1% | the same |
| Geometric mean | | | 0.999 | 1.001 | 1.000 | | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| a function's byte | synth_o | 0.175 | 0.174 | 0.995 [0.986, 1.007] | 0.995 [0.973, 1.019] | 1.001 [0.987, 1.015] | 0.999 0.996 1.005 0.985 0.996 | 100 | 2% | patched |
| a function's byte | buster_self | 0.127 | 0.127 | 0.997 [0.978, 1.019] | 0.987 [0.971, 1.005] | 1.003 [0.988, 1.026] | 1.004 1.018 0.988 0.998 0.984 | 60 | 2% | patched |
| a function's byte | synthcpp_g | 0.341 | 0.341 | 0.996 [0.984, 1.016] | 0.991 [0.976, 1.015] | 1.005 [0.989, 1.020] | 1.022 1.020 1.026 0.979 0.996 0.989 1.014 0.978 0.996 0.989 1.003 | 88 | 2% | patched |
| an unwind record | synth_o | 0.289 | 0.289 | 0.998 [0.986, 1.013] | 1.007 [0.989, 1.025] | 0.999 [0.981, 1.020] | 0.995 0.987 1.000 1.011 1.002 | 100 | 2% | patched |
| an unwind record | buster_self | 0.153 | 0.150 | 0.988 [0.973, 1.005] | 0.997 [0.959, 1.038] | 0.996 [0.979, 1.013] | 0.988 0.981 1.004 0.978 0.995 | 60 | 2% | patched |
| a letter of a string of its own | synth_o | 0.279 | 0.278 | 0.998 [0.982, 1.012] | 0.990 [0.956, 1.022] | 1.016 [0.996, 1.033] | 1.002 0.985 0.988 1.009 1.001 | 100 | 2% | patched |
| a letter of a string of its own | buster_self | 0.246 | 0.247 | 1.005 [0.995, 1.014] | 1.002 [0.990, 1.013] | 1.002 [0.991, 1.014] | 1.026 1.006 1.017 1.010 0.986 0.997 1.016 0.996 0.992 0.998 1.006 | 132 | 2% | patched |
| a letter of a string of its own | synthcpp_g | 0.334 | 0.333 | 1.000 [0.987, 1.014] | 0.989 [0.962, 1.010] | 0.995 [0.975, 1.015] | 1.003 1.012 1.015 1.006 0.996 0.989 1.007 0.978 | 64 | 2% | patched |
| a letter of a string that another object has | synth_o | 21.107 | 21.062 | 0.995 [0.978, 1.013] | 1.003 [0.983, 1.023] | 0.992 [0.972, 1.012] | 0.995 1.007 1.005 0.978 0.991 | 40 | 2% | linked in full |
| a letter of a string that another object has | buster_self | 28.878 | 28.954 | 1.001 [0.991, 1.010] | 1.003 [0.985, 1.020] | 1.000 [0.992, 1.013] | 1.000 1.001 0.992 1.010 0.998 | 40 | 1% | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.577 | 52.582 | 1.000 [0.995, 1.006] | 1.000 [0.992, 1.008] | 1.001 [0.987, 1.014] | 0.998 1.003 0.996 0.995 1.002 1.003 0.999 1.005 | 32 | 2% | linked in full |
| a byte of a constant | buster_self | 28.894 | 28.887 | 0.999 [0.993, 1.005] | 0.999 [0.985, 1.015] | 1.000 [0.986, 1.013] | 0.997 0.994 1.003 0.996 1.003 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synth_o | 21.743 | 21.690 | 0.998 [0.986, 1.017] | 0.993 [0.951, 1.034] | 0.992 [0.968, 1.015] | 1.008 0.994 1.003 0.995 0.995 | 40 | 2% | linked in full |
| a string that grows, `--incremental` | buster_self | 29.594 | 29.438 | 0.997 [0.988, 1.004] | 0.999 [0.989, 1.012] | 1.001 [0.993, 1.012] | 0.995 0.999 0.991 0.996 0.999 | 40 | 1% | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.530 | 53.531 | 1.002 [0.994, 1.009] | 1.004 [0.994, 1.014] | 0.998 [0.991, 1.006] | 1.003 1.002 1.001 1.004 0.998 1.001 0.999 1.002 | 32 | 2% | linked in full |

**Whole links:** all 20 rows are within their limits, 14 within 1% and 6 noisy ones within 2%.
**Relinks:** all 15 rows are within their limits, 3 within 1% and 12 noisy ones within 2%.
**Noisy rows together:** within 1%. The mean of all 18 ratios is 0.9989 [0.9957, 1.0035].
evidence result speed buster-ld hello_pie-default within 0.9949 0.9858 1.0040
evidence result speed buster-ld hello_pie-one within 0.9971 0.9954 0.9994
evidence result speed buster-ld hello_static-default within 0.9986 0.9911 1.0062
evidence result speed buster-ld hello_static-one within 0.9984 0.9966 1.0009
evidence result speed buster-ld sqlite_o-default within 0.9980 0.9897 1.0063
evidence result speed buster-ld sqlite_o-one within 0.9972 0.9956 0.9986
evidence result speed buster-ld sqlite_g-default within 0.9997 0.9961 1.0023
evidence result speed buster-ld sqlite_g-one within 0.9983 0.9958 1.0005
evidence result speed buster-ld raddbg-default within 0.9974 0.9865 1.0056
evidence result speed buster-ld raddbg-one within 0.9988 0.9978 0.9998
evidence result speed buster-ld synth_o-default within 1.0084 0.9973 1.0196
evidence result speed buster-ld synth_o-one within 0.9991 0.9957 1.0027
evidence result speed buster-ld synth_g-default within 1.0030 0.9902 1.0163
evidence result speed buster-ld synth_g-one within 0.9999 0.9946 1.0053
evidence result speed buster-ld buster_self-default within 1.0016 0.9863 1.0124
evidence result speed buster-ld buster_self-one within 1.0015 0.9933 1.0091
evidence result speed buster-ld synthcpp_o-default within 0.9892 0.9726 1.0061
evidence result speed buster-ld synthcpp_o-one within 0.9991 0.9980 1.0003
evidence result speed buster-ld synthcpp_g-default within 1.0044 0.9849 1.0183
evidence result speed buster-ld synthcpp_g-one within 0.9981 0.9912 1.0037
evidence result speed buster-ld text-synth_o within 0.9955 0.9859 1.0073
evidence result speed buster-ld text-buster_self within 0.9968 0.9783 1.0188
evidence result speed buster-ld text-synthcpp_g within 0.9964 0.9839 1.0157
evidence result speed buster-ld fde-synth_o within 0.9984 0.9858 1.0126
evidence result speed buster-ld fde-buster_self within 0.9885 0.9733 1.0054
evidence result speed buster-ld letter-synth_o within 0.9979 0.9819 1.0122
evidence result speed buster-ld letter-buster_self within 1.0048 0.9950 1.0142
evidence result speed buster-ld letter-synthcpp_g within 1.0001 0.9867 1.0137
evidence result speed buster-ld shared-synth_o within 0.9951 0.9782 1.0128
evidence result speed buster-ld shared-buster_self within 1.0006 0.9907 1.0097
evidence result speed buster-ld shared-synthcpp_g within 1.0005 0.9953 1.0055
evidence result speed buster-ld constant-buster_self within 0.9986 0.9928 1.0052
evidence result speed buster-ld grown-synth_o within 0.9980 0.9863 1.0166
evidence result speed buster-ld grown-buster_self within 0.9965 0.9878 1.0045
evidence result speed buster-ld grown-synthcpp_g within 1.0017 0.9945 1.0090
evidence input links 3961b433fb9872aa
evidence result speed buster-ld together within 0.9989 0.9957 1.0035

Compared: base `ef7f31cd4abc5ad3e8ae19958656be59cc1cea79` with the tree `937d3ee0c56e1b19f3991d6299384ed618b77fa5`, head `aa61b7ff57f851fce39285ef018b8b16f14315e1` with the tree `03ea2ffa6db5495e63acd3284112d0af45f7d054`. The manifest `3b480d070728300e` has the hashes of what was compared.
evidence base ef7f31cd4abc5ad3e8ae19958656be59cc1cea79 937d3ee0c56e1b19f3991d6299384ed618b77fa5
evidence head aa61b7ff57f851fce39285ef018b8b16f14315e1 03ea2ffa6db5495e63acd3284112d0af45f7d054
evidence program base buster-ld+0 e5da73cb50b2f14b
evidence program base buster-ld+1 03f6ea70ecf37a20
evidence program base buster-ld+2 c4f8461d2a5cf71a
evidence program base buster-ld+3 e593fcf0cb52672e
evidence program head buster-ld+0 303d0fd8a4762d02
evidence program head buster-ld+1 567f5819b4068337
evidence program head buster-ld+2 dba629c7f2ef6e43
evidence program head buster-ld+3 b3247951ba8d0d24
evidence end
