`buster-ld`, head `5045cac7b` over its base `4e00ea1a9` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `d09b5b2af8529511`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together. A row's limit is 1%, and 2% for each of the 18 noisy ones, whose mean has 1%.

**Default lanes**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| SQLite `-O2 -g` | 1.587 | 1.589 | 1.001 [0.997, 1.004] | 0.999 [0.996, 1.002] | 0.999 [0.996, 1.002] | 0.998 1.000 1.000 1.004 1.002 | 925 | 2% | the same |
| Geometric mean | | | 1.001 | 0.999 | 0.999 | | | | |

**One lane on CPU 2**

| Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Output |
| --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| hello, PIE | 0.373 | 0.373 | 1.000 [0.998, 1.002] | 1.000 [0.998, 1.002] | 0.999 [0.997, 1.002] | 1.001 1.001 1.000 1.000 0.998 | 3245 | 1% | the same |
| SQLite `-O2` | 0.985 | 0.985 | 1.000 [0.999, 1.001] | 0.999 [0.995, 1.004] | 0.999 [0.997, 1.001] | 0.999 0.999 1.000 0.999 1.001 | 1388 | 1% | the same |
| Geometric mean | | | 1.000 | 1.000 | 0.999 | | | | |

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Limit | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | ---: | --- |
| a function's byte | synth_o | 0.176 | 0.176 | 1.004 [0.995, 1.013] | 0.988 [0.961, 1.016] | 1.001 [0.980, 1.021] | 1.002 1.002 1.010 1.000 1.005 | 100 | 2% | patched |
| a function's byte | buster_self | 0.127 | 0.127 | 1.000 [0.989, 1.010] | 1.011 [0.979, 1.047] | 1.000 [0.957, 1.048] | 1.006 0.998 0.999 0.996 0.998 | 60 | 2% | patched |
| an unwind record | synth_o | 0.293 | 0.292 | 0.995 [0.984, 1.006] | 1.009 [0.990, 1.026] | 1.005 [0.994, 1.020] | 0.995 0.993 0.984 0.998 1.004 | 100 | 2% | patched |
| an unwind record | buster_self | 0.151 | 0.151 | 0.996 [0.974, 1.020] | 0.996 [0.978, 1.014] | 0.994 [0.972, 1.021] | 0.985 0.988 1.015 1.012 0.983 | 60 | 2% | patched |
| a letter of a string of its own | synth_o | 0.278 | 0.279 | 1.002 [0.983, 1.020] | 0.993 [0.977, 1.012] | 1.000 [0.979, 1.014] | 1.002 1.001 1.006 1.016 0.982 | 100 | 2% | patched |
| a letter of a string that another object has | synth_o | 21.503 | 21.533 | 1.003 [0.993, 1.016] | 1.009 [0.992, 1.023] | 1.006 [0.991, 1.017] | 0.984 1.022 0.998 1.011 0.990 1.021 1.014 1.006 0.977 1.013 1.006 1.015 0.988 1.001 | 112 | 2% | linked in full |
| a string that grows, `--incremental` | synth_o | 21.916 | 21.860 | 0.999 [0.984, 1.018] | 0.982 [0.960, 1.008] | 1.002 [0.972, 1.040] | 1.003 0.988 0.992 1.003 1.017 | 40 | 2% | linked in full |

**Whole links:** all 3 rows are within their limits, 2 within 1% and 1 noisy ones within 2%.
**Relinks:** all 7 rows are within their limits, 0 within 1% and 7 noisy ones within 2%.
**Noisy rows together:** within 1%. The mean of only 8 ratios is 0.9996 [0.9949, 1.0050].
**Not a whole comparison:** it has 10 of the 35 rows, by `sqlite_g-default,text-synth_o,text-buster_self,fde-synth_o,fde-buster_self,letter-synth_o,shared-synth_o,grown-synth_o,hello_pie-one,sqlite_o-one`. So it says nothing for a pull request.
evidence result speed buster-ld hello_pie-one within 1.0000 0.9980 1.0019
evidence result speed buster-ld sqlite_o-one within 0.9999 0.9986 1.0014
evidence result speed buster-ld sqlite_g-default within 1.0007 0.9973 1.0042
evidence result speed buster-ld text-synth_o within 1.0035 0.9954 1.0132
evidence result speed buster-ld text-buster_self within 0.9997 0.9893 1.0102
evidence result speed buster-ld fde-synth_o within 0.9945 0.9841 1.0064
evidence result speed buster-ld fde-buster_self within 0.9955 0.9738 1.0199
evidence result speed buster-ld letter-synth_o within 1.0015 0.9827 1.0199
evidence result speed buster-ld shared-synth_o within 1.0032 0.9933 1.0164
evidence result speed buster-ld grown-synth_o within 0.9985 0.9844 1.0176
evidence input links 5e4914ced198c7f9

Compared: base `4e00ea1a9a557e3dc7b311131f760b9d11a74ae0` with the tree `bedba809698ed16fc00e13e4ad30ace60b5dd01e`, head `5045cac7b556bdac75ad9425138ff22aab31308a` with the tree `6cd28b88f8661e8812e8890ae21f4cf08bb05a28`. The manifest `d09b5b2af8529511` has the hashes of what was compared.
evidence base 4e00ea1a9a557e3dc7b311131f760b9d11a74ae0 bedba809698ed16fc00e13e4ad30ace60b5dd01e
evidence head 5045cac7b556bdac75ad9425138ff22aab31308a 6cd28b88f8661e8812e8890ae21f4cf08bb05a28
evidence program base buster-ld+0 930d07a7d5392036
evidence program base buster-ld+1 36b5dd31c141c1ab
evidence program base buster-ld+2 567d951f182ac587
evidence program base buster-ld+3 938f0d6bb304303e
evidence program head buster-ld+0 930d07a7d5392036
evidence program head buster-ld+1 36b5dd31c141c1ab
evidence program head buster-ld+2 567d951f182ac587
evidence program head buster-ld+3 938f0d6bb304303e
evidence end
