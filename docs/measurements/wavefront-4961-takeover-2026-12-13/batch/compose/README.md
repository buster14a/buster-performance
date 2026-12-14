# Compositional header replay (buster `182d332fe`)

**The mechanism** is described in the commit and in the guide's "Header replay variants".

- A recording keeps each `#include` in its header's own text as an include point.
- A replay runs the directive again from a continuation frame.
- Each later segment is checked against the state the child left, falling back to the header's text when it does
  not hold.

**Counts on musl's batch** (`stats.patch`):

- 170 compositional variants (358 include points) and 79 flat ones.
- 7,571 compositional replays beside 3,524 flat ones, against 2,690 replays in all before.
- 14,169 segments replayed and 659 fallbacks.
- Include points performed: 2,765 open a frame, 8,586 replay and 3,477 are skipped.

On Lua the counts are 1,685 compositional replays and 145 fallbacks; on c-testsuite, 212 and 13.

**Same binary, policy set at run time** (`pb-cmp-*.raw`, measured with the flag before it became the default):

| batch | ratio |
|---|---|
| musl, given | 0.7985 |
| musl, shuffled | 0.8494 |
| Lua | 0.9683 |
| c-testsuite | 0.9655 |
| syn | 0.9827 |

**Against `cf7fdf3ed` at three code placements** (`pb-cmpf-*.raw`; each ratio is new against head at the same
placement):

| batch | head | new | ratio at pad 0 | pad 1,040 | pad 2,096 |
|---|---|---|---|---|---|
| musl, given | 43.62–43.71 ms | 35.08–35.21 ms | 0.8033 | 0.8036 | 0.8053 |
| musl, shuffled | 45.57–45.83 ms | 38.80–38.97 ms | 0.8498 | 0.8493 | 0.8506 |
| Lua | | | 0.9811 | 0.9746 | 0.9809 |
| c-testsuite | | | 0.9670 | 0.9632 | 0.9655 |
| syn_headers_200 | | | 0.9722 | 0.9652 | 0.9730 |

**Checks:**

- **Batch objects.** They equal head's for musl in the given and shuffled orders (hash `04b8786d337e4868`). Lua
  (0 of 33) and c-testsuite (0 of 220) equal `--no-hdr-compose`'s (`../scripts/objset.sh`).
- **Batch equals single** in three orders for musl and syn (`bvs-cmpf-*.txt`).
- **Single-unit objects** are identical for 1,592 units (`fixcmp-cmpf.txt`).
- **`wf_gates`** passes (`cmpf-gates.txt`).
- **The preamble fixtures' counts** moved from 12/5/5 to 14/6/4.
  - `p_line_fresh.h`'s second include of a `#pragma once` header is now an include point, where the flat recorder
    aborted.
  - So the `r_` group's block is pooled. Its units still equal their single compiles.
  - The `l_` group still covers the `__LINE__` refusal.
