# Wavefront: splices that cut a token (buster#5326, #5312, #5308)

Record for buster's branch `claude/wf-splice-token-5326` (commit `8c9fafdd`, one commit on `main` at `ee862e14`).
The change joins backslash-newline splices that fall inside a token, a comment opener or a directive name (C17
5.1.1.2 phase 2), by rewriting the logical line in place, and stops a lexing round that gave back every token it
lexed (a hang on `main`).

Host: Ryzen 7 9700X (`benchpress`), every run under `~/buster-fast-bench/exclusive.sh`, pinned to CPU 2.
Binaries: built in a cloud container with Ubuntu clang 23.1.8, `-O3 -march=znver5`, the build lines of
buster's `docs/commands/wavefront.md`; `base` from `main` at `ee862e14`, `head` from `8c9fafdd`. Their sha256 sums
are at the top of `perf3.log`. Corpora: `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` (SQLite, musl)
and `~/buster-fast-bench/4961-fable52/corpora` (c-testsuite, Lua 5.4.8, RAD).

## Objects (`objcmp.sh`, `objcmp2.log`)

Every gated unit compiled by both production drivers (`buster-wf-cc`), compared byte for byte:

| Corpus | Units | Identical |
| --- | --- | --- |
| SQLite `sqlite3.c`, `shell.c` | 2 | 2 |
| c-testsuite | 220 | 220 |
| Lua 5.4.8 (all but `luac.c`) | 33 | 33 |
| musl (`src/*/x86_64/*.c`, `src/*/*.c`) | 1,355 | 1,355 |
| RAD (5 unity units, `wf_gates`' flags) | 5 | 5 |

`sqlite3.c` has 581 splices, none of which joins. buster's own sources were left out: `main`'s driver does not
finish `src/buster/compiler/assembler.c` (it loops in `wf_init_global_step_cold`, unrelated to splices).

## Gates (`gates2.sh`, `gates3.log`, `gate-*.log`)

`wf_gates --only G` for each of self, tile, ctest, sqlite, lua, musl, rad and san on head, one lock hold each:
all PASS (each run also passes the build gate). The value fixtures include the new `splice_token.c` and its CRLF
copy at tile targets 16 to 80, and the san gate compiles `splice_token.c` under ASan+UBSan.

## Speed (`perf.sh`, `perf3.log`)

`buster-wf --perf-stages 5` on `sqlite3.c`, two runs per binary, interleaved (millions):

| | LEX cycles | LEX instructions | uninstrumented cycles | instructions |
| --- | --- | --- | --- | --- |
| base | 9.826, 9.783 | 19.251 | 43.187, 43.211 | 99.499 |
| head | 9.801, 9.832 | 19.321 | 43.178, 43.258 | 99.568 |

LEX takes the same cycles. It retires 0.07 M more instructions (+0.36% of LEX, +0.07% of the compile): the
lexer's core loop and `wf_warp_directive_line` are the same code as on `main`, and no new check runs on a path a
splice-free line takes. `vperf2.log` shows where an earlier head's instructions went, one hunk group reverted at a
time (`revert.py`, `vperf2.sh`): a join pre-filter inside `wf_warp_directive_line` (134 K), since removed; the flat
`#if` evaluator's refusal (44 K) and the rare-special handler's two extra register saves (20 K) remain, the rest
being changes in what clang inlines across the unity build.

`wf_bench --pair`, cold `buster-wf-cc` on `sqlite3.c`, 31 rounds, three code placements (`wf_pad.c`), head's
after-itself median over base's: 1.0007 (pad 64), 0.9990 (pad 1040), 1.0043 (pad 2112).

## The hang on `main`

`int v = 7 / 1;` repeated 64 times hangs `main`'s `buster-wf-cc` at tile targets 18, 25, 32, 39, 46, 53 and 60, and
`int v = 10\⏎;` at 19, 24, 29, 34 and 39: a round with one slot left that lexed only an integer gave it back
(`wf_lex_done`'s rewind) and lexed it again forever. Head stops such a round as at a directive; buster's
`tests/wavefront/values/tiles.c` now holds the first pattern.
