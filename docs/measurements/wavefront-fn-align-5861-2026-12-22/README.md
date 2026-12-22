# Wavefront: `aligned` on functions (buster#5861, PR #5888)

`buster-wf-cc` at bc6f04c9 (head) against the main it contains, b3cf6943 (base), on the Ryzen 7 9700X, CPU 2, under the
host lock. Built with LLVM 23.1.4 and docs/commands/wavefront.md's flags (`-march=znver5`), each linked behind
`wf_pad.c` at 0, 16, 32 and 48 bytes. `wf_bench --pair --repeat 2`, one fresh copy of each executable; medians after
itself. `perf stat -r 5` counts user instructions at pad 0. Objects of each corpus are identical.

| Corpus | base, mean of 4 | head, mean of 4 | ratio | ratio at each placement | user instructions |
| --- | ---: | ---: | ---: | --- | ---: |
| sqlite3.c | 8.642 ms | 8.639 ms | 0.9997 | 1.0001, 1.0006, 0.9994, 0.9985 | +0.03% |
| Lua, 33 units | 7.668 ms | 7.635 ms | 0.9958 | 0.9942, 0.9966, 0.9970, 0.9954 | +0.14% |
| c-testsuite, 220 units | 2.347 ms | 2.335 ms | 0.9949 | 0.9924, 0.9906, 0.9966, 1.0000 | +0.10% |
| musl, 1,336 units | 25.423 ms | 25.442 ms | 1.0007 | 0.9993, 0.9976, 1.0042, 1.0019 | +0.09% |

RAD was not timed. `queue.sh` asked for eight placements and four ran: `wf_bench --pair` takes eight arms
(`BUSTER_WFB_MAX_VARIANTS`) and drops further ones without a message.

## After the merge with #5887

`after-5887/`: cb176b35 against the main it contains, 229bb528, run the same way.

| Corpus | main | head | Ratio of means | Ratio at each placement | User instructions |
| --- | ---: | ---: | ---: | --- | ---: |
| sqlite3.c | 8.686 ms | 8.675 ms | 0.9988 | 0.9979, 0.9962, 1.0022, 0.9987 | +0.03% |
| Lua, 33 units | 7.675 ms | 7.652 ms | 0.9971 | 0.9953, 0.9967, 0.9983, 0.9982 | +0.13% |
| c-testsuite, 220 units | 2.342 ms | 2.349 ms | 1.0032 | 1.0034, 1.0103, 1.0021, 0.9970 | +0.09% |
| musl, 1,336 units | 25.546 ms | 25.523 ms | 0.9991 | 0.9971, 1.0033, 0.9996, 0.9964 | +0.07% |

One c-testsuite placement reads 1.0103, 24 us on a 2.3 ms batch; the mean of the four is 1.0032, and in the runs above
the same corpus read 0.9949.

## c-testsuite at eight placements

`ctest-placements/`: a06ce6b0 against the main it contains, 7407a400, one `--pair` run for each placement with eight
fresh copies of each executable and 61 rounds, to settle the 1.0103 above. Head against base, after itself:

| 0 | 16 | 32 | 48 | 64 | 80 | 96 | 112 | mean |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1.0010 | 1.0034 | 1.0004 | 1.0019 | 1.0040 | 1.0011 | 1.0001 | 1.0039 | 1.0020 |

No placement is over 0.4%. At 16 bytes one of the eight copies reads 1.0097 and the other seven 1.0013 to 1.0042, so a
single copy accounts for the 1.0103. Every placement is above 1, so about 0.2% (5 us a batch) is likely a real cost.

## The first commit

`first-build/` holds the runs of 65b5965e, the PR's first commit, against c03ccb0. Its sqlite3.c read 1.0266 at the
48-byte placement and 0.998 to 1.007 at the others, on almost the same source. The outlier did not come back in the
runs above. Its cause was not traced; its c-testsuite run was cancelled.

- `ab.sh`, `queue.sh`: the runs; `*.log`: summaries, counts, object hashes and load; `*.raw`: every sample.
- `COMMITS`, `SHA256SUMS`: the commits and the binaries.
