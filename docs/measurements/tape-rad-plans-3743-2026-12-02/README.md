# A plan's uses in the text with fewer steps (the RAD Debugger's units on the 9700X)

buster#3743's thirteenth round, on main dbfdcc07e (#3951's merge; its compiler is `grow4`, 962a5c53f with
[`grow4-src.patch`](../tape-rad-grow-3743-2026-12-02/scripts/grow4-src.patch)). Release builds for `znver5`, timed under
the 9700X's lock on CPU 2, five rounds at each of eight placements ([`bp-ab2.sh`](scripts/bp-ab2.sh), which is
[`bp-ab.sh`](../tape-rad-directives-3743-2026-12-02/scripts/) with Zydis's amalgamation added as a unit; `bp-shifts.sh`,
`bp-build.sh` and `ab-sweep.py` there); every sweep checks that each unit's object is the same bytes from every build.

## Zydis in `raddbg_main.c`

`raddbg_main.c`'s unity build includes `third_party/zydis/zydis.c` (11.9 MB) through `x64/disasm/x64_disasm.c`.
[`units/zydis_only.c`](units/zydis_only.c) includes it alone, compiled with the RAD Debugger's flags
([zyd1](9700x/zyd1/), [`measure-zyd1.sh`](scripts/measure-zyd1.sh)): 84.4 M of `raddbg_main.c`'s 306.1 M user cycles
(27.6%), and 412 M of its 1,134 M instructions (36%). Its tables hold 146,822 uses of `ZYDIS_NOTMIN(x)`
(`#define ZYDIS_NOTMIN(x) , x`), 15,526 of the object-like `ZYDIS_INVALID`, 8,044 of `ZYDIS_DEFINITION(e, i)` and 7,696
of `ZYDIS_FILTER(t, i)` (`ZYAN_FALSE`, 89,017 uses, is `0u`: the lexer replaces it). By symbol, the unit is
`front_lex_text` 29.7%, the generator's initializers (`tape_cc_initializer` 13.3%, `tape_cc_init_store` 6.4%),
`tape_cc_refill` 7.4% (`front_resolve` and `front_expand_fast`, inlined there), `front_plan_use_plain` 5.0%,
`front_tape_reserve` 1.1%, `front_plan_refuses` 0.8%, `front_macro_planned` 0.7%. By source line on #3950's tree with
debug information ([zyd2](9700x/zyd2/)), the plan path's cycles were spread over the scan, the macro's lookup, the hits'
loop and the copies.

## What a use costs

[`make_nm.py`](scripts/make_nm.py) writes a table of 100,000 uses of `NM(x)` (`, x`) and the same table written out
([zyd12](9700x/zyd12/); [zyd6](9700x/zyd6/) and [zyd10](9700x/zyd10/) earlier; one placement, ten runs each):

| | `nm_macro.c` user cycles | instructions | `nm_plain.c` | Zydis alone |
| --- | ---: | ---: | ---: | ---: |
| `grow4` (main) | 14.65 M | 80.55 M | 5.67 M | 84.11 M |
| `zt1` | 14.13 M | 78.34 M | 5.62 M | 82.97 M |
| `zt2` ([zyd10](9700x/zyd10/)) | 14.28 M | 77.56 M | 5.73 M | 83.34 M |
| `zt4` (the change) | 13.50 M | 70.28 M | 5.78 M | 81.78 M |

On main a use cost 89 user cycles and 493 instructions more than the written-out table ([zyd6](9700x/zyd6/)); 17 cycles of it are lexing
(`front_lex_text` by symbol, [zyd9](9700x/zyd9/), a period of 1,000,003 instructions; a first profile at 20,011 was
throttled and isn't kept). `zt1`'s source lines ([zyd5](9700x/zyd5/)) put the hottest at the plain plan's count,
`ends[p] - starts[p]`, waiting on the scan's stores to those arrays, and at the token copies' loops.

[`gdb-count.py`](scripts/gdb-count.py) single-steps one use of `NM(x)` in a local build, from the macro's lookup to
the next's, after 3,000 uses: 306 instructions (`zt3`), 295 after the copies and the plan's pass were reshaped. The
trace ([`gdb-trace.py`](scripts/gdb-trace.py), [local/gdb-trace-zt3.txt](local/gdb-trace-zt3.txt),
[local/gdb-trace-zt4a.txt](local/gdb-trace-zt4a.txt)) shows where: the plan's copy pass about 120 (two token copies of
two loops each, the block loop's setup unrolled four times), its count pass 35, the simple invocation's test 50, the
hits' loop 40, and dozens of values spilled to the stack and loaded back. (Valgrind can't run the compiler: it has no
AVX-512.)

## The variants

Each against 962a5c53f ([scripts](scripts/)):

- `zt1` ([`zt1-src.patch`](scripts/zt1-src.patch)): the general scan by masks, the refusal asked only where an argument
  holds a token of the front's own kinds, the epoch tests and the tape's room inlined (the trials and the growth not),
  a plain plan copied by runs between its markers.
- `zt2` ([`zt2-src.patch`](scripts/zt2-src.patch)): `zt1` with `front_resolve`'s cursor, next hit and tape count in
  registers, written through to F, and a write-only counter gone. Against `zt1` it took nothing off.
