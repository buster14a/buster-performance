`buster-ld`, head `76da16cf5` over its base `d7d6075c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `adec1480f66535b1`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.610 | 0.612 | 1.004 [0.999, 1.009] | 1.000 [0.993, 1.007] | 0.998 [0.991, 1.004] | 1.005 1.008 0.996 1.010 1.003 1.007 1.002 1.000 | 3651 | the same |
| hello, static | 1.983 | 1.984 | 1.001 [0.997, 1.004] | 0.999 [0.990, 1.009] | 0.999 [0.994, 1.005] | 0.998 1.002 1.002 1.003 0.998 | 755 | the same |
| SQLite `-O2` | 1.608 | 1.610 | 1.001 [0.997, 1.005] | 0.997 [0.985, 1.008] | 1.003 [0.994, 1.011] | 0.999 1.000 0.998 1.004 1.004 | 924 | the same |
| SQLite `-O2 -g` | 1.585 | 1.585 | 1.000 [0.997, 1.002] | 1.001 [0.998, 1.003] | 1.000 [0.998, 1.002] | 0.998 0.999 0.999 1.002 1.000 | 2789 | the same |
| RAD Debugger `-O0 -g` | 2.350 | 2.356 | 1.002 [0.999, 1.007] | 1.001 [0.995, 1.006] | 0.999 [0.994, 1.004] | 1.003 1.001 1.005 1.008 1.006 0.999 0.997 1.000 | 994 | the same |
| 512 C objects `-O2` | 17.783 | 17.734 | 0.998 [0.989, 1.006] | 1.003 [0.988, 1.017] | 0.994 [0.981, 1.009] | 1.002 0.986 0.988 1.012 0.995 0.999 0.995 1.004 | 392 | the same |
| 512 C objects `-O2 -g` | 27.230 | 27.160 | 0.998 [0.991, 1.006] | 1.007 [0.993, 1.017] | 0.999 [0.990, 1.009] | 0.987 1.004 0.994 1.004 1.005 1.005 0.989 0.999 | 257 | the same |
| buster's 45 objects, static `-g` | 26.431 | 26.340 | 0.997 [0.990, 1.005] | 1.002 [0.990, 1.014] | 1.009 [0.997, 1.021] | 1.000 0.995 0.997 0.993 1.002 | 163 | the same |
| 128 C++ objects `-O2` | 10.971 | 10.957 | 0.998 [0.986, 1.009] | 1.001 [0.986, 1.019] | 0.995 [0.982, 1.007] | 1.017 0.990 0.980 1.007 1.002 0.992 0.990 1.002 | 619 | the same |
| 128 C++ objects `-O2 -g` | 54.694 | 54.573 | 0.997 [0.989, 1.005] | 0.995 [0.983, 1.006] | 0.994 [0.985, 1.006] | 1.004 0.995 0.993 0.992 1.001 | 75 | the same |
| Geometric mean | | | 1.000 | 1.001 | 0.999 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.374 | 0.374 | 1.001 [0.999, 1.003] | 1.001 [0.998, 1.004] | 1.001 [0.997, 1.006] | 0.999 1.002 0.999 1.001 1.003 | 3253 | the same |
| hello, static | 1.319 | 1.320 | 1.000 [0.999, 1.001] | 0.999 [0.998, 1.002] | 0.999 [0.997, 1.002] | 1.000 1.000 1.000 0.999 1.000 | 640 | the same |
| SQLite `-O2` | 0.984 | 0.984 | 1.000 [0.999, 1.002] | 1.000 [0.997, 1.003] | 1.002 [0.998, 1.005] | 1.000 0.999 1.000 1.000 1.000 | 1391 | the same |
| SQLite `-O2 -g` | 1.617 | 1.616 | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.002] | 0.999 [0.998, 1.002] | 0.998 1.001 1.001 0.999 1.000 | 711 | the same |
| RAD Debugger `-O0 -g` | 2.793 | 2.794 | 1.000 [0.998, 1.002] | 1.000 [0.999, 1.001] | 0.999 [0.997, 1.001] | 1.001 1.000 0.997 1.001 1.001 | 383 | the same |
| 512 C objects `-O2` | 45.840 | 45.920 | 1.002 [0.996, 1.006] | 0.999 [0.994, 1.003] | 1.002 [0.998, 1.005] | 1.003 1.003 0.996 1.003 1.000 | 25 | the same |
| 512 C objects `-O2 -g` | 71.373 | 71.429 | 1.000 [0.996, 1.009] | 0.998 [0.992, 1.007] | 0.999 [0.992, 1.003] | 0.997 0.997 1.012 1.001 0.994 1.020 1.004 0.998 1.004 0.998 1.001 | 44 | the same |
| buster's 45 objects, static `-g` | 58.527 | 58.648 | 1.001 [0.995, 1.006] | 0.994 [0.986, 1.005] | 1.002 [0.991, 1.011] | 1.009 1.006 0.996 0.994 1.004 0.998 1.004 0.996 | 32 | the same |
| 128 C++ objects `-O2` | 29.100 | 29.124 | 1.000 [0.998, 1.002] | 1.000 [0.997, 1.004] | 0.999 [0.996, 1.002] | 1.001 0.999 1.000 1.002 1.000 | 40 | the same |
| 128 C++ objects `-O2 -g` | 155.259 | 155.652 | 1.004 [0.999, 1.009] | 0.996 [0.985, 1.007] | 1.001 [0.992, 1.009] | 0.999 1.003 1.007 1.002 1.005 | 20 | the same |
| Geometric mean | | | 1.001 | 0.999 | 1.000 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.176 | 0.175 | 0.998 [0.987, 1.008] | 0.996 [0.975, 1.018] | 0.988 [0.972, 1.008] | 0.993 1.003 1.000 1.005 0.990 | 100 | patched |
| a function's byte | buster_self | 0.127 | 0.128 | 1.003 [0.998, 1.009] | 1.001 [0.994, 1.008] | 1.001 [0.993, 1.008] | 1.005 1.009 1.005 1.006 0.992 1.000 1.006 1.000 1.011 1.008 0.993 | 396 | patched |
| a function's byte | synthcpp_g | 0.342 | 0.341 | 0.999 [0.989, 1.009] | 0.999 [0.984, 1.011] | 0.994 [0.979, 1.012] | 1.003 1.001 0.992 1.002 0.998 | 120 | patched |
| an unwind record | synth_o | 0.291 | 0.291 | 1.000 [0.993, 1.009] | 1.001 [0.991, 1.011] | 0.998 [0.988, 1.012] | 0.989 0.999 1.023 1.006 1.011 0.996 0.982 0.998 0.997 1.014 1.004 0.985 1.003 1.005 | 280 | patched |
| an unwind record | buster_self | 0.151 | 0.151 | 0.995 [0.989, 1.002] | 0.996 [0.976, 1.014] | 1.001 [0.988, 1.015] | 0.997 0.991 1.000 0.991 0.998 | 180 | patched |
| a letter of a string of its own | synth_o | 0.279 | 0.278 | 0.997 [0.987, 1.007] | 1.007 [0.992, 1.022] | 1.000 [0.981, 1.018] | 0.985 0.998 1.002 1.003 0.997 | 260 | patched |
| a letter of a string of its own | buster_self | 0.246 | 0.246 | 1.002 [0.996, 1.009] | 1.003 [0.994, 1.013] | 1.004 [0.995, 1.015] | 1.013 1.008 1.004 0.998 1.003 1.001 0.990 1.001 | 288 | patched |
| a letter of a string of its own | synthcpp_g | 0.335 | 0.335 | 0.999 [0.989, 1.008] | 1.003 [0.987, 1.017] | 1.000 [0.987, 1.013] | 0.998 0.998 0.999 0.999 0.999 | 120 | patched |
| a letter of a string that another object has | synth_o | 21.463 | 21.474 | 0.999 [0.991, 1.008] | 1.000 [0.992, 1.013] | 1.004 [0.990, 1.021] | 0.999 0.991 1.005 1.004 0.997 | 120 | linked in full |
| a letter of a string that another object has | buster_self | 29.028 | 28.988 | 0.999 [0.995, 1.007] | 1.003 [0.996, 1.010] | 1.002 [0.992, 1.012] | 1.000 1.000 1.002 0.999 0.995 | 40 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.738 | 52.659 | 0.998 [0.989, 1.006] | 0.996 [0.989, 1.005] | 1.000 [0.988, 1.012] | 1.004 1.000 1.000 0.992 0.993 1.003 0.998 0.996 | 32 | linked in full |
| a byte of a constant | buster_self | 29.086 | 29.095 | 1.001 [0.994, 1.007] | 1.001 [0.994, 1.010] | 1.004 [0.996, 1.014] | 1.000 1.006 0.995 1.002 1.001 | 40 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.808 | 21.695 | 0.994 [0.983, 1.006] | 0.995 [0.985, 1.009] | 1.000 [0.990, 1.010] | 0.990 0.995 1.005 0.984 0.997 | 120 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.890 | 29.951 | 1.002 [0.995, 1.009] | 0.995 [0.984, 1.008] | 1.001 [0.986, 1.016] | 0.996 1.006 1.006 0.999 1.005 | 40 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.911 | 53.965 | 1.001 [0.996, 1.006] | 0.997 [0.985, 1.009] | 0.996 [0.983, 1.010] | 0.999 1.000 1.005 1.002 1.003 0.997 1.005 0.993 | 32 | linked in full |

**Whole links:** within 1%, all 20 rows.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0039 0.9991 1.0088
evidence result speed buster-ld hello_pie-one within 1.0007 0.9985 1.0030
evidence result speed buster-ld hello_static-default within 1.0005 0.9971 1.0040
evidence result speed buster-ld hello_static-one within 0.9998 0.9987 1.0010
evidence result speed buster-ld sqlite_o-default within 1.0012 0.9969 1.0055
evidence result speed buster-ld sqlite_o-one within 0.9999 0.9985 1.0021
evidence result speed buster-ld sqlite_g-default within 0.9996 0.9972 1.0022
evidence result speed buster-ld sqlite_g-one within 0.9999 0.9978 1.0017
evidence result speed buster-ld raddbg-default within 1.0024 0.9985 1.0067
evidence result speed buster-ld raddbg-one within 1.0002 0.9979 1.0021
evidence result speed buster-ld synth_o-default within 0.9977 0.9891 1.0061
evidence result speed buster-ld synth_o-one within 1.0019 0.9963 1.0055
evidence result speed buster-ld synth_g-default within 0.9982 0.9910 1.0058
evidence result speed buster-ld synth_g-one within 1.0003 0.9965 1.0088
evidence result speed buster-ld buster_self-default within 0.9974 0.9896 1.0052
evidence result speed buster-ld buster_self-one within 1.0011 0.9953 1.0062
evidence result speed buster-ld synthcpp_o-default within 0.9978 0.9855 1.0095
evidence result speed buster-ld synthcpp_o-one within 1.0001 0.9982 1.0024
evidence result speed buster-ld synthcpp_g-default within 0.9968 0.9894 1.0051
evidence result speed buster-ld synthcpp_g-one within 1.0039 0.9986 1.0086
evidence result speed buster-ld text-synth_o within 0.9983 0.9873 1.0079
evidence result speed buster-ld text-buster_self within 1.0035 0.9979 1.0087
evidence result speed buster-ld text-synthcpp_g within 0.9993 0.9892 1.0094
evidence result speed buster-ld fde-synth_o within 1.0000 0.9935 1.0087
evidence result speed buster-ld fde-buster_self within 0.9950 0.9886 1.0016
evidence result speed buster-ld letter-synth_o within 0.9972 0.9865 1.0073
evidence result speed buster-ld letter-buster_self within 1.0023 0.9955 1.0095
evidence result speed buster-ld letter-synthcpp_g within 0.9986 0.9892 1.0081
evidence result speed buster-ld shared-synth_o within 0.9991 0.9910 1.0077
evidence result speed buster-ld shared-buster_self within 0.9991 0.9946 1.0074
evidence result speed buster-ld shared-synthcpp_g within 0.9979 0.9895 1.0064
evidence result speed buster-ld constant-buster_self within 1.0007 0.9940 1.0065
evidence result speed buster-ld grown-synth_o within 0.9945 0.9826 1.0060
evidence result speed buster-ld grown-buster_self within 1.0024 0.9951 1.0094
evidence result speed buster-ld grown-synthcpp_g within 1.0009 0.9956 1.0061
evidence input links 3961b433fb9872aa

Compared: base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e` with the tree `8a370a9455882a80863dc1199a60a2231ef14931`, head `76da16cf5dbcd7b201df547ad3d05d21c00ddce0` with the tree `9ecd105181f676f3683381170486466f56ceda17`. The manifest `adec1480f66535b1` has the hashes of what was compared.
evidence base d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e 8a370a9455882a80863dc1199a60a2231ef14931
evidence head 76da16cf5dbcd7b201df547ad3d05d21c00ddce0 9ecd105181f676f3683381170486466f56ceda17
evidence program base buster-ld+0 3fd3a9b6b7cfac96
evidence program base buster-ld+1 4dd382d251db8b99
evidence program base buster-ld+2 e28c30990b85e93f
evidence program base buster-ld+3 4685d9fa47d0bd98
evidence program head buster-ld+0 3fd3a9b6b7cfac96
evidence program head buster-ld+1 4dd382d251db8b99
evidence program head buster-ld+2 e28c30990b85e93f
evidence program head buster-ld+3 4685d9fa47d0bd98
evidence end
