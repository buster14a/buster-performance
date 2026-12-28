# Where B2's native test plants a short store (buster#6615)

buster#6646 changes which store to a wide spill slot gets the planted mistake "16 bytes stored instead of all". This is the comparison of
all generated functions before (`9c1d795e1`, main) and after (`d888bc7d1`, main merged), with every fault planted.

| | Before | After |
| --- | ---: | ---: |
| Generated functions | 41,886 | 41,886 |
| Left out by `b2n_shows` | 38,326 | 38,326 |
| Without a place for the mistake | 0 | 0 |
| Planted | 3,560 | 3,560 |
| Found | 3,560 | 3,560 |

- **Each function has the same outcome in both.** The totals hide no exchange.
- **3,544 functions get the mistake at the same store.** [sites.tsv](sites.tsv) has the operation's number in K-Emit's code and its slot, or -1 for none.
- **16 get it at another store:** `switch_*_constants` and `goto_*_constants` with their rebuilt twins. Their stores lie on edges. The old rule took
  the first in K-Emit's code, and the new one takes the first in the order of B2's blocks and edges. Both are found.

The old rule finds all here only because main's new functions moved the others' numbers. On the branch's first base, `1fc44f11d`, it missed two
of 3,539, which is the issue. The new rule finds all 3,539 there, in the same functions.

The lists come from the two builds of `wf_opt_b2_test` with a line printed for each case, `--exec --every-fault`.
