# The tape path's unbound builtins and unknown attributes: a recount (#3817, list 1, 2026-12-05)

[buster#3817](https://github.com/buster14a/buster/issues/3817)'s list 1 counted, before its step 1, 168 of `tests/`'s
silent units leaving the tape path for "a builtin's name it has not bound" and 147 for "an attribute it doesn't know".
This record counts them again on `main` after step 1 (#4132), grouped by name, for the session that takes the two
families ([claim](https://github.com/buster14a/buster/issues/3817#issuecomment-7447153211)).

Everything in `census/` is buster `main` at `3866c56df05054e3baeeaccda147d3391453923c`, a Develop build
(`BUSTER_TOOLCHAIN=path ./build.sh`, the container's clang 23.1.6) in a Claude Code cloud container: counts, no
timings.

## How

`census/instrument.patch` is a local change that was never committed:

- the bail "a name that isn't declared" names the name (`: __builtin_sqrt`), and "an attribute the path doesn't
  know" names the attribute;
- `test-tape --differential --list` writes, beside each file's verdict, whether the full pipeline was silent
  (`silent`, exit 0 and no bytes) or not (`prints`), and the tape path's first reason;
- with `BUSTER_CENSUS_PRETEND=FILE` set, the upper bound below: every unbound `__builtin*`, `__atomic*`, `__sync*`,
  `__c11*` and `__scoped*` name is a builtin whose call is the `int` 0 and every unknown attribute is ignored with its
  arguments, each name logged to FILE with its unit (`pretend-names.txt`). Its objects are wrong on purpose; only
  which units the path would then write, and why the others still leave, is read.

The differential ran as the correctness row runs it (the frozen corpus's pinned predefines and headers,
`tools/ci/fetch-corpus.sh`), over `tests/` (`tests.txt`, `pretend-tests.txt`) and c-testsuite's programs at
`5c7275656d751de0e68b2d340a95b5681858ed07` (`c-testsuite.txt`). musl's 1,355 units are the comparison record's
(`compiler-comparison-2026-11-30`: the frozen corpus's Zig-vendored musl 1.2.5, `musl.units`, `musl.flags`), each by a
plain `-c` with `BUSTER_TEST_TAPE_BAILS` (`musl-census.sh`, `musl-bails.txt`). The RAD Debugger's five unity units and
its assets file are the frozen bundle's (`tape-rad-9700x-2026-12-01`), by its `compile.sh`.

## What it found (`census/summary.txt`)

| corpus | units | silent units the path writes | leave for an unbound name | for an unknown attribute |
| --- | ---: | ---: | ---: | ---: |
| `tests/` | 5,227 | 513 of 1,617 | 179 (109 names) | 169 (33 names) |
| c-testsuite | 220 | 198 of 205 | 0 | 0 |
| musl | 1,355 | 1,064 written | 0 | 0 |
| the RAD Debugger (with `-w`) | 6 | 6 | 0 | 0 |

- **Only `tests/` has either family**, and both are long tails. The unbound names: `__builtin_longjmp` 10,
  `__builtin_sqrt` 7, `__builtin_verbose_trap` 6, `__builtin_memset` and `__builtin_clear_padding` 5, then 104 names
  of 4 units or fewer. The attributes: `cleanup` 37, `overloadable` 32, `musttail` 20, `naked` 10, `swiftcall` and
  `ext_vector_type` 9, `address_space` 6, `weakref` 5, then 25 of 4 or fewer.
- **The upper bound is 142 units** (655 silent units written against 513): with every such name taken, 206 of the 348
  still leave, for a reason behind it: 74 a name in a type's constant (a builtin's call folded in a static assertion
  or an array's size), 34 a declaration that conflicts with an earlier one (31 of them `overloadable`'s), 26 a static
  assertion the pretend builtins' 0 fails, 24 a statement attribute read as a declaration's (`musttail`'s 21), 12
  inline assembly (`naked`'s 10).
- **By what the gained units need**, a unit needing every name it uses: `cleanup` alone brings 27 units (28 with one
  that also calls `__builtin_memcpy`); the library builtins (`__builtin_memcpy`, `memset`, `sqrt`, the math and the
  printf families: calls of the library's function, or what it computes) about 17; `__builtin_setjmp` with
  `__builtin_longjmp` 9; the floating classification builtins about 8; the overflow builtins 6;
  `__builtin_verbose_trap` 5; `__builtin_clear_padding` 4; the alignment builtins 4.
