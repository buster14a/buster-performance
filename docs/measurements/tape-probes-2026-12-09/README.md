# Tape path: scaling probes, flag sweeps and corpus runs (2026-12-09)

A search for performance problems on the tape path (`src/buster/compiler/c_tape*.c`) that the tracker doesn't have
yet. Three instruments:

1. **Scaling probes**: 350 generated units, each one construct repeated N times, compiled at N and at 4N
   (`scripts/gen.c`, `gen list`). The cost of an item is the slope between the two sizes, so a process's start is
   not in it; `growth` above 1 says an item costs more in the larger unit.
2. **Flag sweeps**: the first 230 kinds under `-w`, no option, `-Wall`, `-g -w`, `-S -w` and `-w -fPIC`; the other
   120 under `-w`, no option and `-Wall`.
3. **Corpus runs**: `sqlite3.c`, Lua 5.4.8's 33 units and musl 1.2.5's 1,355, each unit by itself, under no warning
   option, `-Wall` and `-g`, with why the path left a unit (`BUSTER_TEST_TAPE_BAILS`).

## Host and builds

- Ryzen 7 9700X (`benchpress`), Linux 6.18.50-2-lts, perf 7.2.9, governor `performance`, THP `always`. Every run
  under `~/buster-fast-bench/exclusive.sh`, a hold a batch (150 s at most), pinned to CPU 2, `BUSTER_EXIT_HELPER=0`.
  Each batch's first lines in a `.tsv` are the time, the load average and the busiest processes.
- Compiler: `buster14a/buster` main `5edd8062728dfcf2a41a85e8bcb6ee9cf718cb4b`, Release, built in a cloud container
  with CI's toolchain and `tools/ci/zen5-bundle.sh`'s environment (`BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0
  BUSTER_LINKER=lld BUSTER_BAKE=0 BUSTER_PGO=0`): SHA-256 `4eef8e9edd4c5183...1bd9b8b` unbaked; baked on the host
  (`compiler bake-tables`), `8d5db456c2f53049c9257708ddcc8daff2861b16b33c8ff3d6abbd233d7738c0`.
- Counters: `perf stat -e instructions:u,cycles:u`, mean of 3 runs (the path), 1 run (`--no-tape`, at N only).

