`buster-ld`, head `98b7bbc9c` over its base `100934651` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `ff94e65412f11ec6`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.943 | 0.943 | 1.001 [0.997, 1.005] | 1.002 [0.997, 1.007] | 0.999 [0.995, 1.004] | 1.002 1.006 1.006 0.995 1.002 1.003 0.999 0.994 | 1961 | the same |
| hello, static | 2.058 | 2.054 | 0.998 [0.994, 1.003] | 0.999 [0.993, 1.005] | 1.001 [0.991, 1.010] | 0.999 0.995 0.997 1.000 | 802 | the same |
| SQLite `-O2` | 1.856 | 1.856 | 0.999 [0.996, 1.003] | 0.998 [0.992, 1.004] | 1.001 [0.995, 1.006] | 0.997 0.998 1.001 1.001 | 832 | the same |
| SQLite `-O2 -g` | 1.981 | 1.979 | 0.999 [0.996, 1.004] | 1.003 [0.998, 1.008] | 1.000 [0.996, 1.005] | 0.997 1.002 0.999 1.000 | 2444 | the same |
| RAD Debugger `-O0 -g` | 2.620 | 2.624 | 1.001 [0.995, 1.008] | 0.997 [0.991, 1.004] | 1.004 [0.998, 1.010] | 1.001 1.002 1.006 0.995 | 731 | the same |
| 512 C objects `-O2` | 17.962 | 18.001 | 1.003 [0.999, 1.006] | 1.003 [0.997, 1.008] | 1.000 [0.995, 1.005] | 1.007 1.009 1.001 0.998 1.003 0.998 1.000 1.006 | 1105 | the same |
| 512 C objects `-O2 -g` | 27.322 | 27.374 | 1.001 [0.996, 1.006] | 0.999 [0.994, 1.003] | 0.999 [0.993, 1.004] | 1.005 1.001 0.999 0.998 | 409 | the same |
| buster's 45 objects, static `-g` | 26.051 | 26.037 | 0.999 [0.994, 1.005] | 0.998 [0.989, 1.007] | 0.996 [0.991, 1.002] | 0.997 1.000 0.996 1.004 | 425 | the same |
| 128 C++ objects `-O2` | 10.402 | 10.427 | 1.002 [0.997, 1.006] | 0.995 [0.987, 1.003] | 1.000 [0.991, 1.008] | 1.002 1.003 0.999 1.004 | 774 | the same |
| 128 C++ objects `-O2 -g` | 54.098 | 54.045 | 0.999 [0.994, 1.005] | 0.998 [0.995, 1.001] | 0.998 [0.995, 1.001] | 0.996 0.997 1.003 1.002 | 232 | the same |
| Geometric mean | | | 1.000 | 0.999 | 1.000 | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| hello, PIE | 0.483 | 0.481 | 1.000 [0.993, 1.007] | 0.998 [0.991, 1.007] | 1.001 [0.989, 1.012] | 1.002 0.996 0.997 1.005 | 1072 | the same |
| hello, static | 1.583 | 1.580 | 0.998 [0.995, 1.002] | 1.000 [0.990, 1.008] | 1.000 [0.992, 1.009] | 0.999 0.999 1.000 0.996 | 867 | the same |
| SQLite `-O2` | 1.174 | 1.171 | 0.998 [0.993, 1.003] | 0.998 [0.986, 1.010] | 0.995 [0.980, 1.010] | 0.997 0.997 1.001 0.997 | 932 | the same |
| SQLite `-O2 -g` | 1.871 | 1.870 | 0.999 [0.995, 1.002] | 1.001 [0.995, 1.006] | 0.999 [0.989, 1.010] | 1.001 1.000 0.997 0.998 | 823 | the same |
| RAD Debugger `-O0 -g` | 2.978 | 2.975 | 1.000 [0.998, 1.001] | 1.002 [0.997, 1.006] | 1.000 [0.998, 1.003] | 1.000 1.000 1.000 1.000 | 694 | the same |
| 512 C objects `-O2` | 45.919 | 45.935 | 1.000 [0.998, 1.002] | 1.001 [0.999, 1.003] | 0.999 [0.994, 1.003] | 1.001 1.000 0.999 1.001 | 84 | the same |
| 512 C objects `-O2 -g` | 70.367 | 70.379 | 1.000 [0.999, 1.001] | 1.000 [0.998, 1.003] | 1.001 [1.000, 1.003] | 1.001 1.000 1.000 0.999 | 56 | the same |
| buster's 45 objects, static `-g` | 57.571 | 57.569 | 1.000 [0.999, 1.002] | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.001] | 1.000 1.000 1.002 1.000 | 68 | the same |
| 128 C++ objects `-O2` | 29.199 | 29.197 | 1.000 [0.999, 1.001] | 1.000 [0.998, 1.001] | 1.000 [0.999, 1.002] | 1.000 0.999 1.001 1.000 | 126 | the same |
| 128 C++ objects `-O2 -g` | 147.671 | 147.246 | 0.997 [0.992, 1.003] | 0.999 [0.996, 1.003] | 1.001 [0.996, 1.005] | 0.994 0.996 1.001 1.000 | 40 | the same |
| Geometric mean | | | 0.999 | 1.000 | 1.000 | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synth_o | 0.181 | 0.181 | 0.997 [0.986, 1.010] | 0.998 [0.978, 1.018] | 0.996 [0.984, 1.003] | 1.004 0.989 0.994 1.004 | 416 | patched |
| a function's byte | buster_self | 0.134 | 0.134 | 0.998 [0.989, 1.007] | 1.001 [0.993, 1.007] | 0.998 [0.989, 1.005] | 1.004 0.992 1.002 0.995 | 680 | patched |
| a function's byte | synthcpp_g | 0.338 | 0.336 | 0.995 [0.988, 1.002] | 1.000 [0.990, 1.011] | 1.001 [0.990, 1.012] | 0.994 0.989 0.998 0.998 | 396 | patched |
| an unwind record | synth_o | 0.297 | 0.298 | 1.002 [0.998, 1.006] | 1.004 [0.998, 1.012] | 0.999 [0.990, 1.008] | 1.008 0.997 0.995 1.005 1.004 1.004 1.000 1.003 | 832 | patched |
| an unwind record | buster_self | 0.157 | 0.157 | 0.997 [0.990, 1.003] | 0.999 [0.992, 1.007] | 0.998 [0.993, 1.007] | 0.999 0.999 0.999 0.991 | 680 | patched |
| a letter of a string of its own | synth_o | 0.293 | 0.292 | 0.995 [0.983, 1.006] | 0.998 [0.992, 1.004] | 1.006 [0.997, 1.015] | 0.985 0.995 1.003 0.996 | 1216 | patched |
| a letter of a string of its own | buster_self | 0.262 | 0.262 | 0.998 [0.989, 1.008] | 1.002 [0.984, 1.021] | 1.001 [0.993, 1.009] | 0.994 1.001 1.005 0.993 | 676 | patched |
| a letter of a string of its own | synthcpp_g | 0.335 | 0.334 | 0.997 [0.986, 1.008] | 1.000 [0.986, 1.013] | 1.000 [0.989, 1.012] | 0.998 0.993 0.989 1.006 | 400 | patched |
| a letter of a string that another object has | synth_o | 21.533 | 21.443 | 0.996 [0.991, 1.002] | 0.998 [0.990, 1.007] | 0.999 [0.986, 1.012] | 0.997 0.992 0.999 0.995 | 352 | linked in full |
| a letter of a string that another object has | buster_self | 29.188 | 29.199 | 1.001 [0.998, 1.004] | 0.999 [0.992, 1.008] | 0.999 [0.990, 1.008] | 1.002 1.003 0.999 0.999 | 80 | linked in full |
| a letter of a string that another object has | synthcpp_g | 52.720 | 52.634 | 1.000 [0.992, 1.005] | 0.999 [0.992, 1.005] | 0.999 [0.993, 1.005] | 0.996 0.994 1.002 1.002 | 48 | linked in full |
| a byte of a constant | buster_self | 29.133 | 29.107 | 1.000 [0.996, 1.004] | 1.000 [0.995, 1.005] | 0.997 [0.991, 1.002] | 0.998 1.004 0.998 1.000 | 80 | linked in full |
| a string that grows, `--incremental` | synth_o | 21.944 | 21.923 | 0.999 [0.993, 1.006] | 1.004 [0.991, 1.017] | 0.996 [0.985, 1.007] | 0.995 1.004 0.997 1.000 | 336 | linked in full |
| a string that grows, `--incremental` | buster_self | 29.870 | 29.807 | 0.999 [0.994, 1.004] | 0.996 [0.990, 1.002] | 1.000 [0.994, 1.006] | 0.999 0.999 1.004 0.996 | 80 | linked in full |
| a string that grows, `--incremental` | synthcpp_g | 53.453 | 53.371 | 1.001 [0.996, 1.005] | 1.000 [0.992, 1.008] | 1.002 [0.991, 1.013] | 0.999 1.001 1.004 0.997 | 48 | linked in full |

