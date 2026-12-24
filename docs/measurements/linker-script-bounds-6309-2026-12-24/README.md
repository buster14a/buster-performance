# Links without a script, before and after buster#6380 (#6309)

`buster-ld` of buster `681421d5` (main) against `eee0b205` (#6380's head), Ryzen 7 9700X, one hold of the shared lock on
2026-12-24. The change is in the scripted writer; a link without a script runs one changed function,
`foreign_link_build_once`, once.

| Link | lanes | user instructions, main | head | difference | user cycles, paired [95%] |
| --- | --- | --- | --- | --- | --- |
| a 1 KB object, `-static` | 1 | 132,916 | 133,066 | +150 (+0.113%) | -1.43% [-2.40, -0.80] |
| a 1 KB object, `-static` | default | 129,976 | 129,998 | +22 (+0.017%) | +0.35% [-2.02, +2.86] |
| a 5 MB object, `-shared` | 1 | 4,766,379 | 4,766,574 | +195 (+0.004%) | +0.02% [-0.12, +0.11] |
| a 5 MB object, `-shared` | default | 5,240,484 | 5,234,422 | -6,062 (-0.116%) | -0.02% [-2.17, +1.19] |

- 60 rounds a row, each main, head, head, main; medians; the interval is a bootstrap of the rounds' ratios.
- One lane is pinned to CPU 2. Every link writes the same file in `/dev/shm`. Both builds write the same bytes.
- **Not the 1% gate:** one placement of the code, and no wall time, since this host's perf reports `duration_time` as 0
  (the last column of `ab.txt`). With default lanes the counts vary from run to run by more than these differences.

`ab.sh` is the hold's script, `ab.txt` its rows: input, lanes (0 for the default), build, user instructions, user cycles,
`duration_time`. The programs came from `same-code revisions DIRECTORY 681421d5 eee0b205 buster-ld`; `small.o` is #6309's
`q.c`, `big.o` is `src/buster/compiler/buster_ld.c` with `-fPIC -g`.

| File | SHA-256 |
| --- | --- |
| `base-ld` | `df9a5ec6852d2d98a44b788ef96a4e91e076ae2ab846fab52835f258ae8384e8` |
| `head-ld` | `6df73962e8ca8a15cfe10a2003ec7b440cb060ecf1ed5a4fdfdf88c466f48614` |
| `small.o` | `e3b54102dfa8444076bc651a7652a94515c2c25662a29c58f69fb6f8d44c31ca` |
| `big.o` | `f82d32262bda3b91302c32206f607e391153ce8a9a5ab448acfc133a0d4c66de` |
