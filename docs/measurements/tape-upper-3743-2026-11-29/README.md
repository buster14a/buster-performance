# The tape path's 32-bit conditionals with an upper half left in their register (buster#3743)

On 2026-11-29 the owner asked for the class of miscompiles that
[the register audit](../tape-regaudit-3743-2026-11-29/README.md) left unclaimed: programs that mix 32-bit unsigned
values with `long`, which the tape path (`-c --tape`) got wrong with every register check silent. 57 of the audit's
850 random programs still differed from clang with buster#3755 and buster#3757 applied. [The
claim](https://github.com/buster14a/buster/issues/3743#issuecomment-7263683498) is on the issue; the fix is the pull
request [buster#3760](https://github.com/buster14a/buster/pull/3760) (`claude/upbeat-keller-ex3fs5`).

## The cause

A value of 32 bits or fewer in a general register has its upper half zero unless `BUSTER_TAPE_VALUE_DIRTY` marks it
(`c_tape_values.c`'s header), and the conversion of an `unsigned int` to a 64-bit class extends only a dirty one. The
conditional's join (`tape_cc_reduce`, `TAPE_OP_TERNARY`, the general-register branch) made its result clean in two
cases where the register's upper half was not zero:

- **The second arm already in the result's register, dirty.** A `long` narrowed to `unsigned` (a call's result, a
  sum) keeps its upper half and is marked dirty. When it is already in the result's register, `tape_cc_load_into`
  makes no move, and the result was built with no flags. buster#3755 makes this more frequent (the second arm now
  computes straight into the result's register), but `main` has it too: the audit's `r154.c`.
- **The first arm a negative constant, the result 32 bits.** The colon loads a constant first arm as all 64 bits,
  so that it serves whatever the result's width turns out to be; for `k ? -46 : u` or `k ? -1 : i` the upper half
  is the sign.

`long y = (arr[1] == 12345 ? (unsigned)(-46) : (unsigned)(h(a, c)));` then stores all of `h`'s result: -2999996
where clang gives 4291967300. Under `return` the value is right, because the return's load into `rax` as a `long`
always extends.

**The fix** (`fix-on-main.patch`, `c_tape_expr.c`): the colon records a constant first arm whose upper 32 bits are
not zero in a new operator flag (`BUSTER_TAPE_OP_HIGH_ARM`), and the join marks a result of 32 bits dirty when either
case holds. A use that widens it extends it, as after a narrowing; nothing is added at the join.

## How

All runs were on `benchpress` (Ryzen 7 9700X), each under `~/buster-fast-bench/exclusive.sh` by itself
(`scripts/lock.sh`; `scripts/campaign.sh` takes the lock once for each chunk of 100 seeds). Nothing here is a timing.

- **Harnesses** (`scripts/mk.sh NAME SRC`): the audit's `regaudit.c` built with `-DREGAUDIT_PLAIN`, the product's
  generator, by the 9700X job's clang 23.1.4. The seeds come from the audit's `regfuzz.c` (`regfuzz SEED 40 CASE`),
  and the corpus runs read its `features.txt`.

  | name | sources |
  | --- | --- |
  | `main` | buster `3c81242b7` |
  | `mainfix` | `main` + `fix-on-main.patch`: the pull request's generator |
  | `base` | `main` + buster#3755's `c_tape_expr.c` (`8ccf1012d`) + buster#3757's `c_tape_values.c` (`871ba45e2`): the audit's `pr-stale` |
  | `fix` | `base` + `fix-on-main.patch` |
  | `nokept`, `nohigh` | `fix` with the second-arm mark or the constant-arm mark taken out (`scripts/setup2.sh`) |
  | `stalefix` | `main` + buster#3757's line + `fix-on-main.patch` (`scripts/attribute2.sh`) |

- **Directed cases** (`scripts/case.sh`, `cases/upper.c` with `cases/upper_main.c`): 16 functions of such
  conditionals, widened by a store, a cast, a compare, an argument and arithmetic, each with three sets of
  arguments, against clang -O0 -fwrapv.
- **Random programs** (`scripts/variants.sh`, `scripts/campaign.sh`): seeds 1 to 850, each compiled by clang
  -O0 -fwrapv and by the harnesses, linked with the same driver and run.
- **The test** (`scripts/expect.sh`, `cases/upper_run.c`: the new `test-tape` program's source, byte for byte).
- **The objects** (`scripts/oracle.sh NAME`): every unit of the corpus, for PIC and without: the repository's
  `tests/**/*.c` at `main`, c-testsuite `5c727565`'s 220 single-exec programs, and the frozen `sqlite3.c` and
  `shell.c` with the 9700X job's options; a line a unit and mode with the harness's status and the object's hash.
  10,346 lines, 2,502 objects. (The generator round's oracle counts 2,518 over its own list of units: 4,918 test
  files then and 22 of the path's own.)
- **The gates** (`scripts/gates.sh pr`): buster `3c81242b7` with the pull request's commit, built for Release; then
  again at the pull request's head `b2829e090` after buster#3755 merged (`main` `2dd943bfa`, the commit rebased onto
  it, `test-tape`'s count 46).
- **The objects again** at the new `main`: `main2` (`2dd943bfa`) and `pr2` (`b2829e090`).

## Results

**Directed cases** (`results/case-upper.log`, `results/case-r154.log`): functions of 16 that differ from clang.

| `main` | `mainfix` | `base` | `fix` | `nokept` | `nohigh` |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 13 | 0 | 14 | 0 | 8 | 5 |

`v6` (`k == -9 ? u : (unsigned)(a + b)`) is right on `main` and wrong on `base`: there the second arm's sum lands in
the result's register only once buster#3755 frees it. `v10` (an argument) and `v16` (an `int` result, which widens by
`movsxd`) are right everywhere. The audit's `r154.c`: `main` gives -2999996 for `r0` to `r2`, `mainfix` clang's
4291967300.

**The test** (`results/expect-upper_run.log`): `run(1000003)` is 884553818 from clang 23.1.4 at -O0 and at -O2
-fwrapv, each also under `-fsanitize=undefined -fno-sanitize-recover=all`; `fix` and `mainfix` give it, `main`
258871141, `base` 795328581, `nokept` 750456226, `nohigh` 929426173.

**Random programs**, seeds 1 to 850, against clang -O0 -fwrapv:

| `results/fuzz-base-fix.log` | `base` | `fix` |
| --- | ---: | ---: |
| differ | 57 | **0** |
| crash | 0 | 0 |

| `results/fuzz-main-mainfix.log` | `main` | `mainfix` |
| --- | ---: | ---: |
| differ | 96 | 47 |
| crash | 13 | 13 |

- The 57 seeds `base` gets wrong are the audit's 57 (`../tape-regaudit-3743-2026-11-29/results/variants-pr.log`,
  `pr-stale=D`). With the fix none is left.
- **By mark** (`results/attribute.log`): 52 of the 57 need the second-arm mark, 4 the constant-arm mark (seeds
  256, 609, 675, 683), and seed 665 both.
- **Seeds 39 and 100**, which differ from clang by small amounts, are the second-arm case: a dirty conditional is
  widened inside a larger expression, and what it gets wrong is a comparison. In seed 100's `f23`,
  `(... ? (d < 65) : (unsigned)((long)(q[1] - q[i & 3]))) > (((unsigned)(x) & y) | (long)(q[2] - q[i & 3]))`
  compares the pointer difference's whole 64 bits and picks another record (the outputs differ by 14, `q[1]`'s
  distance from `q[0]`). In seed 39's `f18`, `h(s[i & 7], -33) * (... ? (p->a || ...) : (unsigned)(h(c, x)))` is
  multiplied with the call's upper half and compared with a `short`: the 0 or 1 differs (45 for 46). The fix adds
  one `mov r32,r32` in each, before the `cmp` and the `imul` (`results/seeds-39-100.dis`). Both are right with the
  fix, and wrong with only the second-arm mark taken out.
- **What `mainfix` still gets wrong** (`results/attribute2.log`): the 60 seeds (47 differ, 13 crash) all give clang's
  output with buster#3757's line added (`stalefix`). They are the pointer difference's stale operand, which `main`
  still has.

**The objects** (`results/objs-*.diff`, `results/objs-main-written.txt` and `results/objs-mainfix-written.txt`, the
lines of units that write an object): the fix changes 2 of the 2,502 objects, on `main` and on `base` alike, and no
unit's status. `sqlite3.c` and `shell.c` are the same bytes. The unit is
`tests/driver/warnings/unused-result/ignored-results-a-conditional-s-comma-and-conditional-arms.c`, whose `f2` is
`n ? (n ? w(n) : w(n)) : w(n)` (`results/f2-main.dis`, `results/f2-mainfix.dis`): the inner conditional's `int` is
now dirty (the call's result in the result's register), and the outer colon cleans its first arm as it does any
dirty one, `mov %eax,%eax`, 2 bytes. (`objs-main-base.diff`: the 71 lines that buster#3755 changes in this corpus.)
At the new `main` (`results/objs-main2-pr2.diff`) the same unit's 2 objects change and nothing else; `main2`'s lines
are `base`'s and `pr2`'s are `fix`'s, so buster#3757 changes none of these objects.

**The gates** (`results/gates-pr.log`): the Release build; the self-parse and the `-Wall -Werror` self-check of
`main.c`, status 0; `test-call-graph` 0 failed and `check-call-graph` 0 cycles; `test-tape` 45 programs with their
results at 4 window sizes, 11 refusals, 2 generated units; `cases/r154.c` through the product's own `-c --tape`
(`buster tape` in `.comment`) the same as clang; `test-tape` alone (`scripts/tt_main.c`) built for CI's `vector`
target and under ASan+UBSan, MSan and TSan, all passing; the static analyzer's command over `c_tape.c`, 0 findings.
`results/gates-pr2.log`, at the pull request's head after the rebase: the same, with `test-tape`'s 46 programs and
its 3 pairs of functions in another order.
