# Address constants in static initializers (buster#5577), 2026-12-21

Fix: [buster14a/buster#5577](https://github.com/buster14a/buster/issues/5577), branch `claude/sweet-volta-xpzhho`,
commit `586ca13cccb59b1a6fdcc6d132e66b2c869b5639` on main `6141fb52068cd058a4313f529e12efd0c45083f9`.

## Objects

Built in the cloud container (clang 23.1.8, `-O3 -march=native`), main against head:

- `sqlite3.c` (corpus pin): identical object.
- Lua 5.4.8's 33 units: 33 identical objects.
- musl `src/` (`-std=c99 -nostdinc -ffreestanding`, `src/complex` left out): every unit's object and exit status
  identical.
- RAD `raddbg_main.c`: differs, correctly. Zydis's `static const ZydisFormatter FORMATTER_ATT` (and its Intel twins)
  name themselves in their own initializers (`&FORMATTER_ATT.number_format[ZYDIS_NUMERIC_BASE_HEX][0].string_data`).
  Main referenced an undefined `FORMATTER_ATT` symbol and dropped the rest of the element, so the `"0x"`/`"h"`
  string views were never written to `.rodata`; head relocates against `.data` plus the static's offset and writes
  them. `wf_gates --arch vector` (all nine gates, RAD 8/8 official tests) passes on head.

## 9700X A/B (`ab5577.sh`, one lock hold, 11 alternating rounds, `taskset -c 2`, user+kernel)

`binaries.sha256` names the two `-O3 -march=znver5` drivers (`z5-head4` is the pushed head). Medians from
`ab-final.txt`:

| Input | instructions main | head | head/main | cycles main | head | head/main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c | 110,286,947 | 110,613,048 | 1.0030 | 54,574,926 | 53,471,456 | 0.980 |
| raddbg_main.c | 489,014,382 | 490,118,463 | 1.0023 | 176,990,623 | 176,366,996 | 0.996 |
| Lua, 33 units summed | 289,043,494 | 289,303,996 | 1.0009 | 176,381,206 | 177,639,013 | 1.007 |

Cycles are within the host's run-to-run spread. The instruction rise is the evaluator's own work on the cold
initializer path (about 1-2 thousand calls on sqlite3.c).

`ab-first-eng-in-context.txt` is the first head, which kept the engine pointer in the evaluator's context struct: that
hid the engine from interprocedural constant propagation, so clang stopped specializing the engine's callees
(`wf_init_global_struct_burst_cold` grew 892 bytes with 40% more stack accesses, `wf_lower_tile` 587) and sqlite3.c
took +1.5% instructions, raddbg +1.8%. `st5577.sh` split that: +1.02 M user instructions on sqlite3.c with the
evaluator compiled but never called, none with only the engine fields added. Passing the engine as each function's
argument leaves every other function's size unchanged.

## After merging main `5616f659c` (head `c8f4cf13a`)

Main had meanwhile merged #5578's own address-constant evaluator, which refused every #5577 case; the merge keeps
this branch's evaluator alone (it passes #5578's `init_addr.c`). sqlite3.c, Lua, musl and raddbg_main.c compile to
main's objects. `ab-after-merge.txt` (`binaries-after-merge.sha256`), medians, head/main:

| Input | instructions | cycles |
| --- | ---: | ---: |
| sqlite3.c | 1.0029 | 1.0036 |
| raddbg_main.c | 0.9952 | 1.0024 |
| Lua, 33 units | 0.9988 | 1.0005 |

## Iterative evaluator (head `d54eaf355` on main `e4ad6501d`)

`check-call-graph` refused the recursive descent, and review asked that the arm `?:` does not select stay
unevaluated; the evaluator now uses explicit stacks. `ab-iterative.txt` (`binaries-iterative.sha256`), medians,
head/main: instructions 1.0036 sqlite3.c, 0.9956 raddbg_main.c, 0.9995 Lua; cycles 1.0025, 1.0001, 1.0015.
sqlite3.c, Lua and musl objects are main's.
