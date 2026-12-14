# An X-macro list's names pasted, and its plan's markers (the RAD Debugger's units on the 9700X)

buster#3743's sixteenth round, on the fifteenth's tree (`dr1`:
[`dr1-full.patch`](../tape-rad-define-runs-3743-2026-12-02/scripts/dr1-full.patch) on main fd2663b8f). Release builds
for `znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## An entry's cost

The engine reads an X-macro list's entry, `X(AL, 1, rax, 0, 1)`, through `front_engine_plan` (its arguments) and
`front_plan_use_list` (the plan's tokens with the arguments and the pastes): gdb counted the calls in whole compiles
([`hits.py`](scripts/hits.py)): `lnk.c` 4,855 of `front_engine_plan` and 6,612 of `front_paste`, `raddbg_main.c` 8,264
and 10,919, `radbin_main.c` 5,867 and 8,177, `metagen_main.c` 906 and 3,483. A unit like `CV_Reg_X64_XList`, 700
entries used twice with a pasting X ([`xlist-program.c`](scripts/xlist-program.c)'s REGS part as a list of 700,
[`count_x.py`](scripts/count_x.py)), single-stepped from one entry to the next:

| | instructions an entry |
| --- | ---: |
| `dr1` | 1,409-1,419 |
| two names pasted from the identifier table (`front_paste_names`) | 1,250-1,260 |
| and the arguments read by masks: two gathers of the tokens' kinds and data, one of the names' macros | 1,043-1,053 |
| and the list plan's markers by masks, its tokens copied as runs (`xl`) | 1,011-1,021 |
| `xl` with the kinds picked out of three loads by two permutes, the names' macros one by one (`xlp`) | 1,065-1,075 |
| `xl` without the masked arguments (`xlns`, this change) | 1,218-1,228 |

([local/trace-xlf.txt](local/trace-xlf.txt) is the last's trace.)

## Cycles

- [`measure-xl.sh`](scripts/measure-xl.sh), [sweep-xl](9700x/sweep-xl/summary.txt): `xl` against `dr1`, the five
  units -0.24% user cycles (567.14 M for 568.53 M), `raddbg_main.c` -0.07% for 0.49% fewer instructions.
- [`measure-xlns.sh`](scripts/measure-xlns.sh), [sweep-xlns](9700x/sweep-xlns/summary.txt): `dr1`, `xlns` and `xl`
  together; `xlns` the fastest of the three in every unit but `raddbg_main.c` (within 0.1% there).
- [`measure-xlp.sh`](scripts/measure-xlp.sh), [sweep-xlp](9700x/sweep-xlp/summary.txt): `xlp` against `xlns`, no
  faster anywhere (`lnk.c` +0.48%, `radbin_main.c` +0.20%).

The masked readings take fewer instructions and more cycles; the token loop's branches predict, and the entry's
later steps wait on the gathers' or the permutes' results. `xlns` against `dr1`:

| unit | user cycles before | after | | instructions before | after | |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.96 M | 44.61 M | -0.78% | 135.790 M | 135.017 M | -0.57% |
| `raddbg_server_main.c` | 50.70 M | 50.45 M | -0.49% | 150.339 M | 149.550 M | -0.52% |
| `radbin_main.c` | 80.54 M | 80.01 M | -0.66% | 243.703 M | 240.358 M | -1.37% |
| `lnk.c` | 98.37 M | 97.89 M | -0.49% | 280.217 M | 277.971 M | -0.80% |
| `raddbg_main.c` | 293.98 M | 293.63 M | -0.12% | 1,080.690 M | 1,076.002 M | -0.43% |
| the five | 568.55 M | 566.59 M | -0.34% | | | |
| Zydis alone | 81.59 M | 81.51 M | -0.10% | 383.418 M | 383.360 M | -0.02% |
| `sqlite3.c` | 67.56 M | 67.36 M | -0.30% | 165.117 M | 164.507 M | -0.37% |

The five units' time: 117.24 ms to 116.87 ms. Every unit's object is one hash from all three builds but `lnk.c`'s,
which prints `__TIME__`: each build wrote both of its two hashes ([objects](9700x/sweep-xlns/objects.txt)).
[`xlf-full.patch`](scripts/xlf-full.patch) is `xlns` without its unreachable masked block
([`xlns-full.patch`](scripts/xlns-full.patch) guards it with `F->trial`, which is false wherever it stands).

## Tests

- **test-tape**: the program "X-macro lists the engine reads, and names pasted" ([`xlist-program.c`](scripts/xlist-program.c),
  clang 23.1: -167894978 at -O0, at -O2 with -fwrapv and under UBSan).
- **Fuzzing** against `dr1`'s compiler, with `-w` and without ([local](local/)): [`lists_fuzz.py`](../tape-rad-engine-3743-2026-12-02/scripts/lists_fuzz.py)
  seeds 111-112 (`xl` before its program's last change), 121-122 (`xl`), 131-132 (`xlp`), 141-142 (this change), 2,000
  units each; [`invoke_fuzz.py`](../tape-rad-plans-3743-2026-12-02/scripts/invoke_fuzz.py) seeds 113, 123, 143, 1,500
  each; [`lazy_fuzz2.py`](../tape-rad-define-runs-3743-2026-12-02/scripts/lazy_fuzz2.py) seed 114, 2,000. None differ.
- **Faults** planted one at a time ([local](local/)): X3 (the right name copied at the left's length) and X4 (a made
  token dropped from the copy), in this change, each fail test-tape; X1 (an argument's start one token late), X2 (the
  names' macros not checked) and X5 (the entry's end taken from the last `)` of the 16 tokens), in the masked reading,
  each failed too, X5 only once the program's X had tokens after its last parameter (with `((a) * (b))` the `)` taken
  into the argument stood where the X's own would have, and the tokens were the same).
