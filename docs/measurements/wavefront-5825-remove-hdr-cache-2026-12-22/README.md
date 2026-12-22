# buster#5825 on the 9700X: Wavefront without `--hdr-cache`

[buster#5825](https://github.com/buster14a/buster/issues/5825), PR [buster#5891](https://github.com/buster14a/buster/pull/5891). Main c03ccb01 against head 8761af8b (the PR's later commit only adds a test).
Host: benchpress (Ryzen 7 9700X), kernel 6.18.50-2-lts, CPU 2, its SMT sibling offline. Every measurement is one `exclusive.sh` grant. Both arms were built there with the pinned Clang 23.1.4 and the guide's flags for `znver5` (`scripts/build.sh`; hashes in `binaries.sha256`). Argument lists are the 9700X workflow's (`scripts/corp.sh`).

**Result.** At the default link layout Lua's batch is 0.6 to 0.8% slower and sqlite3.c 0.2 to 0.8%. The sign does not hold when `.text` moves: over four placements every corpus averages 0.995 to 1.0005 of main, and head runs no more instructions. The difference is placement, not added work.

## 1. Default layout, two sets (`scripts/pair.sh`)

`wf_bench --pair --copies 4 --repeat 2`; mean of the four copies' after-itself medians.

| corpus | set 1 main ms | head ms | head/main | main copies spread | set 2 main ms | head ms | head/main | main copies spread |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| lua33 | 7.664 | 7.712 | 1.0062 | 0.50% | 7.680 | 7.739 | 1.0076 | 0.48% |
| musl1336 | 25.449 | 25.535 | 1.0034 | 0.43% | 25.477 | 25.522 | 1.0018 | 0.42% |
| ctest220 | 2.345 | 2.350 | 1.0019 | 0.43% | 2.336 | 2.337 | 1.0005 | 0.70% |
| sqlite3 | 8.641 | 8.661 | 1.0024 | 0.11% | 8.654 | 8.683 | 1.0033 | 0.43% |
| raddbg | 32.786 | 32.808 | 1.0007 | 0.15% | 32.831 | 32.900 | 1.0021 | 0.46% |
| radbin | 9.292 | 9.295 | 1.0003 | 0.48% | 9.305 | 9.302 | 0.9997 | 0.55% |
| lnk | 11.897 | 11.902 | 1.0004 | 0.48% | 11.748 | 11.790 | 1.0036 | 0.24% |
| hello | 0.288 | 0.287 | 0.9990 | 1.36% | 0.288 | 0.287 | 0.9973 | 0.98% |

## 2. Four placements (`scripts/vpair2.sh`)

Both arms relinked behind `wf_pad.o` with the same `WF_PAD_BYTES`. Each cell is head/main at that pad, eight builds interleaved in one hold, four fresh copies each. The pad moves `.text` and the warm sections; the page-aligned hot sections move by whole pages only.

| corpus | +0 | +1,040 | +2,096 | +3,136 | mean |
| --- | ---: | ---: | ---: | ---: | ---: |
| ctest220 | 0.9979 | 0.9979 | 1.0038 | 1.0004 | 1.0000 |
| lnk | 1.0039 | 0.9966 | 0.9999 | 0.9985 | 0.9997 |
| lua33 | 1.0069 | 0.9951 | 1.0029 | 0.9960 | 1.0002 |
| lua33 (2nd run) | 1.0073 | 0.9961 | 0.9995 | 0.9974 | 1.0001 |
| musl1336 | 1.0014 | 0.9941 | 1.0005 | 1.0002 | 0.9990 |
| musl1336 (2nd run) | 0.9982 | 0.9950 | 0.9924 | 0.9997 | 0.9963 |
| radbin | 1.0000 | 0.9983 | 1.0036 | 1.0000 | 1.0005 |
| raddbg | 0.9978 | 0.9923 | 1.0027 | 0.9989 | 0.9979 |
| sqlite3 | 1.0040 | 0.9954 | 0.9991 | 0.9820 | 0.9951 |
| sqlite3 (2nd run) | 1.0078 | 0.9967 | 1.0007 | 0.9920 | 0.9993 |

## 3. Counters, head/main (`scripts/counts.sh`)

`perf stat`, user mode, medians of three interleaved rounds of 10 runs, a fresh copy each round.

| corpus | instructions | branches | mispredicts | cycles | page faults |
| --- | ---: | ---: | ---: | ---: | ---: |
| ctest220 | 0.9985 | 0.9980 | 0.9963 | 0.9962 | 1.0432 |
| lnk | 0.9999 | 0.9995 | 1.0021 | 0.9974 | 0.9968 |
| lua33 | 0.9999 | 0.9996 | 1.0109 | 1.0060 | 1.0224 |
| musl1336 | 0.9999 | 0.9980 | 1.0019 | 1.0009 | 1.0221 |
| radbin | 0.9999 | 0.9994 | 1.0020 | 1.0029 | 1.0000 |
| raddbg | 0.9999 | 0.9995 | 1.0033 | 0.9994 | 0.9982 |
| sqlite3 | 1.0000 | 0.9995 | 1.0043 | 1.0025 | 1.0000 |

The batches take a few more page faults: 491 to 502 on Lua, 678 to 693 on musl, the same in every round. Their cause was not traced.

## 4. Struct offsets (`scripts/vbuild2.sh`, `raw/*-v1.txt`, `raw/lua33-v2.txt`)

Head with `stat_ok`'s 5,120 bytes put back in the pool (P), the two removed engine fields put back (E), or both (PE), at the default layout. On Lua they read 1.0021 to 1.0078 of main against head's 1.0053 in both runs: restoring the offsets does not remove the difference after-itself.

## 5. Objects (`scripts/ident.sh`, run in a cloud container)

Byte-identical to main's: sqlite3.c, RAD's raddbg, radbin and lnk, and Lua (33), musl (1,336) and c-testsuite (220) alone and in batches (given and reversed order, `--no-preamble-pool`, `--no-hdr-compose`).

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnwLsjgw9yQV9jwBW31)
Model: Anthropic / claude-opus-5-6
