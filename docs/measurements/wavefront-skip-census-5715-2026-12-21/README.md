# C3 skip census: 34 lowerer skip arms over the corpora (#5715)

Part of [buster#5715](https://github.com/buster14a/buster/issues/5715) and
[buster#4961](https://github.com/buster14a/buster/issues/4961). **Counts only: no timing and no performance claim.**
The trace build (`buster-wf`, `BUSTER_WF_ENABLE_TRACE=1`) counts every token consumed by the lowerer's skipping
arms; the production `buster-wf-cc` compiles the instrumentation out and its object is byte-identical to the base
(`wf_cc.o` sha256 `a04c98…` at `aaa9004fb` and at head `dd9d92a37`).

## Question and answer

**Question (C3).** How many tokens do the corpora's skipping arms consume, by arm?

**Answer.** The four frozen-header/self-contained corpora consume 582,333 skip tokens (67,840 hits)
across 8 nonzero arms of the 34 named arms; the remaining 26 arms take zero tokens in all four:

| corpus | units | skip tokens | hits | nonzero arms |
| --- | ---: | ---: | ---: | --- |
| SQLite 3.53.2 `sqlite3.c` | 1 | 68,666 | 10,247 | `file_extension`, `stmt_semi`, `stmt_assert_void0`, `local_typedef_stall`, `attr_tok`, `asm_tok` |
| Lua 5.4.8 | 33 | 79,721 | 9,130 | `file_extension`, `stmt_semi`, `extension_tok`, `attr_tok`, `asm_tok` |
| musl 1.2.5 | 1,336 | 367,646 | 42,257 | `file_typedef_stall`, `stmt_semi`, `attr_tok`, `asm_tok` |
| c-testsuite | 220 | 66,300 | 6,206 | `file_extension`, `stmt_semi`, `attr_tok`, `asm_tok` |
| **four gated corpora** | 1,590 | **582,333** | **67,840** | 8 |
| RAD `raddbg_main.c` (host headers, not gated) | 1 | 123,724 | 10,666 | `file_extension`, `file_static_assert`, `file_pragma_pack`, `stmt_semi`, `stmt_static_assert`, `stmt_pragma_pack`, `extension_tok`, `attr_tok`, `asm_tok` |

The largest count is `attr_tok` (attribute/alignas sequences consumed by `wf_skip_attr_cold`, mostly from the frozen
system headers); `asm_tok` (GNU asm symbol-rename syntax consumed by `wf_parse_asm_rename_cold`, also mostly in
headers) and SQLite's `stmt_assert_void0` (48,330 = 5,370 copies of the exact 9-token `((void)(0));` assert
expansion) are the next largest. The gate's totals include the frozen headers' expanded tokens, so header-free corpus
counts are smaller; all four reviewed lists were generated from these exact gate conditions and pinned headers.

## Counts by arm

Tokens per arm, from `results/*.tsv` (`arm<TAB>tokens<TAB>hits`); asterisk marks the supplementary RAD run whose
host/GUI headers are not pinned by `fetch-wavefront.sh`:

| arm | SQLite | Lua | musl | c-testsuite | RAD* |
| --- | ---: | ---: | ---: | ---: | ---: |
| `file_semi` | 0 | 0 | 0 | 0 | 0 |
| `file_extension` | 35 | 146 | 0 | 37 | 36 |
| `file_static_assert` | 0 | 0 | 0 | 0 | 1765 |
| `file_pragma_pack` | 0 | 0 | 0 | 0 | 30 |
| `file_bad_type` | 0 | 0 | 0 | 0 | 0 |
| `file_unparsed_decl` | 0 | 0 | 0 | 0 | 0 |
| `file_decl_tail` | 0 | 0 | 0 | 0 | 0 |
| `file_typedef_stall` | 0 | 0 | 897 | 0 | 0 |
| `stmt_semi` | 2560 | 697 | 280 | 7 | 1035 |
| `stmt_assert_void0` | 48330 | 0 | 0 | 0 | 0 |
| `stmt_extension` | 0 | 0 | 0 | 0 | 0 |
| `stmt_static_assert` | 0 | 0 | 0 | 0 | 58 |
| `stmt_pragma_pack` | 0 | 0 | 0 | 0 | 12 |
| `stmt_expr_stall` | 0 | 0 | 0 | 0 | 0 |
| `local_bad_type` | 0 | 0 | 0 | 0 | 0 |
| `local_decl_stall` | 0 | 0 | 0 | 0 | 0 |
| `local_typedef_stall` | 23 | 0 | 0 | 0 | 0 |
| `struct_semi` | 0 | 0 | 0 | 0 | 0 |
| `struct_bad_type` | 0 | 0 | 0 | 0 | 0 |
| `struct_member_stall` | 0 | 0 | 0 | 0 | 0 |
| `struct_nested_stall` | 0 | 0 | 0 | 0 | 0 |
| `enum_stall` | 0 | 0 | 0 | 0 | 0 |
| `param_bad_type` | 0 | 0 | 0 | 0 | 0 |
| `param_stall` | 0 | 0 | 0 | 0 | 0 |
| `kr_param_stall` | 0 | 0 | 0 | 0 | 0 |
| `call_arg_stall` | 0 | 0 | 0 | 0 | 0 |
| `extension_tok` | 0 | 2 | 0 | 0 | 1089 |
| `attr_tok` | 17493 | 77406 | 365905 | 64386 | 119575 |
| `asm_tok` | 225 | 1470 | 564 | 1870 | 124 |
| `init_excess_array` | 0 | 0 | 0 | 0 | 0 |
| `init_excess_struct` | 0 | 0 | 0 | 0 | 0 |
| `init_excess_scalar` | 0 | 0 | 0 | 0 | 0 |
| `init_local_stall` | 0 | 0 | 0 | 0 | 0 |
| `init_global_stall` | 0 | 0 | 0 | 0 | 0 |

Full per-arm reports are in `results/sqlite.log`, `results/lua.log`, `results/musl.log`, `results/ctest.log` and
`results/rad.host.log`; the committed reviewed lists are in buster `tests/wavefront/skip_census/` at `dd9d92a37`.
`results/reviewed-decisions.tsv` is the same arm/decision/reason review shared by the four lists.

## Reviewed list and decisions

The reviewed files are `arm<TAB>tokens<TAB>decision<TAB>reason` with all 34 arms once, including zero-count arms.
Decisions:

### `inert` (10 arms)

Code or syntax that intentionally emits nothing and has no semantic effect; keeping the count records accepted
GNU/Clang spelling rather than a silent drop.

- `file_semi`: bare file-scope ';' accepted as an empty declaration like clang; emits nothing
- `file_extension`: GNU __extension__ marker at file scope; no semantics or code
- `stmt_semi`: empty statement ';' in a body emits nothing
- `stmt_assert_void0`: exact 9-token ((void)(0)); assert expansion is side-effect-free and emits nothing
- `stmt_extension`: statement-level GNU __extension__ marker emits nothing
- `struct_semi`: extra ';' in a struct or union body accepted like clang; no layout or code
- `extension_tok`: GNU __extension__ prefix inside declarations and expressions; no code effect
- `init_excess_array`: excess braced array initializer elements skipped like clang; values past the array are discarded
- `init_excess_struct`: excess braced struct initializer elements skipped like clang; values past the fields are discarded
- `init_excess_scalar`: excess braced scalar values skipped like clang; values past the first are discarded

### `handled` (6 arms)

Tokens consumed by a handler that applies state, evaluates a compile-time check or records symbol metadata; they
are counted for review coverage, not because the tokens vanish.

- `file_static_assert`: file-scope _Static_assert is evaluated by wf_static_assert_cold and emits no code
- `file_pragma_pack`: #pragma pack updates alignment state through wf_apply_pragma_pack and emits no code
- `stmt_static_assert`: block-scope _Static_assert is evaluated and emits no code
- `stmt_pragma_pack`: block-scope #pragma pack updates alignment state and emits no code
- `attr_tok`: attribute/alignas sequence consumed by wf_skip_attr_cold; known attributes are applied or refused, advisory ones ignored
- `asm_tok`: GNU asm rename sequence consumed by wf_parse_asm_rename_cold; sets the symbol's asm name or fails

### `fix` (2 arms, nonzero on valid C; parser work, not refusals)

These are valid C constructs that the current lowerer steps over token by token. Turning them into refusals would
reject musl and SQLite, so Step 1 must parse them instead:

- `file_typedef_stall`: valid parenthesized function typedef such as musl's (cookie_read_function_t) steps one token at a time; parse it, do not refuse
- `local_typedef_stall`: valid local function-pointer typedef steps one token at a time; parse it, do not refuse

`file_typedef_stall` is musl's `typedef ssize_t (cookie_read_function_t)(void *, char *, size_t)` form (the
parenthesized function typedef repeats in the frozen headers); `local_typedef_stall` is SQLite's local
function-pointer typedef form.