- `zt4` ([`zt4-src.patch`](scripts/zt4-src.patch), the pull request's change): `zt2` with simple invocations' argument
  edges from masks (`pdep`), copies of 16 tokens or fewer as one store, and a plain plan copied in one pass under a
  bound.

## Eight placements

[sweep-zt1](9700x/sweep-zt1/summary.txt), `zt1` against `grow4`: the five units 1.0% fewer user cycles (588.15 M to
582.24 M), Zydis alone 1.8%, `sqlite3.c` 0.9%.

[sweep-zt4](9700x/sweep-zt4/summary.txt), `zt4` against `grow4`:

| unit | user cycles, main | `zt4` | | instructions |
| --- | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 45.98 M | 45.46 M | -1.1% | -1.6% |
| `raddbg_server_main.c` | 52.54 M | 51.78 M | -1.5% | -1.7% |
| `radbin_main.c` | 82.44 M | 81.36 M | -1.3% | -1.7% |
| `lnk.c` | 100.84 M | 99.31 M | -1.5% | -1.9% |
| `raddbg_main.c` | 304.92 M | 298.66 M | -2.1% | -3.0% |
| the five | 586.72 M | 576.57 M | -1.73% | |
| Zydis alone | 86.09 M | 82.36 M | -4.3% | -5.6% |
| `sqlite3.c` | 68.12 M | 67.56 M | -0.8% | -1.3% |

The five units' time: 120.47 ms to 118.62 ms (-1.5%). `sqlite3.c`'s instructions, 168.644 M to 166.439 M.

## The pull request's commit

[`measure-final1.sh`](scripts/measure-final1.sh) builds the change (main dbfdcc07e with its commit) and checks it
([measure-final1.log](9700x/measure-final1.log)): `sqlite3.c`'s tape instructions, three compiles on CPU 2, read
166,439,792, 166,441,075 and 166,439,968 (the CI baseline takes the median); every RAD unit, Zydis alone and
`sqlite3.c`, plain and `-g`, is the same bytes as main's, none leaving the path. The tape path's instrumented count
(`tools/ci/compile-count.sh check` against main, here on 4 CPUs; [local](local/compile-count.log)) moves -0.993%
(24,211,527 to 23,970,877), the full pipeline's 0.000%; the branch states -0.99 ([local](local/compile-count2.log)).

## Tests

- [`invoke_fuzz.py`](scripts/invoke_fuzz.py): random invocations in a unit's text against main's compiler (verdict,
  status, stderr, object; with `-w` and without): 6,000 units on the final build (fuzz-61, fuzz-62: 4,295 written by
  the path, 5,293 with `-w`), and 10,000 on `zt1`, 6,000 on `zt2`, 6,000 on `zt3`, 4,000 on `zt4`; none different
  ([local](local/)).
- [`faults_plans.py`](scripts/faults_plans.py): eleven faults planted one at a time in the change's commit, each
  against the fuzzer (three seeds, stopping at a seed's first difference) and test-tape
  ([local/faults.txt](local/faults.txt)). The ten that change what the path writes were each found by both (a wrong
  count let through by the refusals added for it); the eleventh, the refusal skipped where an argument holds a macro's
  name, changes nothing written, since `front_plan_use` refuses such a use itself. A fault that hangs the compile, as
  three did, takes the fuzzer's 20-second timeout and test-tape's ten minutes; a first run of three seeds at once ran
  out of memory on another fault's runaway compiles (7 GB each), and the harness now runs them one at a time.

## The next round's census

[`census7.patch`](scripts/census7.patch), on the change ([`measure-census7.sh`](scripts/measure-census7.sh),
[census7-out](9700x/census7-out/)): the front's clock by activity, and by macro the engine's entries from the text
(with their ticks), the trials that make plans and kept expansions, and the substitutions. In `raddbg_main.c`: lex
68.2 M ticks, resolve 15.1 M, engine 15.9 M, define 13.4 M, include 12.9 M. Its engine entries' most ticks are
invocations that straddle a segment's end (Zydis's `ZYDIS_NOTMIN`, 250 at 28.8 K ticks each, the next segment's lexing
inside them), `ZYAN_ASSERT` (495 at 2.7 K: `assert`'s `__FILE__` and `__LINE__` make no plan), `RD_RegsScope` (49 at
24.9 K), `CV_Reg_X64_XList` (4 at 248 K). In every unit martins_hash's `ROUND` is 80 entries at 5.5 K ticks: its first
parameter is invoked in its body (`F(b, c, d)`), so it has no plan. [prof11](9700x/prof11/) has the change's profiles
by symbol.

## What else was looked at

- [pf1](9700x/pf1/): every page fault of `raddbg_main.c` and `metagen_main.c` (`zt2g`), by the user symbol that took
  it: the generator's tables and copies (`tape_cc_*`, `memmove`), the front's identifier table 1.75%. Kernel cycles by
  symbol: `clear_page_erms` 12.8%, `_raw_spin_lock` 11.5%, the executable's pages mapped (`next_uptodate_folio` 7.5%),
  path lookups and file reads about a sixth.
- [sys1](9700x/sys1/): `raddbg_main.c`'s syscalls, by `strace`: 1,071 `openat` (279 failing), 721 `read`, 793 `close`,
  781 `fstat`, 410 `newfstatat`.
