# buster#5576: `__auto_type` deduction, 9700X main vs head

[buster#5576](https://github.com/buster14a/buster/issues/5576): wavefront `__auto_type` objects take their
initializer's type. Head is buster `61c30c3b5f3f932ef5b9c52d03236a995e18e4e4` on main `6141fb52068cd058a4313f529e12efd0c45083f9` (base).

## Builds

Both drivers built in a cloud container (clang 23.1.8) with the same line, from each tree:

```sh
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o wf-cc-{base,head}
clang -O2 -Wall -Wextra -Werror tools/wavefront/wf_bench.c -o wf_bench -lm
```

| file | SHA-256 |
|---|---|
| wf-cc-base | 285be690a3a8e437755799bab4c197b7d26c27b77645732d6ff242da291f0bda |
| wf-cc-head | 351413eae42100701461c680e390ebf36f5cc3efc0d3232e72bb142f9f2ad2f3 |
| wf_bench | 884340d838539dfcf189d43d9b6fc327f585e51a6a7291f510e49a9de5bb0f46 |
| prefetch.c (buster `tests/wavefront/values/prefetch.c`) | da814f56855bf3f88c18764e862ead30e5eb46de83e0ce82040a31120675ccf2 |

Object sections (`size -A` of each tree's `wf_cc.c` object): hot `.text` +16 B, `.text.unlikely.` +2,809 B,
`.text.wf_cold_tail` -121 B.

## Runs

`run1.sh` on benchpress, one `exclusive.sh` hold per pair, `wf_bench --pair` (2 runs of each arm in a row, no SMT
sibling online). sqlite3.c is the frozen corpus copy (`corpus/sqlite`), copied into the session's own directory.

| input | rounds | base after itself | head after itself | head/base after itself | head/base after other |
|---|---:|---:|---:|---:|---:|
| sqlite3.c | 31 | 8.973 ms | 8.983 ms | 1.0010 | 1.0022 |
| prefetch.c (small unit) | 101 | 0.087 ms | 0.087 ms | 1.0049 | 1.0017 |

The sqlite3.c objects of base and head are byte-identical (`status.txt`). The deltas are within the 9700X's
same-binary spread of up to 0.4% and the ~1% that code placement alone moves; the change adds one compare on
typedef-name paths and otherwise only cold code. `sqlite.out`, `small.out` and the `.raw` files are wf_bench's
output.
