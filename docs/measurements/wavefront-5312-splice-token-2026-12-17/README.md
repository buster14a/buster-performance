# Wavefront: splices that cut a token (buster#5312, #5308; PR buster#5360)

Record for buster PR #5360. Host: Ryzen 7 9700X (`benchpress`).

- Every run went under `~/buster-fast-bench/exclusive.sh`, one hold per run, pinned to CPU 2.
- Both arms were built the same way in a cloud container: Ubuntu clang 23.1.8, `-O3 -march=znver5`, with the build
  lines of buster's `docs/commands/wavefront.md` (`build.sh` does not build the wavefront drivers).
- Corpora: `/var/lib/buster-9700x/corpora/preprocessor-391e729af658` for SQLite and musl, and
  `~/buster-fast-bench/4961-fable52/corpora` for c-testsuite, Lua 5.4.8 and RAD.

## Final version: head `95b26213` on main `a00a9e09` (`final5/`)

- **base**: `main` at `a00a9e09`, the PR's exact merge base.
- **head**: PR commit `95b26213`. `round5.sh` clones base and applies the PR's patch with `git am`, then checks it
  (`round5.log` shows `f5c6dc4be` on `a00a9e093`). Binary sha256 sums are at the top of `round5.log`.

### Wall time

`wf_bench --pair`, cold production driver (`buster-wf-cc`) linked after `wf_pad.c`. Each cell is head's
after-itself median over base's:

| Workload | pad 64 | pad 1040 | pad 2112 |
| --- | --- | --- | --- |
| `sqlite3.c` (41 rounds) | 0.9994 | 1.0011 | 0.9820 |
| RAD `raddbg_main.c` (21) | 0.9951 | 0.9946 | 0.9847 |
| Lua, 33-unit batch (31) | 0.9954 | 0.9933 | 0.9781 |
| musl batch (15) | 0.9998 | 0.9897 | 0.9887 |

On `sqlite3.c`, head reads 8.502 to 8.531 ms across the three placements and base reads 8.506 to 8.671 ms. Every
difference is inside base's own placement spread, and none favours base by more than 0.11%.

### Stage counters

`buster-wf --perf-stages`, two interleaved runs each, millions:

| | LEX instructions | LEX cycles | INTERN instructions (untouched) |
| --- | --- | --- | --- |
| `sqlite3.c` base | 19.314 | 9.769, 9.768 | 10.659 |
| `sqlite3.c` head | 19.326 (+0.06%) | 9.835, 9.790 | 10.659 |
| `raddbg_main.c` base | 67.361 | 25.798, 26.163 | 66.723 |
| `raddbg_main.c` head | 67.418 (+0.08%) | 26.111, 25.999 | 66.723 |

On `raddbg_main.c`, the LEX cycle ranges overlap. On `sqlite3.c`, head runs +0.2% and +0.7%. The instruction
increase is exact: +12 K and +57 K, which is 0.01% of each compile.

### Objects and gates

- `objcmp.sh`: `sqlite3.c`, `shell.c`, c-testsuite (220), Lua (33), musl (1,355) and RAD (5, with `wf_gates`' flags),
  compiled by both production drivers. All 1,615 objects are byte-identical.
- `wf_gates --only G`, built from the patched tree, passes self, tile, ctest, sqlite, lua, musl, rad and san
  (`gate-*.log`).

### Decision on counters

Wall differences are under the placement spread, so the decision rests on the counters, with INTERN as the
control. INTERN's code and instruction counts are identical in both arms, yet on `sqlite3.c` it reads 1.6% higher for
head (3.731 and 3.753 M cycles against 3.786 and 3.817). In the same runs, LEX reads only 0.45% higher. The
between-arm noise in a stage that did not change is therefore larger than LEX's difference. That difference is not
a regression beyond noise.

## After the rebase over #5354: head `5e309503` on main `e994f006` (`final6/`)

`main` gained #5354, a change to `c_wavefront_lower.c` only. In both binaries, the hot front end's offsets in the page
are the same as `main`'s. `round6.sh` reran the objects and the `sqlite3.c` pairs against the new merge base:

- Objects: 1,615 of 1,615 byte-identical.
- `sqlite3.c` (41 rounds): head over `main`'s after-itself median is 1.0021 at pad 64, 1.0023 at pad 1040 and
  0.9997 at pad 2112.

Taken with round 5's 0.9994, 1.0011 and 0.9820 for the same binary pair, these stay within the same noise.

## How `wf_lex_tile` was moved back into its slot (`final-f6cce776/`)

The previous head, `f6cce776` on `0cbcdf35`, kept `sqlite3.c` 0.3% to 0.7% slower at every placement
(`final.log`, `pairs2.log`), while LEX cycles matched. The cause was that `wf_lex_tile` had grown from 0x320 to
0x3d2 bytes:

- `wf_lex_tile` is 64-byte aligned and sits ahead of `wf_intern_tile` and `wf_lex_tile_core` in the hot front end.
- Its growth moved both functions 0xC0 bytes within their 4 KiB page.
- `wf_pad` moves the hot front end only in whole pages, so all three placements shared that shift.

`pairs3.sh` gave base 192 more pad bytes to match head's offset. Its ratios were 0.9998, 0.9870 and 1.0129, which
showed only that offset changes are worth ±1.3% here.

`95b26213` moves the tile-end and zero-progress logic into `wf_lex_tile_end_cold`, so `wf_lex_tile` is 0x340 bytes.
Every function from `wf_lex_tile` onward now sits at main's offset in the page in both `buster-wf-cc` and `buster-wf`.

## Earlier rounds (base `78f62761`)

Kept for history:

- **head2**: the hooks' final form, before the `wf_lex_tile` fix (`round2.*`, `round3.*`). Its wall ratios were
  0.994 to 1.004.
- **head**: the first version (`bench.*`, `stages.*`, `vrad.*`). It cost +0.07 M LEX instructions on `sqlite3.c`
  and +0.26 M on `raddbg_main.c`. `vrad.sh` reverts one hunk group at a time (`revert.py`). The cost was spread over
  every hook, 14 K to 70 K each, and reverting all of them gives `main`'s count exactly. Three changes went into
  later versions:
  - `wf_lex_tile` tests for a splice only when the tile is full.
  - The flat `#if` evaluator calls its splice check only for a splice after a byte that is not a blank.
  - Character constants moved out of `wf_consume_special_rare` into `wf_lex_char_warm`.

`gates.log` and `gate-*.log` at the top level are the first version's eight passing gates. `round3.log`'s gate run
is void: its clone took a newer `main` where the patch did not apply.

On benchpress, `main`'s driver-options fixture (#5324) failed the self gate until #5370. That fixture compared the
clang resource directory by path.

An earlier round at `ee862e14` is in `../wavefront-5326-splice-token-2026-12-17`.
