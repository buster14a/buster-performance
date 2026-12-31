# C23 inference and Boolean casts

[Combined rehearsal](https://github.com/buster14a/buster/commit/5cdda264da3c5889bf13ba444e8ff2763a4ac105) over the prior [call graph checks](../c23-call-graph/README.md). This is an interaction test with the selector and four dependent branches. Each PR still has its own source head.

## Individual regressions

* [#6828](https://github.com/buster14a/buster/commit/fdd9a721b58b467d54934209db728e36215c9a74) distinguishes binary `&&` in an unchosen expression from the address of a label. Both drivers refused `auto x = _Generic(0, int: 1, default: 0 && x);` and the variants with `(1) && x` and `__builtin_choose_expr(1, 1, sizeof(int) && x)`. The direct and cast GNU label controls compile, and file-scope `auto int g` still fails in C99, C11 and C17.
* [#6837](https://github.com/buster14a/buster/commit/58617e0068c2e7e967c23c2415f08eab1f1539b0) preserves the pointed-to qualifier in a typedef with a qualified pointer. Compile [pointer.c](pointer.c) with `-std=gnu23` in each driver, adding `-O2` for the optimizer, then link it with [pointer-main.c](pointer-main.c) using Clang. Advancing the conditional pointer by one advances one byte. Both returned success.

See [driver results](self-ref-cvp.log) and the summaries for `./build.sh check-call-graph` on [#6828](call-graph-6828.txt) and [#6837](call-graph-6837.txt). No allowance was added.

## Combined checks

Clang 23.1.4 with pinned inputs and the vector host. See [the stage log](rules-gate.log) and [self-test retries](rules-retry.log). The initial results retain the timeouts. Six self-test groups ran separately on a copy of the binaries. The SQLite optimizer execution ran separately against the same dump. The sanitizer driver exceeded 180 seconds, so the remaining sanitizer sequence ran separately. Paths are shortened to CHECKOUT, TMP and LOCAL. No QEMU or hardware timing result is claimed.

## Variadic alignment follow-up on #6828

The combined run above predates [431b01278](https://github.com/buster14a/buster/commit/431b012784b92ea398fb2ab95c580622b5ab0a46). It covers the #6837 changes in full. For #6828 an additional review identified a path that loses an aligned binding while refreshing a VLA pointer's size. An ordinary frame can realign. A variadic function instead needs an indirect slot. The store used the aligned address but later reads used the unadjusted slot. The new binding preserves the slot's alignment mask.

Compile [the two-slot case](overprobe.c) with `-std=gnu23`, adding `-O2` for Clang and buster-opt, link with [overmain.c](overmain.c) using Clang and `-no-pie`, and run the executable 20 times. The [old builds](overreg-before.log) returned 4 on all 20 runs of each Buster driver. [After the change](overreg-after.log) the return value is 0 for all 20 runs on each driver and Clang. Each row gives the count followed by the exit code. This checks both array bounds, pointer identity, alignment and the number of evaluations.

The [single-pointer case](overauto.c) uses `-DAUTO=auto` or `-DAUTO=__auto_type` and [overcheck.c](overcheck.c). The [original results](overauto-before.log) varied with the frame address. All [updated runs](overauto-after.log) passed. Two other reported cases matched Clang 23.1.4 in [direct C23 tests](explicit-auto.log). The [file-scope declaration](file-auto.c) is refused and both [block-scope declarations](explicit.c) compile.

The [new call graph summaries](call-graph-6828-aligned.txt) for 431b01278 have zero unapproved cycles. The [nine-way validation branch](https://github.com/buster14a/buster/commit/4f21c8543313ac3e2462db00c1dbae354ecea3b0) includes this fix. It is separate from the earlier rehearsal.
