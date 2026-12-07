# The assembler's names: directives by number, one hash a name, a mnemonic's facts once (#4363, #3452)

After [#3429](https://github.com/buster14a/buster/issues/3429) the parser was most of the assembler's time: 0.69 s of
the 1.11 s that sqlite3.c by `gcc -O2 -g` took, and 43 ms of the 93 ms that sqlite3.c by `gcc -O2` takes. Its profile
was string comparison: a directive was found by comparing its name with one candidate after another, a name was hashed
for each of the two tables it is looked up in, and every instruction walked the same chain of alias, suffix and rule
comparisons for its mnemonic ([#4363](https://github.com/buster14a/buster/issues/4363),
[#3452](https://github.com/buster14a/buster/issues/3452)).

**The change**, three steps, each a patch against main `21d11ac55`
([`patches/`](patches); each patch holds the steps before it):

1. **Directives by number** ([`directives.patch`](patches/directives.patch)). `asm_directive_number` loads the
   statement's name once under a mask, compares its first eight bytes with every directive's, eight keys at a time,
   and the 32 bytes of the few candidates. `asm_directive` and `asm_cfi_directive` branch on the number.
2. **One hash a name** ([`names.patch`](patches/names.patch)). A name in an expression or a label is hashed once
   (`asm_name_hash`) for both of its lookups, whether a section has that name and which symbol it is; a plain
   section's hash is its name's own.
3. **A mnemonic's facts once a spelling** ([`mnemonics.patch`](patches/mnemonics.patch)). What `asm_instruction` asks of
   a mnemonic (the catalogue's name behind an alias, an AT&T suffix and its width, a compare's predicate, whether it
   is a branch, a shift, an exchange, LEA or x87) is kept in a table under the name's 31 bytes and its syntax, probed
   with one masked load and one 32-byte compare. sqlite3.c by gcc has 218,692 instructions of 205 spellings
   (253,704 of 175 by clang in Intel syntax). A prefix that takes the next word (`lock`, `rep`, `notrack`, `bnd`) and a
   string instruction, whose operands may name its size, are worked out each time, as before.

## The gate: main against the three steps together

Release builds on the 9700X, each turn under the lock on CPU 2, six rounds with the turn order rotating, the median of
the rounds ([`scripts/dn3.sh`](scripts/dn3.sh), [`scripts/mkn.sh`](scripts/mkn.sh) builds a tree,
[`scripts/tabulate.py`](scripts/tabulate.py)). `benchmark-assembler`'s parse phase and its total, in milliseconds, at
every workload and size and on the real inputs (raw [`final/gate.txt`](final/gate.txt): compiler, input, functions,
then lex, parse, match, layout, encode and link, object, total, CFI):

| Input | Functions | Parse ms, main | Change | Change / main | Total ms, main | Change | Change / main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| att | 1 | 0.005 | 0.004 | 0.727 | 0.010 | 0.008 | 0.800 |
| att | 4 | 0.020 | 0.012 | 0.600 | 0.035 | 0.026 | 0.754 |
| att | 16 | 0.080 | 0.045 | 0.562 | 0.132 | 0.098 | 0.742 |
| att | 64 | 0.325 | 0.180 | 0.555 | 0.536 | 0.387 | 0.722 |
| att | 256 | 1.300 | 0.718 | 0.552 | 2.144 | 1.570 | 0.732 |
| att | 1024 | 5.201 | 2.891 | 0.556 | 8.616 | 6.311 | 0.733 |
| att | 2048 | 10.914 | 6.300 | 0.577 | 19.708 | 15.025 | 0.762 |
| mixed | 1 | 0.004 | 0.003 | 0.750 | 0.008 | 0.008 | 1.000 |
| mixed | 4 | 0.013 | 0.011 | 0.846 | 0.027 | 0.025 | 0.926 |
| mixed | 16 | 0.051 | 0.042 | 0.814 | 0.102 | 0.093 | 0.917 |
| mixed | 64 | 0.201 | 0.165 | 0.823 | 0.405 | 0.369 | 0.913 |
| mixed | 256 | 0.819 | 0.649 | 0.793 | 1.652 | 1.477 | 0.894 |
| mixed | 1024 | 3.239 | 2.627 | 0.811 | 6.619 | 5.972 | 0.902 |
| mixed | 2048 | 6.899 | 5.772 | 0.837 | 15.658 | 14.610 | 0.933 |
| registers | 1 | 0.002 | 0.002 | 1.000 | 0.006 | 0.006 | 1.000 |
| registers | 4 | 0.007 | 0.006 | 0.857 | 0.020 | 0.019 | 0.950 |
| registers | 16 | 0.026 | 0.024 | 0.906 | 0.074 | 0.072 | 0.973 |
| registers | 64 | 0.107 | 0.097 | 0.907 | 0.294 | 0.287 | 0.978 |
| registers | 256 | 0.431 | 0.390 | 0.905 | 1.195 | 1.172 | 0.981 |
| registers | 1024 | 1.718 | 1.603 | 0.933 | 4.799 | 4.716 | 0.983 |
| registers | 2048 | 3.692 | 3.413 | 0.925 | 10.949 | 10.643 | 0.972 |
| simd | 1 | 0.005 | 0.005 | 1.000 | 0.009 | 0.008 | 0.889 |
| simd | 4 | 0.019 | 0.017 | 0.895 | 0.031 | 0.029 | 0.919 |
| simd | 16 | 0.075 | 0.066 | 0.873 | 0.120 | 0.111 | 0.921 |
| simd | 64 | 0.305 | 0.261 | 0.856 | 0.483 | 0.441 | 0.912 |
| simd | 256 | 1.220 | 1.039 | 0.852 | 1.947 | 1.769 | 0.909 |
| simd | 1024 | 4.888 | 4.292 | 0.878 | 7.800 | 7.233 | 0.927 |
| simd | 2048 | 10.032 | 8.636 | 0.861 | 17.332 | 15.964 | 0.921 |
| lvm-clang | (input) | 0.890 | 0.535 | 0.601 | 1.515 | 1.161 | 0.766 |
| sqlite3-clang-intel | (input) | 45.709 | 34.990 | 0.765 | 99.003 | 89.445 | 0.903 |
| sqlite3-gcc | (input) | 42.966 | 26.470 | 0.616 | 92.922 | 76.773 | 0.826 |

The change is at least as fast as main at every size; the rows of one function read the same to the microsecond where
they tie.

sqlite3.c by `gcc -O2 -g` (47.6 MB, which the benchmark's arena doesn't hold), a whole `assemble --timing`, six rounds
([`final/debug.txt`](final/debug.txt), [`scripts/debug.py`](scripts/debug.py)); `m4` is main, `n2` steps 1 and 2, `mt`
all three:

| Compiler | Rounds | Parse ms, median | Least | Layout ms | Encode and link ms | Total ms, median | Least |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| m4 | 6 | 806 | 744 | 174 | 155 | 1208 | 1174 |
| n2 | 6 | 677 | 582 | 187 | 145 | 1106 | 1005 |
| mt | 6 | 635 | 559 | 198 | 138 | 1036 | 1006 |

This input's rounds vary by a tenth (the kernel compacts pages under its 2 GB of arena), and time moves between its
layout and its encode phases from build to build while their sum stays (329, 332 and 336 ms): neither phase's code
changed.

**The objects are the same**: main's and the change's of sqlite3.c by gcc -O2, by clang in Intel syntax, by
gcc -O2 -g and of `lvm.c` by clang compare equal ([`final/objects.txt`](final/objects.txt), with their SHA-256).
`test-assembler` passes with 1,955,775 checks and `test-assembler --cross-check` against GNU as 2.47 exits 0
([`final/test.log`](final/test.log), [`final/cross-check.log.xz`](final/cross-check.log.xz)). The compilers' SHA-256
are in [`final/compilers.sha256`](final/compilers.sha256).

## Each step

| Step | Gate | Parse, change / before | Notes |
| --- | --- | --- | --- |
| 1, directive numbers (`d1`) against main (`m4`) | [`step1/table.md`](step1/table.md), [`scripts/dn.sh`](scripts/dn.sh) | att 0.929–1.000, mixed 0.750–0.933, registers 0.929–1.000, simd 0.959–1.000; lvm 0.963, sqlite3 by clang 0.959, by gcc 0.926; `-g` 0.858 ([`step1/debug.md`](step1/debug.md)) | A debug section's million `.uleb128`, `.long` and `.byte` lines gain most. |
| 2, one hash a name (`n2`) against step 1 | [`step2/table.md`](step2/table.md), [`scripts/dn2.sh`](scripts/dn2.sh) | att 0.980–1.000, mixed 0.932–1.000, registers 0.857–1.000, **simd 1.007–1.027 from 4 functions**; lvm 0.937, sqlite3 by clang 0.934, by gcc 0.952; `-g` 0.958 | See "The simd rows of step 2". |
| 3, mnemonic facts (`mt`) against steps 1 and 2 | [`final/table-mnemonics.md`](final/table-mnemonics.md) | att 0.586–0.800, mixed 0.907–1.000, **registers 0.923–1.011**, simd 0.856–1.000; lvm 0.662, sqlite3 by clang 0.880, by gcc 0.698 | The `registers` workload's instructions take the vector batch, which never asked `asm_instruction` for a mnemonic; its rows tie. |
| Steps 1 and 2 against main, in the final run | [`final/table-names.md`](final/table-names.md) | att 0.909–0.950, mixed 0.750–0.923, registers 0.921–1.000, simd 0.990–1.015; lvm 0.908, sqlite3 by clang 0.870, by gcc 0.883 | |

### The simd rows of step 2

Step 2 alone read 0.7% to 2.7% slower than step 1 on the `simd` workload's parse, whose instructions name no symbol:
a function of it has one label and one `.size`, as `registers` has, which gained. The counters say the work is the
same and the code's place is not ([`scripts/st.sh`](scripts/st.sh), four rounds of `perf stat` on CPU 2 under the lock,
medians by [`scripts/counters.py`](scripts/counters.py), raw [`counters/stat.txt`](counters/stat.txt)):

| Workload | Functions | Compiler | Parse ms | Branches | Branch misses | L1 instruction-cache misses | L1 data-cache misses |
| --- | ---: | --- | ---: | ---: | ---: | ---: | ---: |
| registers | 16 | m4 | 0.027 | 9,006,275 | 31,409 | 17,574 | 657,589 |
| registers | 16 | d1 | 0.025 | 8,838,830 | 30,964 | 11,153 | 717,932 |
| registers | 16 | n2 | 0.025 | 8,818,985 | 31,325 | 11,072 | 859,874 |
| registers | 1024 | m4 | 1.707 | 517,478,140 | 406,342 | 547,054 | 36,280,877 |
| registers | 1024 | d1 | 1.619 | 504,707,842 | 398,373 | 236,339 | 36,859,138 |
| registers | 1024 | n2 | 1.611 | 501,602,896 | 396,602 | 227,679 | 37,274,247 |
| simd | 16 | m4 | 0.075 | 14,982,907 | 42,872 | 22,818 | 748,008 |
| simd | 16 | d1 | 0.074 | 14,815,370 | 42,506 | 15,462 | 920,239 |
| simd | 16 | n2 | 0.075 | 14,809,577 | 42,700 | 18,949 | 951,786 |
| simd | 1024 | m4 | 4.934 | 901,329,446 | 1,108,406 | 893,761 | 45,412,236 |
| simd | 1024 | d1 | 4.803 | 888,513,134 | 1,074,926 | 522,748 | 46,119,274 |
| simd | 1024 | n2 | 4.900 | 891,173,475 | 1,266,643 | 720,448 | 46,147,580 |

At 1,024 `simd` functions step 2 takes 0.3% more branches than step 1 and 1.1% fewer than main, with 38% more
instruction-cache misses than step 1 and, in the two rounds where it ran last, a third more branch misses. In the final
run steps 1 and 2 together read 0.990 to 1.015 of main on `simd`, and all three steps 0.852 to 1.000.
(`instructions:u` read between 0.4 and 99 million for the same 16-function run and is left out of the table.)

## Where the time was

A profile with precise samples (`cycles:pp`, [`scripts/pp.sh`](scripts/pp.sh)) of step 1's build on sqlite3.c by
gcc -O2 ([`profile/`](profile)): `asm_instruction` 18.6% of the run, of which the alias scan
(`assembler.c:2114`–`2117`, 271 of its 866 samples) and `x86_match_name` (`x86_match.c:305`, 126 of them) are the
comparisons step 3 does once a spelling. After step 3 `asm_instruction` is 11.6% on that input
([`final/mt-report.txt`](final/mt-report.txt)).

On the `-g` input, main's `asm_find_section_variant` (13.0%), `asm_symbol_slot` (8.4%), `asm_is` (6.3%) and `strlen`
(5.6%) ([`step1/m4-g-report.txt`](step1/m4-g-report.txt)) are gone from the first rows; what leads now is
`asm_assemble` with its inlined callees (32.1%), `asm_expression_mode` (15.6%), `asm_parse` (11.6%) and
`asm_symbol_scoped_hashed` (7.5%) ([`final/mt-g-report.txt`](final/mt-g-report.txt)).

## What this leaves

- The operand grammar itself (`asm_operand`, `asm_expression_mode`) still reads one token after another; #3452's item
  stays open for it.
- `movss`, `movsd`, `cmpss` and `cmpsd` are spelled as string instructions with a suffix, so their facts are worked
  out at each instruction; code with much scalar floating point gains less than sqlite3 does.
- The vector batch (`asm_parse_vector_batch`) keeps its own mnemonic handling.
