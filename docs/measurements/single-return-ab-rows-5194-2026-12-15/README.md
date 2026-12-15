# buster#5194: the three small A/B slowdowns of the single-return rewrite (#5188)

[buster#5194](https://github.com/buster14a/buster/issues/5194) asked whether three rows of #5188's 9700X A/B
(main `d0a880002` vs #5188 `3272e2107`/`80f642129`) were slower because of code or because of placement:
`benchmark-foreign-strings` resolve (+2.9%, +2.8%), `benchmark-x86-disassembler` decode+listing (+2.1%), and
`benchmark-assembler`'s 6th column (`object`, 0.009 → 0.011 ms).

Here main is `ee024c81`, the main that #5188's head `dde44d0f` merged last, so the pair differs by #5188 alone.

## Code: unit by unit, function by function

`comp.py` compiles every unit of both trees with main's `compile_commands.json` command (container clang, `-march=native`);
the executable unit's bitcode is then compiled with `clang -march=native -O3`. `fdiff.py` compares each function's
disassembly with addresses stripped: `function-diff-main-ee024c81-vs-pr-dde44d0f.txt`.

- **foreign-strings** (`main_unit_executable.c`): every `foreign_strings_*` function is identical.
  `run_foreign_strings_benchmark` differs only in the untimed loop that trims the output directory's trailing `/`.
  The other functions that differ with the same instruction count differ in branch targets and constants, because
  earlier code changed size.
- **assembler** (`benchmark-assembler` is in `main.c`): no assembler or object-writer function differs. Only
  `x86_disassemble` and `x86_disassembler_initialize` differ, plus test functions.
- **x86-disassembler** (`x86_64_disassembler_benchmark.c`): `x86_disassemble` differs (3633 → 3654 instructions):
  register allocation, and a spill moves within the decode loop. Putting main's `x86_decode_vector_operands` back
  makes it identical, and so does a variant whose only change is the single-return tail. The cause is the memory
  operand block's `ok` flag. Nested tests (`fix.patch`) came within 6 instructions of main's code, differing only
  in register names. No spelling tried gave identical code.

## 9700X: 7 rounds, rotated order, one `exclusive.sh` hold per run, `taskset -c 2`

These are znver5 Release builds with the 9700X job's clang, without debug information (`bp-build.sh`). The
`*-disN` and `*-exeN` builds are `./build.sh shifts` placements of `x86_64_disassembler_benchmark.c` and
`main_unit_executable.c`. The tables show each build's median over main's; `>` or `<` means the build's 7 runs
don't overlap main's 7 runs. Tables: `dis-asm-table.txt`, `foreign-strings-table.txt`. Raw outputs: `raw/`.

| row | main | #5188 | nested-test fix | main's placements |
|---|---:|---:|---:|---|
| x86-disassembler decode+listing ns/insn | 21.98 | **0.968 <** | 0.988 | 0.988–1.003 (16–64 B); #5188's: 0.968–0.996 |
| x86-disassembler decode+listing instructions/insn | 340.0 | 1.000 | 1.000 | 1.000 |
| assembler `object` ms | 0.009 | 1.000 (0.009 in all 7) | 1.000 | (`main.c` shifts don't link, below) |
| foreign-strings tie (null) resolve us | 242.3 | 1.004 | 1.004 | 0.992, 1.008 |
| foreign-strings suffix nomerge-vector resolve us | 245.4 | 0.994 | 1.004 | 0.992, 1.005 |

No row reads slower. #5188's disassembler reads 3.2% faster than main's, with the same instruction count. The
nested-test spelling made it slower than #5188's as is, so it was not applied. The assembler's `init` is bimodal
in every build (0.43 or 0.59 ms), so the fix build's 7 slow init readings (1.344) look like page placement, not
code: its init code is #5188's.

## `./build.sh shifts` on the 9700X

On this tree, `shifts ... main.c` failed at 16, 32, 48, 64, 128 and 192 ("`.text` moved by 64/128 bytes, not 0
bytes and whole pages" / "not 64 bytes"). `shifts ... main_unit_executable.c` built 16 and 32, but failed at 48,
64 and 128 with the same check. `x86_64_disassembler_benchmark.c` built 16–64.

`receipt-sha256-and-commits.txt` has the measured binaries' SHA-256 and the three trees' commits (the fix tree is
`dde44d0f` plus `fix.patch`).
