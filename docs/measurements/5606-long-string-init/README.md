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
