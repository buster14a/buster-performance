# Floating constants in integer code (buster#6274, #6263)

Measured for [buster#6398](https://github.com/buster14a/buster/pull/6398): `c_wavefront_number.{h,c}` compute the engine's
floating constants, which came from the host's `long double`, `__float128`, `strtod` and `strtold` before. Head `b8892ecfb`
over its merge base; `8b3321996` after it changes the number gate, its test and documentation only.

- **Time** on the 9700X (`wf_bench --sweep`): [`buster-wf-cc`](cc/table.md), all eight corpora, and
  [`buster-wf-opt -O2`](opt/table.md) on `sqlite3`, `lua33` and `radbin`. Raw rows are in `cc/raw` and `opt/raw`.
- **Random constants against clang 23** (`scripts/cx.py SEED COUNT DRIVER...`, seeds 1, 4, 5 and 6): of 4,000 complex
  expressions `main` folds 446 to other bits, and of 4,000 `float` literals near the middle of two values 668. The head
  has none of either, as it is and with `-DBUSTER_WF_REAL_NATIVE=0`.
- **Objects** (`scripts/corpora.py`): 1,804 units of the RAD Debugger, SQLite, Lua, c-testsuite, musl and the value
  fixtures, with `buster-wf-cc -O0` and `buster-wf-opt -O2`. Only the two new fixtures differ from `main`'s. The forced build's
  are all the same.
- **Planted faults** (`scripts/mut.py`): `wf_number_test` finds 31 of 33 in the integer code. The other two drop a sticky
  bit in a shift that `wf_soft_pack` can't tell from the bits it keeps, so they change no result.
- **Code** (`same-code.txt`): the two new flags alone give the same files. With the whole change, eight of the existing
  functions have other instructions: `wf_parse_float_literal`, `wf_parse_int_slow_ext`, `wf_fixup_float_at_cold`,
  `wf_fixup_ppnum_start_cold`, `wf_cx_parse_imag_cold`, `wf_pp_spell_tok_cold`, `wf_float_val_cx_binop_cold` and
  `wf_init_global_raw_bytes_cold`. `same-code` lists more, because offsets into the engine and constants' numbers moved.
- **Literals that reach the new parser** rather than the exact short case: 7 in `sqlite3.c`, 74 in a RAD unit, 2,836 in
  141 of musl's units. One takes 57 to 505 ns, against 45 to 192 ns for `strtod` (cloud container, not the 9700X).
