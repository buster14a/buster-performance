# #5606: char arrays from string literals past 4 KiB

[buster#5606](https://github.com/buster14a/buster/issues/5606), branch `claude/gracious-ptolemy-tnmjcq` at
`da59eca1d3e21105187ac99ae4f142d72f64495a`, base `e5323c4` (main). Ryzen 7 9700X (benchpress), under `exclusive.sh`, 2026-12-21.

Binaries were built in a cloud container with clang 23.1.8:

```sh
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o wf-cc-{base,head}
```

| binary | sha256 |
| --- | --- |
| `wf-cc-base` | `430d8f77d43ab3098b53146574f982cdb2c3874409069c0b77323d044f09a250` |
| `wf-cc-head` | `989a6834c3c8ea1f06dc8878eec10c39c2ba396a82236de71ca6a4aab3c37df7` |

Input: `sqlite3.c` from `/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite`, copied.

## Results

- Objects: base and head write the same `sqlite3.o` (`pair.sh`'s `cmp`).
- `wf_bench --pair`, 31 rounds (`pair.sh`, `pair-summary.log`, `pair.raw`): base 9.008 ms, head 9.036 ms after
  itself (1.0031), 1.0033 after the other arm.
- `perf stat -r 21`, CPU 2, two alternating passes each (`perf.sh`, `perf.log`):

| | instructions:u | branches:u | branch-misses:u | cycles:u |
| --- | ---: | ---: | ---: | ---: |
| base | 105,381,727 / 105,381,805 | 14,089,865 / 14,089,867 | 662,035 / 660,806 | 46,267,255 / 46,201,872 |
| head | 105,383,721 / 105,383,797 | 14,090,507 / 14,090,509 | 659,640 / 661,260 | 46,208,197 / 46,247,711 |

Head runs 2,000 more instructions (+0.002%) and the same user cycles. The fix changes only cold functions (string
initializers of character arrays), so the 0.3% wall-time difference is code placement, not work.

## Second run: PR head `ee5c2bc` against main `2f984f1` (after the review fix)

`r2/`: the same input and build line, base built from main `2f984f11673a` (the main the PR merges), head from
`ee5c2bc17c5d` (scratch sized by the literal, not the array). One locked script (`r2/pair.sh`) ran the object check,
`wf_bench --pair` (31 rounds) and two alternating `perf stat -r 21` passes each.

| binary | sha256 |
| --- | --- |
| `r2/wf-cc-base` | `a7e8de680cda39e8f3c4816dd97a9ca4926d98059936b5c58645f0b793ae8209` |
| `r2/wf-cc-head` | `f38c88ccdef9ce047c99ee471a4afe7f3ca185443e90cda73e4c8c1e23d3d63b` |

- Objects: identical `sqlite3.o`.
- `wf_bench --pair`: base 9.021 ms, head 8.994 ms after itself (0.9971); 0.9990 after the other arm.

| | instructions:u | branches:u | branch-misses:u | cycles:u |
| --- | ---: | ---: | ---: | ---: |
| base | 105,392,893 / 105,392,893 | 14,095,882 / 14,095,882 | 662,385 / 661,448 | 46,358,817 / 46,317,439 |
| head | 105,394,668 / 105,394,667 | 14,096,524 / 14,096,524 | 662,701 / 660,573 | 46,322,024 / 46,223,843 |

Head runs 1,775 more instructions (+0.002%) and the same user cycles; the two runs' wall ratios (1.0031, 0.9971)
bracket 1.000.