**Whole links:** within 1%, all 20 rows.
**Relinks:** within 1%, all 15 rows.
evidence result speed buster-ld hello_pie-default within 1.0009 0.9971 1.0048
evidence result speed buster-ld hello_pie-one within 1.0000 0.9933 1.0070
evidence result speed buster-ld hello_static-default within 0.9977 0.9938 1.0027
evidence result speed buster-ld hello_static-one within 0.9983 0.9949 1.0016
evidence result speed buster-ld sqlite_o-default within 0.9993 0.9956 1.0029
evidence result speed buster-ld sqlite_o-one within 0.9981 0.9932 1.0025
evidence result speed buster-ld sqlite_g-default within 0.9993 0.9960 1.0035
evidence result speed buster-ld sqlite_g-one within 0.9990 0.9953 1.0021
evidence result speed buster-ld raddbg-default within 1.0011 0.9945 1.0079
evidence result speed buster-ld raddbg-one within 0.9999 0.9983 1.0014
evidence result speed buster-ld synth_o-default within 1.0028 0.9992 1.0064
evidence result speed buster-ld synth_o-one within 1.0001 0.9984 1.0018
evidence result speed buster-ld synth_g-default within 1.0006 0.9956 1.0056
evidence result speed buster-ld synth_g-one within 1.0000 0.9989 1.0012
evidence result speed buster-ld buster_self-default within 0.9993 0.9937 1.0048
evidence result speed buster-ld buster_self-one within 1.0001 0.9990 1.0017
evidence result speed buster-ld synthcpp_o-default within 1.0018 0.9974 1.0062
evidence result speed buster-ld synthcpp_o-one within 1.0000 0.9989 1.0010
evidence result speed buster-ld synthcpp_g-default within 0.9993 0.9937 1.0053
evidence result speed buster-ld synthcpp_g-one within 0.9975 0.9923 1.0029
evidence result speed buster-ld text-synth_o within 0.9974 0.9857 1.0098
evidence result speed buster-ld text-buster_self within 0.9981 0.9889 1.0074
evidence result speed buster-ld text-synthcpp_g within 0.9949 0.9884 1.0020
evidence result speed buster-ld fde-synth_o within 1.0020 0.9980 1.0060
evidence result speed buster-ld fde-buster_self within 0.9968 0.9905 1.0033
evidence result speed buster-ld letter-synth_o within 0.9949 0.9833 1.0065
evidence result speed buster-ld letter-buster_self within 0.9985 0.9891 1.0076
evidence result speed buster-ld letter-synthcpp_g within 0.9971 0.9855 1.0076
evidence result speed buster-ld shared-synth_o within 0.9963 0.9911 1.0021
evidence result speed buster-ld shared-buster_self within 1.0010 0.9976 1.0044
evidence result speed buster-ld shared-synthcpp_g within 0.9995 0.9923 1.0047
evidence result speed buster-ld constant-buster_self within 0.9998 0.9957 1.0044
evidence result speed buster-ld grown-synth_o within 0.9990 0.9927 1.0057
evidence result speed buster-ld grown-buster_self within 0.9992 0.9939 1.0045
evidence result speed buster-ld grown-synthcpp_g within 1.0008 0.9955 1.0048
evidence input links 3961b433fb9872aa

Compared: base `100934651f685136b7fdc3593431f3b2d56f5768` with the tree `49e5c815f09e908d57915309e8b2e89ae9691946`, head `98b7bbc9c84c05a5556a99fa4e4429025be2addb` with the tree `78999abdc3b2f393663470a13f72200de6c4816b`. The manifest `ff94e65412f11ec6` has the hashes of what was compared.
evidence base 100934651f685136b7fdc3593431f3b2d56f5768 49e5c815f09e908d57915309e8b2e89ae9691946
evidence head 98b7bbc9c84c05a5556a99fa4e4429025be2addb 78999abdc3b2f393663470a13f72200de6c4816b
evidence program base buster-ld+0 5c9b5e82db695934
evidence program base buster-ld+1 def84deb6600d2f6
evidence program base buster-ld+2 0330e9eb4325a157
evidence program base buster-ld+3 eb1b4b50e6b8ff7c
evidence program head buster-ld+0 f8d534b21386e906
evidence program head buster-ld+1 0d2fcee3422a6c6e
evidence program head buster-ld+2 9c92ea6d0202652e
evidence program head buster-ld+3 aad3206f208c86bb
evidence end
