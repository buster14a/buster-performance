# Numbers converted eight at a time (the RAD Debugger's units on the 9700X)

buster#3743's twenty-second round, on round 21's tree (`fast4`: main 539c558f8 with
[`fast4-src.patch`](../tape-rad-lexer-3743-2026-12-02/scripts/fast4-src.patch), the code of #3958). Release builds for
`znver5`, timed under the 9700X's lock on CPU 2, five rounds at each of eight placements
([`bp-ab2.sh`](../tape-rad-plans-3743-2026-12-02/scripts/bp-ab2.sh); `bp-shifts.sh`, `bp-build.sh` and `ab-sweep.py`
in [tape-rad-directives](../tape-rad-directives-3743-2026-12-02/scripts/)).

## The cost

[Round 21's census](../tape-rad-lexer-3743-2026-12-02/local/census/) has `raddbg_main.c`'s 1,467,827 numbers:
1,355,854 are `0x` and eight digits or fewer, 1,300,700 of them four bytes long (`0x0b`, the embedded files of
`raddbg.meta.h`). Main's number loop (its annotate in
[round 21's record](../tape-rad-lexer-3743-2026-12-02/9700x/annotlex-raddbg_main/)) made the decimal test first
(front_decimal's shifts and multiplications, about 25 instructions), and where it failed called `front_lex_number`,
which tested for `0x` and called `front_hex_int`: some 70 instructions an int. The number region and
`front_lex_number` were about 5% of the unit's user cycles.

## The change

`front_lex_numbers` ([`num2-src.patch`](scripts/num2-src.patch), the pull request's; on `fast4`): a call's numbers eight
at a time. One gather reads each one's first eight bytes; each lane makes the value both ways, a decimal int of eight
digits or fewer as `front_decimal` does (its bytes all digits, the first no `0` unless alone), and `0x` or `0X` with one
to six digits (what eight bytes hold) as `front_hex_int` does, nibbles paired into bytes by `vpmaddubsw` and bytes into
words by `vpmaddwd`. A lane that is neither (a suffix, a floating constant, an octal int, a longer number) is
`front_lex_number`'s. In its assembly, about 85 instructions a group of eight and 9 a number to write its kind and data:
some 20 a number. A call of the lexer with fewer than eight numbers converts them one at a time as before.

## The sweeps

The first form ([`num1-src.patch`](scripts/num1-src.patch), every call's numbers by the vector way) against `fast4`
([`measure-num1.sh`](scripts/measure-num1.sh), [summary](9700x/sweep-num1/summary.txt)): `raddbg_main.c` -2.26%, the five
-0.93%, but the four smaller units +0.13 to +0.49% (their instructions within 0.1%): a directive's line with one number
in it waited on a group's gather. The pull request's form keeps those calls one number at a time
([`measure-num2.sh`](scripts/measure-num2.sh), [summary](9700x/sweep-num2/summary.txt)):

| unit | `fast4` | `num2` | | instructions |
| --- | ---: | ---: | ---: | ---: |
| `metagen_main.c` | 44.59 M | 44.64 M | +0.11% | +0.01% |
| `raddbg_server_main.c` | 50.62 M | 50.52 M | -0.20% | -0.00% |
| `radbin_main.c` | 78.96 M | 78.88 M | -0.10% | -0.10% |
| `lnk.c` | 97.32 M | 97.23 M | -0.09% | -0.07% |
| `raddbg_main.c` | 285.11 M | 277.36 M | -2.72% | -8.52% |
| the five | 633.21 M | 624.87 M | -1.32% | |
| Zydis alone | 76.61 M | 76.24 M | -0.48% | -1.42% |
| `sqlite3.c` | 66.61 M | 66.62 M | +0.02% | -0.25% |

(user cycles.) Every unit's object is one hash from both builds of each sweep
([num1](9700x/sweep-num1/objects.txt), [num2](9700x/sweep-num2/objects.txt)).

## Tests

- **Objects** (Develop builds, local, round 21's [`obj-local.sh`](../tape-rad-lexer-3743-2026-12-02/scripts/obj-local.sh)):
  every RAD unit, Zydis alone and `sqlite3.c`, plain and `-g`, compile to the same bytes with main's compiler and each
  form, none leaving the path.
- **test-tape** passes ([local/test-tape-r22.log](local/test-tape-r22.log)).
- **Fuzzing** against main's compiler with round 21's lexer fuzzers ([`lex_fuzz.py`](../tape-rad-lexer-3743-2026-12-02/scripts/lex_fuzz.py),
  [`lex_fuzz2.py`](../tape-rad-lexer-3743-2026-12-02/scripts/lex_fuzz2.py): decimal and hexadecimal ints of 1 to 12
  digits, `0x` and `0X`, both cases of digits, leading zeros, octal ints, suffixes, floating constants, values past
  INT32_MAX, malformed numbers now and then, numbers in `#if` and `#define` lines), each unit's verdict, status, stderr
  and object compared, with `-w` and without: seeds 330 and 331 on the first form, 332 and 333 on the pull request's,
  1,500 units each ([local](local/)). None differ.
- **Faults** ([`plant_r22.py`](scripts/plant_r22.py), [`faults_r22.sh`](scripts/faults_r22.sh),
  [local/faults-r22.log](local/faults-r22.log)), on the first form: a letter's nibble one short (H1), an octal int taken
  as decimal (Z1), nine decimal digits taken (D9), the nibbles' pairs swapped (M1) and a hexadecimal int's last digit
  left out (I1) each fail both fuzzers at once. Taking a seventh hexadecimal digit (H2) and leaving the last lane of a
  group to `front_lex_number` (L8) change nothing: the digit test refuses the seventh digit (the eight bytes hold six),
  and `front_lex_number` makes the same value.

## The pull request's tree

CI's own step on the 9700X ([9700x/count-num2.log](9700x/count-num2.log)) reads 157,737,680 tape instructions for
`sqlite3.c` (round 21's tree 158,127,911, -0.25%), inside the band of round 21's 158,127,280.
