# The zstd decoder by windows ([buster PR, branch `claude/adoring-johnson-d0c061-fixes`](https://github.com/buster14a/buster/commit/da7b52a46cc18a84216f08667672110a3b064fd6)), Ryzen 7 9700X, 26 December 2026

`zstd_decompress.c` read its bitstreams a byte at a time. The new one loads the 64 bits at a position, decodes the four Huffman streams
side by side with one or two symbols an entry, and takes a sequence's six fields from one word.

| Build | Commit | `buster-ld` SHA-256 |
| --- | --- | --- |
| main | `dd18efec6b723d0709c509de16608b819b7015d5` | `d221788c7faebea15924a7de7ba903a343a4262ff3289fc856c1809a05714268` |
| head | `da7b52a46cc18a84216f08667672110a3b064fd6` | `86e18113fa4821bc8fd1a3e436906045a93d8339f66c43164a32451026e34899` |

Both are `./build.sh --config Release` on the machine. Every run was under its lock.

## The decoder alone

`scripts/decode.c`: every zstd debug section of 12 objects of buster (5.39 MB in, 11.92 MB out), the median of 15 decodes of each into warm
buffers, summed, on CPU 2, with libzstd 1.5.5 (Ubuntu's `libzstd.a`) in the same loop. Five runs a build, interleaved
(`results/9700x.txt`).

| Build | Decode ms (five runs) | MB/s | libzstd beside it, ms |
| --- | --- | ---: | ---: |
| main | 27.29 to 27.36 | 436 | 6.80 to 6.81 |
| head | 6.51 to 6.54 | 1,827 | 5.78 to 5.79 |

libzstd's own time differs between the two executables (6.8 and 5.8 ms), which only the decoder beside it does: compare each decoder's
milliseconds, not the ratios of two rows.

## Whole links

`scripts/pair.c`: a static link of buster's compiler by both linkers in a drawn order each round, `posix_spawn` to `waitpid`, onto tmpfs. The
inputs are its Release objects with `llvm-objcopy --compress-debug-sections=zstd`, and as they are.

| Input | Pairs | Main ms | Head ms | Median ratio | 95% interval |
| --- | ---: | ---: | ---: | ---: | --- |
| zstd | 1,500 | 9.123 | 5.898 | 0.6435 | 0.6404 to 0.6466 |
| none | 1,500 | 4.208 | 4.225 | 1.0056 | 1.0016 to 1.0098 |

The outputs are the same bytes. The 1.0056 is one layout. With the same `.skip` in front of `buster_ld.c` in both linkers, 2,000 pairs each of
the uncompressed input (`scripts/placements.sh`), it doesn't come back:

| Lanes | Pad | Main ms | Head ms | Median ratio | 95% interval |
| --- | ---: | ---: | ---: | ---: | --- |
| default | 0 | 4.220 | 4.203 | 1.0004 | 0.9965 to 1.0034 |
| default | 528 | 4.228 | 4.238 | 1.0022 | 0.9984 to 1.0062 |
| default | 1584 | 4.261 | 4.246 | 0.9959 | 0.9927 to 0.9999 |
| default | 2640 | 4.208 | 4.211 | 1.0001 | 0.9956 to 1.0040 |
| 1 | 0 | 7.065 | 7.066 | 1.0002 | 0.9984 to 1.0028 |
| 1 | 528 | 7.019 | 7.017 | 1.0008 | 0.9985 to 1.0030 |
| 1 | 1584 | 7.031 | 7.023 | 0.9990 | 0.9962 to 1.0014 |
| 1 | 2640 | 7.038 | 7.038 | 0.9983 | 0.9960 to 1.0009 |

## Correctness

`scripts/fuzz.c` compresses drawn inputs with libzstd (levels -50 to 19, literal modes, small blocks, checksums), decodes each into a buffer of
the exact size, then changes the frame and compares the verdicts. Under ASan and UBSan with the committed code: 48,429 valid frames right,
1,749,208 changed ones without a stray access, and the same bytes wherever both decoders take a frame (`results/fuzz-f2*.txt`). They
disagree on 1.3% of the changed frames: libzstd takes a stream that is read past its start, which RFC 8878 calls faulty, and refuses windows
over its memory limit, which don't matter where the output is one buffer.

Under MSan (`scripts/fuzz-msan.c`): 16,617 valid frames and 600,522 changed ones, each accepted output checked for uninitialized bytes; clean.
