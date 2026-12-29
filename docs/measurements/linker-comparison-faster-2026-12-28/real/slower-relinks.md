`buster-ld`, head `76da16cf5` over its base `d7d6075c3` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --linker`, `570aa5bad91dea9a`). A round has both builds twice, a link's at four places of their code, a relink's as four daemons that start with the round. Its ratio is that of the geometric means. Each cell is the mean of the rounds without their lowest and highest fifth, with the 95% interval of a single look: the rounds', the blocks' and the holds' together.

**Relinks through the daemon** after an edit of one object, on the default lanes

| Edit | Input | main, ms | head, ms | head / main | main again / main | head again / head | head / main in each hold | Rounds | Path |
| --- | --- | ---: | ---: | ---: | ---: | ---: | --- | ---: | --- |
| a function's byte | synthcpp_g | 0.340 | 0.345 | 1.014 [1.009, 1.018] | 1.000 [0.994, 1.007] | 1.002 [0.995, 1.008] | 1.013 1.020 1.005 1.012 1.009 1.014 1.006 1.009 1.013 1.018 1.017 1.015 1.023 1.007 1.013 1.010 1.023 1.008 1.019 1.019 | 480 | patched, *undecided* |
| an unwind record | synth_o | 0.288 | 0.293 | 1.016 [1.011, 1.023] | 1.001 [0.993, 1.010] | 1.004 [0.997, 1.012] | 1.009 1.011 1.011 1.029 1.011 1.011 1.031 1.016 1.021 1.021 1.007 1.009 1.017 1.022 | 280 | patched, **over 1%** |
| a letter of a string of its own | synth_o | 0.276 | 0.281 | 1.017 [1.012, 1.022] | 1.004 [0.998, 1.010] | 0.999 [0.992, 1.008] | 1.009 1.008 1.024 1.021 1.011 1.011 1.016 1.022 1.022 1.021 1.022 | 572 | patched, **over 1%** |

**Whole links:** not timed. The pull request has to say why the change can't touch them.
**Relinks: not within 1%.** Of 3 rows 2 are over it, 1 undecided after 20 holds and 0 at fault. Undecided: text-synthcpp_g.
evidence result speed buster-ld text-synthcpp_g undecided 1.0140 1.0089 1.0181
evidence result speed buster-ld fde-synth_o over 1.0164 1.0107 1.0233
evidence result speed buster-ld letter-synth_o over 1.0173 1.0120 1.0218
evidence input links 90cf3d608e2b3d2e

Compared: base `d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e` with the tree `8a370a9455882a80863dc1199a60a2231ef14931`, head `76da16cf5dbcd7b201df547ad3d05d21c00ddce0` with the tree `9ecd105181f676f3683381170486466f56ceda17`. The manifest `570aa5bad91dea9a` has the hashes of what was compared.
evidence base d7d6075c3e5d7bd157021c6c7c8153ec508f2e3e 8a370a9455882a80863dc1199a60a2231ef14931
evidence head 76da16cf5dbcd7b201df547ad3d05d21c00ddce0 9ecd105181f676f3683381170486466f56ceda17
evidence program base buster-ld+0 93dadda1610f4bb5
evidence program base buster-ld+1 90c518f10964f944
evidence program base buster-ld+2 c54b272bd27fc122
evidence program base buster-ld+3 8639bc919da3d733
evidence program head buster-ld+0 eba6ef6d5be4b202
evidence program head buster-ld+1 d00c16540b834412
evidence program head buster-ld+2 52eb69847848ba6d
evidence program head buster-ld+3 7c6c92602b40bc0b
evidence end