### `refuse` (16 arms, zero on every corpus — the first refusals to write)

All 16 arms currently skip one token (or skip to a declaration's semicolon) to keep a parser loop moving instead of
failing. They consume zero tokens in the four gated corpora and in RAD, so converting them to hard diagnostics is
the first refusal step that does not reject current corpus inputs. In priority order:

**Step 1a: type-parse failures and unparsed top-level declarations (6 arms)**

- `file_bad_type`: file-scope declaration type parse failure skips a token; must fail with a diagnostic
- `file_unparsed_decl`: file-scope declarator not starting with an identifier skipped to ';'; must fail
- `file_decl_tail`: failed declarator after comma skips to ';' and stops the list; must fail
- `local_bad_type`: local declaration type parse failure skips a token; must fail
- `struct_bad_type`: struct member type parse failure skips a token; must fail
- `param_bad_type`: function parameter type parse failure skips a token; must fail

**Step 1b: no-progress/stall guards (10 arms)**

- `stmt_expr_stall`: expression statement consumed no token and skipped one; must fail
- `local_decl_stall`: local declarator loop made no progress and skipped a token; must fail
- `struct_member_stall`: struct member loop made no progress and skipped a token; must fail
- `struct_nested_stall`: nested struct member loop made no progress and skipped a token; must fail
- `enum_stall`: enum list loop made no progress and skipped a token; must fail
- `param_stall`: function parameter loop made no progress and skipped a token; must fail
- `kr_param_stall`: K&R parameter list loop made no progress and skipped a token; must fail
- `call_arg_stall`: call argument evaluation consumed no token and skipped one; must fail
- `init_local_stall`: local initializer loop made no progress and skipped a token; must fail
- `init_global_stall`: global initializer loop made no progress and skipped a token; must fail

Until Step 1 turns them into diagnostics, the reviewed lists pin every one at zero; the skip gate fails if any
corpus starts taking tokens there, so a new unhandled input cannot hide behind them.

## What the gate enforces

`tools/wavefront/wf_gates.c` has a tenth gate, `skip` (`--only skip`), run by default with the other gates:

- It runs trace `buster-wf --census --census-skip-expect` on SQLite (1 unit), Lua (33), c-testsuite (220) and musl
  (1,336 unique basenames), using the frozen `corpus/headers/usr/lib/clang/23/include` and
  `corpus/headers/usr/include` for the first three and the corpus's musl include dirs for musl.
- Every reviewed list must contain all 34 arms exactly once, valid decisions and reasons, and exact token counts;
  `--census-skip-expect` rejects unknown, duplicate, missing, malformed or changed arms and exits nonzero.
- `--census` section 11 prints totals and nonzero arms; `--census-skip-tsv` writes the arm/tokens/hits TSV;
  `--census-json` embeds `skip_census` tokens and hits; `--test` runs `wf_test_census_skip` (counts plus mutation
  checks for wrong count, missing arm, duplicate arm, unknown arm, unknown decision and empty reason).
- The RAD Debugger is not a gate input: `fetch-wavefront.sh` pins its source tree but not its system/GUI headers
  (glibc, freetype2, libpng, X11/GL), which differ between hosts. Its `results/rad.host.tsv` is a record observation
  from the host below; freeze those headers in the wavefront input bundle before adding a `rad.tsv` list.

## Method and reproduction

Source commit `dd9d92a37376298bb19234afb1830719a2aad553` on branch `opencode-deepseek-max/5715-skip-census` (PR #5799).
Trace driver built with `clang -O3 -march=native -fno-strict-aliasing -Wall -Wextra -Werror -Isrc
tools/wavefront/wf_driver.c -o buster-wf-final -lm`, sha256 `817f5448…`; production parity checked by compiling
`tools/wavefront/wf_cc.c` at `aaa9004fb` and at `dd9d92a37` with `clang -O3 -march=native -fno-strict-aliasing
-Wall -Wextra -Werror -Isrc -c` (both `wf_cc.o` sha256 `a04c9838…`).

Commands (the four gated corpora):

```sh
scripts/run.sh /path/to/buster-wf /path/to/buster-corpus /path/to/c-testsuite/tests/single-exec \
    /path/to/lua-5.4.8/src results
scripts/rad.sh /path/to/buster-wf /path/to/raddebugger results
./build/wf_gates --only skip --arch vector --inputs /path/to/wavefront-inputs
```

Host: AMD Ryzen 9 7940HS (Zen 4), CachyOS Linux 7.3.10-1-cachyos, clang 23.1.7, glibc
2.44+r95+ga19add984c22-2, freetype2 2.15.0-1.1, libpng 1.6.59-1.1. The four gated counts depend only on the pinned
corpora and frozen headers (the harness's counts are semantic token counts, not timings); RAD uses the listed host
headers. Corpus: frozen `preprocessor-391e729af658`; c-testsuite `5c7275656d751de0e68b2d340a95b5681858ed07`; Lua
5.4.8; RAD `5b0d5f67a46af5fffa52322e95a116dabf393103`.

## Limits

- Counts are tokens, not cycles; the JSON skip census records tokens and calls (hits), not time.
- The lowerer has 34 named skipping arms; an uninstrumented silent `p += 1` remains possible until the Step 1
  refusal work and later accounting checks cover every path. The gate catches any new arm/count added to the 34.
- Four gated corpora use frozen headers; RAD is supplementary because its headers are host-dependent (above).
- The two `fix` arms remain silent skips on valid C until their parser work lands; they are recorded, not refused.

## Files

- `scripts/run.sh`: four gated corpora -> `results/{sqlite,lua,musl,ctest}.{tsv,log}`.
- `scripts/rad.sh`: supplementary RAD run -> `results/rad.host.{tsv,log}`.
- `results/*.tsv`: arm/tokens/hits per corpus (`--census-skip-tsv`); `results/*.log`: `--census` reports.
- `results/summary.txt`, `results/env.txt`, `results/reviewed-decisions.tsv`.
- buster `tests/wavefront/skip_census/*.tsv` at `dd9d92a37`: committed reviewed lists; `tools/wavefront/wf_gates.c`
  gate `skip`; `tools/wavefront/wf_driver.c` section 11/TSV/JSON/expect checks.
