# The assembler's operand grammar: its reach on compiler output, and two changes that didn't win (#3452)

[#3452](https://github.com/buster14a/buster/issues/3452) lists the assembler's statement and operand grammar
(`asm_instruction` and what it calls) as the route statements take when `asm_parse_vector_batch` doesn't read them.
This record counts that route's reach on real compiler output and gates two changes against main `976f6bda1` on the
9700X. Neither landed. All timings are Release builds under the lock on CPU 2.

## Reach

[`patches/asm-census.patch`](patches/asm-census.patch) (not for merging) counts, with `BUSTER_ASM_CENSUS=1`, each
statement's kind, each instruction's operand shapes and whether the batch or the grammar read it. Its classifier reads
AT&T operands, so the shapes of the Intel input mean little; the counts of statements and of batch rows hold for both.

| Input | Instructions | Read by the batch | By the grammar | Directives | Labels |
| --- | ---: | ---: | ---: | ---: | ---: |
| sqlite3.c by gcc `-O2 -S` (AT&T) | 209,086 | 0 | 209,086 | 64,608 | 30,631 |
| sqlite3.c by clang `-O2 -S -masm=intel` | 250,987 | about 40% | about 60% | 54,337 | 34,825 |
| Lua 5.4.8's lvm.c by clang `-O2 -S` (AT&T) | 5,498 | 0 | 5,498 | 914 | 740 |

The batch reads Intel statements of registers and immediates only, so every AT&T instruction goes through the grammar.
The AT&T shapes of sqlite3 by gcc ([`census/sqlite3-gcc.census`](census/sqlite3-gcc.census); `R` a register, `I` an
immediate, `S` a symbol, `M` a memory operand by its parts: `d` displacement, `b` base, `i` index, `s` scale):

| Shape | Instructions | Share |
| --- | ---: | ---: |
| `R,R` | 48,959 | 23.4% |
| `S` (calls and branches) | 43,798 | 20.9% |
| `Mdb,R` | 34,193 | 16.4% |
| `I,R` | 20,000 | 9.6% |
| `R,Mdb` | 14,114 | 6.8% |
| `R` | 13,591 | 6.5% |
| `I,Mdb` | 8,939 | 4.3% |
| `Mb,R` | 5,542 | 2.7% |
| none | 3,167 | 1.5% |
| `Mrip,R` | 3,125 | 1.5% |
| the other 30 shapes | 13,658 | 6.5% |

Registers and immediates alone are 41% of the instructions; a base register, with or without a displacement, beside them, another 31%;
a symbol alone, 21%.

## AT&T rows in the batch: loses

[`patches/att.patch`](patches/att.patch) (an earlier session's, rebased) adds AT&T rows of registers and immediates to
`asm_parse_vector_batch`. `benchmark-assembler`, five rounds, medians ([`scripts/at.sh`](scripts/at.sh),
[`at/table.md`](at/table.md), [`at/gate.txt`](at/gate.txt)): from 16 functions parse time is 1.00 to 1.09 of main's on
every workload (`att` 1.02 to 1.04, `mixed` 1.05 to 1.08, `registers` 1.07 to 1.09, `simd` 1.00 to 1.03), and the whole
run 1.00 to 1.04; below that a phase is a few microseconds, which the benchmark prints to one. The rows that the batch reads are then matched again by `x86_match` as the grammar's
are, so the batch saves only the operand reads, and the classification of every statement costs more than that.

## The alias compare, operands in place, one compare for the shifts: a tie

A profile of main on `--workload att` ([`at/am-report.txt`](at/am-report.txt)) put `asm_instruction` at 24.5% of the
run, with its mnemonic alias scan (68 `memcmp`s) and the copy that reverses AT&T operands as its hottest lines.
[`patches/asm-a.patch`](patches/asm-a.patch) compares the mnemonic's word with the aliases eight at a time, reads AT&T
operands into the request's order, and names the shifts by one compare. Five rounds, the turn order alternating
([`scripts/at2.sh`](scripts/at2.sh), [`at2/table.md`](at2/table.md), [`at2/gate.txt`](at2/gate.txt)):

| Input | Parse ms, main | Change | Change / main | Total ms, main | Change | Change / main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `att`, 2,048 functions | 11.032 | 10.789 | 0.978 | 21.073 | 20.886 | 0.991 |
| `mixed`, 2,048 | 6.897 | 6.815 | 0.988 | 17.075 | 16.976 | 0.994 |
| `registers`, 2,048 | 3.603 | 3.592 | 0.997 | 12.050 | 12.014 | 0.997 |
| `simd`, 2,048 | 10.200 | 10.125 | 0.993 | 19.303 | 19.050 | 0.987 |
| sqlite3 by gcc | 42.435 | 42.704 | 1.006 | 115.991 | 115.810 | 0.998 |
| sqlite3 by clang, Intel | 44.516 | 44.516 | 1.000 | 116.572 | 116.461 | 0.999 |
| lvm.c by clang | 0.894 | 0.898 | 1.004 | 1.708 | 1.705 | 0.998 |

From 16 functions parse time is 0.97 to 1.04 of main's, and 1.000 to 1.006 on the real inputs: no result
either way, so it didn't land. The profile's lines were skid: the samples a line took did not go away with the line
([`at2/ab-lines.txt`](at2/ab-lines.txt), [`at2/ab-report.txt`](at2/ab-report.txt)).

## What the profile of a real input says

Main on sqlite3 by gcc ([`at2/am-report.txt`](at2/am-report.txt)): `asm_assemble` itself 36.9% (the layout's
relaxation rounds, [#3429](https://github.com/buster14a/buster/issues/3429)), `asm_instruction` 11.5%,
`instruction_is_valid` 6.9%, `asm_parse_source` 5.7%, `x86_match` 5.0%, `asm_expression_mode` 4.1%,
`asm_find_section_variant` 3.8%, `memcmp` and `strlen` 5.1% together. The grammar is a tenth of the run on the input
where it reads every instruction; no single line of it is the cost.

[`compilers.sha256`](compilers.sha256): `am` is main `976f6bda1`, `aa` main with `att.patch`, `ab` main with
`asm-a.patch` ([`scripts/mka.sh`](scripts/mka.sh) builds each).