**The unbaked build is a trap.** The sweeps (`data/w.tsv` and its siblings) ran the unbaked executable. Slopes are
the same baked and unbaked (`data/baked.tsv`: ten kinds again, within 1%), but a fixed cost is not: unbaked, `-S`
pays 1,143 M instructions a process (the disassembler's tables) and a unit with inline assembly about 10 M. The
corpus runs here are the baked executable's (`data/units-b-*.tsv`); `tables/s-over-w-unbaked.txt` keeps the `-S`
sweep only for its slopes.

**Profiles.** `perf report`'s symbols were wrong on this executable at high sample rates; the histograms here come
from `perf script -F ip,sym,symoff`. The probe profiles (`profiles/probes`, one sample per 20,011 cycles) were
throttled by the kernel's 63,300 samples/s limit to about half their samples; a probe is the same construct
throughout, so its shares stand. `profiles/sqlite-profile.txt` is at one sample per 100,003 cycles (11,749 samples
of 16 compiles, 73.4 M cycles a compile: nothing dropped).

## Findings

Cycles and instructions are user-mode, an item, by the slope, under `-c -w`, unless said.

### 1. A library builtin called by its `__builtin_` name asks the driver at every call (buster#4667)

| statement | cycles | instructions |
| --- | ---: | ---: |
| `memcpy(p, q, 16);` (declared) | 337 | 2,045 |
| `__builtin_memcpy(p, q, 16);` after `memcpy`'s declaration | 369 | 2,205 |
| `__builtin_memcpy(p, q, 16);`, no declaration | 937 | 3,210 |
| `__builtin_memset(p, 0, 16);` | 1,038 | 3,165 |
| `x += __builtin_strlen(p);` | 980 | 2,953 |
| `x = __builtin_abs(x);` | 929 | 3,050 |
| `x = __builtin_sqrt(x);` | 862 | 2,966 |
| `__builtin_printf("x");` | 1,178 | 3,629 |
| `printf("x");` (declared) | 370 | 2,033 |
| `x = __builtin_fabs(x);` (not affected) | 287 | 1,697 |

`tape_cc_builtin_library_callee` (`c_tape_builtins.c`) calls `tape_cc_library_builtin_marks` at each call where the
symbol was made for the builtin (`symbol->name != 0`): a driver query (`check_driver_tape_feature`,
`C_TAPE_QUERY_LIBRARY_FUNCTION_MARKS`, which reads the catalogue through `pp_library_builtin`), a `strlen` of the
name and six `strlen`/`memcmp` of the absolute-value names. Both functions are `noinline, cold`. gdb counts 20,000
entries of each of `tape_cc_builtin_library_callee`, `check_driver_tape_feature` and `pp_library_builtin` for
20,000 calls. In `__builtin_memset`'s unit (`profiles/probes/bmemset.txt`): `__memcmp_evex_movbe` 40.6%,
`check_driver_tape_feature` 13.8%, `pp_library_builtin` 11.7%. The answer depends on the name and the options
alone; `sym_calls[sym]` already holds the marks after the first call. buster's own source has 133
`__builtin_memcpy`, 84 `__builtin_abs`, 22 `__builtin_memset` and 14 `__builtin_strlen` calls.

### 2. A `#define` in the main file costs more than in the full pipeline (buster#4669)

The front defers a `#define`'s line (`front_define_lazy`) only in an included file (`system || file_depth > 1`);
in the main file it reads each line as it meets it, and that read is slower than the full pipeline's
preprocessor (`tables/w.full-pipeline.txt`: cycles a line at 20,000 lines, each process's start included):

| line (`#define NAME_k` then) | path | `--no-tape` | `--no-tape` / path |
| --- | ---: | ---: | ---: |
| nothing | 199 | 220 | 1.11 |
| `7` | 238 | 239 | 1.00 |
| `12345` | 286 | 238 | 0.83 |
| `0x80001234` | 319 | 250 | 0.78 |
| `(12345)` | 411 | 247 | 0.60 |
| `(-1)` | 435 | 244 | 0.56 |
| `"text"` | 473 | 242 | 0.51 |
| `(1u << 5)` | 491 | 255 | 0.52 |
| `((unsigned)0x10)` | 490 | 273 | 0.56 |
| `(a) ((a) + 1)` | 546 | 283 | 0.52 |
| `(a, b) ((a) + (b))` | 687 | 323 | 0.47 |

Real definition sets (`scripts/decomp.sh`, `data/decomp.tsv`): a unit's macro definitions as clang's `-E -dM` gives
them, less the predefined ones, compiled as a main file (`defs`), as a header a one-line main file includes
(`hdefs`), and the unit's declarations alone (`clang -E -P`, `decl`). Cycles, mean of 5, less the empty unit's:

| unit | definitions | path, main file | path, header | `--no-tape`, main file |
| --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | 5,092 | 4.07 M (799 each) | 1.00 M (196) | 1.09 M (214) |
| Lua's `lvm.c` | 1,969 | 1.58 M (802) | 0.28 M (142) | 0.58 M (295) |
| Lua's `lapi.c` | 1,212 | 1.25 M | 0.19 M | 0.39 M |
| musl's `aio.c` | 4,511 | 2.15 M (477) | 0.53 M (117) | 0.77 M (171) |
| musl's `vfprintf.c` | 1,517 | 0.75 M | 0.21 M | 0.33 M |

In `sqlite3.c`'s own compile (4,394 `#define` lines in the file) the functions that read a directive's line
(`front_define_from`, `front_line_word`, `front_number`, `front_lex_line`, `front_lex_names_line`,
`front_line_tokens_into`, `front_line_name_query`) are 3.3% of 73.4 M cycles (`profiles/sqlite-profile.txt`).
Where the time goes, by shape (`profiles/probes/def_*.txt`): a decimal body, `front_number` 42%; a string body,
`front_lex_line` 48% and `front_lex_literal` 14%; a function-like one, `front_define_from` 18%, `front_lex_line`
14%, `front_line_tokens_into` 12%, `front_lex_names_line` 8% (and the identifier table's growth, finding 8).

Deferring the main file's lines too is not by itself the fix: `sqlite3.c` through a one-line main file that
includes it (`scripts/wrap.sh`, `data/wrap.txt`; same object) takes 172.04 M instructions and 71.8 M cycles
against 169.73 M and 70.1 M: the unit uses most of its macros.

### 3. Constant shapes off the generator's fast statements (buster#4670)

`tape_cc_expr_stmt_ident_fast` (#4594) takes `x = 1;` and `p = 0;`; a sign, a cast or a parenthesis sends the
statement through the general expression and `tape_cc_reduce`:

| statement | cycles | instructions | beside |
| --- | ---: | ---: | --- |
| `x = -1;` | 160 | 960 | `x = 1;` 81, 435 |
| `p = NULL;` (`((void*)0)`) | 258 | 1,611 | `p = 0;` 79, 425 |
| `if (p == NULL) x += 1;` | 441 | 2,611 | `if (p == 0) x += 1;` 191, 1,072; `if (!p) x += 1;` 167, 933 |
| `if (x) return -1;` | 207 | 1,213 | `if (x) return 1;` 145, 794 |
| `if (x == -1) x = 0;` | 296 | 1,745 | `if (x == 1) x = 0;` 192, 1,055 |
| `x += (unsigned)y;` | 243 | 1,509 | `x += y;` 160, 970 |
| `x += sizeof(a) / sizeof(a[0]);` | 477 | 2,937 | `x += 1;` 86, 469 |
| `x += 1u;` (unsigned `x`) | 198 | 1,202 | `x &= 0xff;` 145, 803 (#4487's suffix) |

The generated code is the same constant either way (`mov $0xffffffff,%ebx`). `sqlite3.c` has 308 `= -N`, 100
`return -N` and 1,382 `sizeof`; musl's sources 519 and 273 and 193 `NULL`; Lua's 511 `NULL`.

In `x = -1;`'s unit half the samples are on one instruction of `tape_cc_reduce` (`profiles/annotate`), the reload
of the value's `kind` (a 4-byte load) after `tape_cc_assign` stored its `flags` byte. A variant without that store
(`scripts/variant-sff.diff`, `data/ab-*.tsv`) has 8 instructions fewer and the same cycles (156.5 and 157.0
against 156.7 and 155.5): the pile is not that store's forward, and the extra 79 cycles are not explained here.

### 4. An `else if` chain of 256 arms or more leaves the path (buster#4672)

`BUSTER_TAPE_CONTROL_STACK` is 256 and each `else if` is one deeper: a chain of 250 arms costs 235 cycles an arm,
one of 260 leaves ("statements nested too deep for the path") and costs 3,719 an arm, the full pipeline's
(`elseif250`, `elseif260`). Other limits met, each a leave to the full pipeline:

| what | limit | reason |
| --- | --- | --- |
| functions with a `format` or `nonnull` attribute | 1,023 (`BUSTER_TAPE_CALL_TABLE`) | "more formatted functions than the path keeps" |
| enum types | 4,096 | "more enums than the path keeps" |
| conditionals nested | 256 | "conditionals nested too deep" |
| labels in a function | 16,384 | "a function with too many labels for the path" |
| pointer levels | 7 | "a pointer type more than seven levels deep" |
| `-g`: typedefs, nested records | between 50,000 and 200,000 typedefs | "debug information larger than the path's tables" |

75 POSIX headers of glibc (`scripts/posix.c`) declare 417 `nonnull` and 17 `format` functions and stay on the path.

### 5. Under `-Wall` the `unused` attribute is not kept (buster#4673)

A block's object, a block's typedef, a static function or a static object marked `__attribute__((unused))`, also
through a macro, leaves the path for the warning the attribute turns off; clang 23.1.4 says nothing
(`unused-wall/receipt.txt`, native build, a functional check). #4647 has the parameter's case under `-Wextra`.
A leave costs the unit the full pipeline's time: 3.5 times the path's for Lua's units, 8 for `sqlite3.c`.

### 6. A use of `assert` costs 2,056 cycles (buster#4674)

`assert(x != 3);` with glibc's `<assert.h>`: 2,056 cycles and 10,837 instructions a use; with a macro of musl's
shape (`#x`, `__FILE__`, `__LINE__`, `__func__`) 1,409 and 8,136; `if (g(x) && g(x + 1)) x += 1;` 622. By
`profiles/probes/glibc_assert.txt`: `front_plan_use` 19%, `front_raw_token` 15%, `tape_expr_colon` 11%,
`tape_cc_expr` 11%, `tape_cc_call` 9%, `tape_cc_stmt_expr_statements` 6%. `sqlite3.c` has 7,413 `assert(` (off in
its default build).

### 7. A first declaration with external linkage reads its name's text again for the library's filter

`tape_cc_library_declaration` (#4383) asks `check_driver_tape_library_prototype` for each first declaration of an
object with external linkage (and of a function, without `-w`). In a unit of 40,000 `int value_k;` the two are 38%
of the samples (`profiles/probes/decl_only.txt`), on the loads of the name's length (`tape_ident_length`), its
last four bytes and the filter's word (`profiles/annotate/decl_only.*`): cache misses at that many names. Small in
a unit of a few thousand names; not measured there.

### 8. Known, measured again

- **The identifier table's growth** (#4371, closed): `tape_idents_grow` is 30% of 80,000 `#define NAME_k`, 40% of
  80,000 function-like ones and 39% of 80,000 enumerators (`profiles/probes/def_empty.txt`, `def_fn2.txt`,
  `enum_plain.txt`); an enumerator costs 118 cycles at 20,000 and 245 by the slope to 80,000.
- **`-g` and `-W` options don't ask the reporting variant** (the guide's "What the path says"): of musl's 1,355
  units 13 leave with no option, 257 under `-g` (246 for `-Wshift-op-parentheses`), 269 under `-Wall`: 2,138 M,
  3,409 M and 3,664 M cycles. And a unit the variant writes is compiled twice (#4596): `complex/cimag.c` 4.91 M
  instructions, 2.55 M under `-w`.
- **`-Wall`'s variant** (the design's "-Wall"): `sqlite3.c` 79.0 M cycles against 70.8 M (+11.6%), Lua +1.5%.
- **`-S`**: 5 to 12 times `-c` a function (a function of one `return`: 1,308 cycles against 183; baked,
  `data/baked-s.tsv`), 2.7 to 4.4 times faster than `--no-tape -S`.
- Tables of doubles (#4380), character constants (#4489), suffixed numbers (#4487), the census (#4370).

### 9. Leads, not shown to cost

`data/final-ctr.tsv` (four counters, none multiplexed): `sqlite3.c`'s compile has 802,712 mispredicted branches and
425,931 loads that a store could not forward to (`ls_bad_status2.stli_other`) in 169.7 M instructions and 70.2 M
cycles. A statement: `x += y;` 7.7 such loads, a call of four arguments 23, `puts("x");` 13, `x = 1;` 0.3.
`profiles/sqlite-stli.txt` has where: `front_lex_plain` 11.6%, `tape_cc_census` 9.3%, `tape_cc_expr` 9.0%,
`tape_cc_parameters` 4.7% (3.8% in one 64-byte block, `+0x840`). The one such load removed (finding 3's variant)
changed nothing, so these are counts, not costs.

## Corpus runs (baked, `data/units-b-*.tsv`)

| corpus | options | units left | path, instructions | path, cycles | `--no-tape`, cycles |
| --- | --- | ---: | ---: | ---: | ---: |
| `sqlite3.c` | none | 0 | 170.6 M | 70.8 M | 562.8 M |
| | `-Wall` | 0 | 192.7 M | 79.0 M | 629.2 M |
| | `-g` | 0 | 189.9 M | 79.6 M | 671.4 M |
| Lua's 33 | none | 0 | 316.0 M | 152.1 M | 535.2 M |
| | `-Wall` | 0 | 317.9 M | 154.4 M | 551.9 M |
| | `-g` | 0 | 328.4 M | 161.8 M | 577.6 M |
| musl's 1,355 | none | 13 | 3,939 M | 2,138 M | 7,632 M |
| | `-Wall` | 269 | 7,211 M | 3,664 M | 7,699 M |
| | `-g` | 257 | 6,506 M | 3,409 M | 7,566 M |

The lists are #4250's (`~/buster-fast-bench/4250-claude/lists/*.A`: `-Wall` without musl's `-Wno-parentheses`),
with `-Wall` replaced by the option. A unit is one process; `--no-tape` is one run.

## Files

- `scripts/`: the generator and every script run; `run.sh` (a batch of kinds), `sweep.sh`, `sweeps.sh`,
  `round2.sh` (the sweeps), `units.sh`, `units-b.sh` (corpus), `decomp.sh`, `wrap.sh`, `ips.sh`, `annot.sh`,
  `calls.sh`, `sprof.sh`, `stli.sh`, `final.sh`, `ab-sff.sh` and `variant-sff.diff` (finding 3's variant,
  SHA-256 `cff0cab2f21cf3e7...321a0f37` unbaked, `fd8deeb1f7d7bb21...ee0ba083` baked).
- `data/`: the sweeps (`w`, `plain`, `wall`, `g`, `s`, `pic`; `*2.tsv` are kinds 231 to 350). Columns: kind, N,
  the unit's bytes, the path's instructions and cycles, `--no-tape`'s (at N), and why the path left.
- `tables/`: `w.marginal.txt` (every kind's slope and growth), `w.full-pipeline.txt` (cycles an item at N on the
  path and by `--no-tape`), and each option's slopes over `-w`'s.
- `profiles/`: `probes` (by symbol and 256-byte block), `annotate` (the hottest instructions of one symbol),
  `sqlite-profile.txt`, `sqlite-stli.txt`.
