# Current lexer with and without mask round-trip removal

The 9700X ran the real lexer benchmark from Buster `eb2ca32224b940a9b98038be09c1a27c0b7087f2` on its source tree (1,171 files, 67,583,691 bytes and 9,276,065 tokens) and the historical 9,076-byte control. The two strict Tier 1 compilers were that parent and [PR 3651](https://github.com/buster14a/buster/pull/3651) at `37e596ba5bbd7a2f34b0143da245d64da581dfbd`. The reference was Clang 23 at `-O3 -march=znver5`. The scalar twin agreed on every file in every execution.

| Text padding | Parent cycles/B | Mask fix cycles/B | Clang -O3 cycles/B | Paired cycle change |
| ---: | ---: | ---: | ---: | ---: |
| 0 | 2.360 | 2.328 | 0.841 | −1.23% |
| 16 | 2.366 | 2.401 | 0.826 | +1.05% |
| 32 | 2.470 | 2.385 | 0.826 | −3.44% |

On the source tree the patch reduces retired instructions per byte from **8.282 to 8.251** at every completed placement. Clang retires **2.929**. The 9,076-byte control falls from 8.240 to 8.208, against 3.076 for Clang. Cycle results vary with placement. At 32 bytes one parent tree run measured 2.921 cycles/B. The table gives medians over three base/head pairs per placement and the median of their individual percentage changes. One invocation of each binary runs 21 interleaved passes internally. Clang ran once per placement.

The current numbers belong to the current corpus. The [historical reconstruction](../README.md) explains the original 43.795 instructions/B and its causes. Code to eliminate the mask round trips removes a small, repeatable part of the current instruction count.

## Reproduction

Extract `raw.tar.gz` to access counters, function addresses, the three measured objects and their SHA-256 digests. Relink the objects with `entry.c` and the text padding in `measure.sh` and `clang-o3.sh`. The latter records the Clang reference build. Both scripts specify the CPU pin and the Benchpress lock. Run `python3 summarize.py receipts` to reproduce `results.tsv`. The final 48-byte placement is queued separately.
