# Tier 0 large-local register picks

[Issue #3450](https://github.com/buster14a/buster/issues/3450) and
[PR #3795](https://github.com/buster14a/buster/pull/3795) cover the register
selection that runs after the eligible prefixes in functions with more
than 64 locals. The baseline is `3bb011a9cd4d301ef862f07e300fdecdb4798e7f`
and the draft is `1f8d3f374eed5a9431837ad37a041b7ba98ef75b`.

| Corpus | Functions over 64 locals | Maximum locals |
| --- | ---: | ---: |
| Lua 5.4.8 | 1 | 636 |
| SQLite | 14 | 437 |
| musl | 4 | 86 |

The Ryzen 7 9700X comparisons ran under the exclusive lock with Clang
23.1.4 and `-O3 -march=znver5`. The final selection matched 144,500
differential cases. At widths of 0–16 integer and 0–16 floating candidates,
five register-availability patterns and nine rounds per cell, it met
parity in all 1,445 cells. The largest candidate-to-baseline median ratio
was 1.0000 overall and 0.8209 among nonempty prefixes.

The scatter prototype cleared 1,289 cells, the split byte-store prototype
1,433, and the BMI-only packing prototype 1,438. The submitted form uses an
ordered AVX-512 byte compression and a single bounded home-store loop.

The exact candidate passed 21,779,895 checks, including the frozen Tier 0
digest, 2,671 guarded home-oracle checks and 724 Clang oracle processes.
Three paired whole-corpus runs matched bytes and streams for every object.
The baseline and candidate compiled 1,371 objects in each round.

Default Tier 0 SQLite user cycles increased by 0.679% in the first paired
series and 0.682% in the eleven-round interleaved series. The latter used
two copies of the same baseline binary as its control. Musl cycles also
increased by 0.349% and 0.569%. The separate out-of-line experiment targets
the whole-compiler difference.

The out-of-line selector with the empty-prefix guard is submitted in
`aac10ed7419863a712f3ba6de853514601cc5dec`. Every one of the 1,445
locked timing cases met parity. The largest median ratio was 0.9877.
The exact revision passed the Tier 0 cross-check and reproduced every
object and output stream in three more whole-corpus pairs. The controlled
wall time and cycle medians changed by +0.038% and +0.331% for Lua,
−4.054% and +0.011% for SQLite, and +0.217% and +0.027% for musl.
All six medians were within the corresponding same-binary ranges.
