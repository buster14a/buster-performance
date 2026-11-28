# Product folding in checker actions

## Reach and cost of folding integer products

The instrumented compiler counted multiplication folds on Lua, SQLite, musl and an integer fixture. The default checker handled every multiplication through its single-action entry. The transitions option sent a subset of the same folds through the batch API. The counters distinguish the entry used and the common integer width.

| Checker | Input | Outside batch | In batch through 64 bits | In batch above 64 bits |
| --- | --- | ---: | ---: | ---: |
| default | lua | 126 | 0 | 0 |
| default | sqlite | 380 | 0 | 0 |
| default | musl | 1,022 | 0 | 0 |
| default | fixture | 244 | 0 | 0 |
| transitions | lua | 73 | 15 | 0 |
| transitions | sqlite | 60 | 194 | 0 |
| transitions | musl | 812 | 153 | 0 |
| transitions | fixture | 0 | 244 | 0 |

The measured checker handled the complete action, conversions, diagnostic state and result placement. The 9700X compared eight action mixtures at 43 batch sizes from zero to 257. Each cell is the median of three paired ratios from nine-sample medians. The first five variants extend the batched arithmetic. The last two also share the multiplication kernel with the single-action entry. Each original and candidate run checked 15,240 complete results. For the shared kernels the reference action was compiled separately. Each also passed three seeds of 30,480 mixed-operation comparisons.

| Implementation | Cells at or below original | Median ratio | Largest ratio | Batch size, shape of largest |
| --- | ---: | ---: | ---: | --- |
| minproduct | 302/344 | 0.88538 | 1.80296 | 1, 2 |
| crossproduct | 313/344 | 0.87659 | 1.81880 | 1, 2 |
| narrowproduct | 322/344 | 0.86224 | 1.85884 | 1, 2 |
| homogeneous | 327/344 | 0.85402 | 1.62128 | 1, 2 |
| gatherproduct | 323/344 | 0.86170 | 1.83231 | 1, 2 |
| broadcastproduct | 301/344 | 0.88492 | 1.21385 | 2, 2 |
| lowproduct | 320/344 | 0.88348 | 1.12330 | 2, 2 |

Two further implementations form the full 128-bit product from four parallel 64-bit partial products and detect all nonzero bits above 128. Across 1,034,080 kernel comparisons the low halves and overflow indicators agreed with arbitrary-precision arithmetic. A second test compared 3,145,728 complete fold results with a separately compiled original. It covered all 128 by 128 width pairs, signedness, GNU mode, constant-expression state, warnings and fault locations. The 128-bit implementations have a separate per-size timing run.

[Counter samples, output comparisons, tests and measurement scripts](reach-and-product-widths.tar.xz)

## Full-width multiplication in the checker

Each implementation folds the full 128-bit result in the existing action paths. The last two use the known common type of eligible promoted operands. Three native rounds each checked 15,240 actions and timed 43 lengths by eight action mixtures. The two underlying wide kernels matched arbitrary-precision arithmetic on 1,034,080 products and the original checker on 3,145,728 complete folds. All four passed the independent mixed-operation tests. The table reports paired cycle ratios to the original translation unit.

| Implementation | At or below original | Median ratio | Slowest ratio | Batch size, shape |
| --- | ---: | ---: | ---: | --- |
| widepartial | 320/344 | 0.86879 | 1.13562 | 2, 7 |
| widecarry | 327/344 | 0.85311 | 1.15568 | 2, 7 |
| promotedproduct | 332/344 | 0.84404 | 1.46255 | 0, 3 |
| integerpacket | 338/344 | 0.83654 | 1.06846 | 2, 7 |

[Counter samples, output comparisons, tests and measurement scripts](complete-wide-multiplication.tar.xz)
