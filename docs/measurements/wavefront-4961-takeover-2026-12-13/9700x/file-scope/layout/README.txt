stages.sh (--perf-stages 5, Pass 1 cycles, M) for f8bbbd890 (k24) and t-fsl, which moves 19 FILE_SCOPE functions into one
.text.wf_fs section (patches/t-fsl.patch), each built at placements 0, 1040, 2096, two rounds:
            FILE_SCOPE r1  r2      FUNC_BODY r1  r2       uninstrumented r1  r2
k24 p0      2.403  2.399            26.816  26.900          51.604  51.671
fsl p0      2.389  2.381            26.771  26.979          51.588  51.450
k24 p1040   2.381  2.387            26.753  26.807          51.606  51.523
fsl p1040   2.441  2.366            26.837  26.667          51.498  51.518
k24 p2096   2.420  2.374            26.862  27.005          51.458  51.390
fsl p2096   2.374  2.310            27.817  26.677          52.399  51.287
Mean FILE_SCOPE: k24 2.394, fsl 2.375 (-0.8%, within noise). Grouping the code does not cut the fetch stalls.
