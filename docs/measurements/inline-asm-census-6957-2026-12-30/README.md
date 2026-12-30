# What programs use of `asm` (buster#6957, step 0), 2026-12-30

A count of every `asm` statement in the preprocessed C files of five projects. It says which instructions, constraints and forms the new assembler of
[#6957](https://github.com/buster14a/buster/issues/6957) needs. Nothing was compiled with buster here: what "the first version" takes or refuses is read from its design.

## Answer

| Project (Ubuntu 24.04's sources; musl from buster's frozen corpus) | Files | Statements | Different | Mnemonics | The first version takes |
|---|---:|---:|---:|---:|---|
| musl 1.2.5 | 1,318 | 7,109 | 50 | 43 | all 50 |
| zstd 1.5.5 | 32 | 67 | 8 | 2 | all 8 |
| mbedTLS 2.28.8 | 96 | 11 | 11 | 26 | all 11, once clobbers can be numbers |
| FFmpeg 6.1.1, its inline assembly on | 2,017 | 10,395 | 200 | 139 | 132 |
| Linux 6.8, x86_64_defconfig | 2,778 | 2,759,403 | 24,768 | 189 | not meant to: kernel forms come later |

Two statements are the same if their text, constraints and clobbers are. SQLite's two files have none in this configuration; its `rdtsc` is there for profiling builds only.

**What the design has to add for user space:**

1. **A clobber can be a register's number.** mbedTLS's `aesni.c` writes `"0"` in three statements. gcc and clang read that as `ax`, by the order of gcc's register list. clang keeps `rax` free
   for it, and saves `rbx` for `"3"`.
2. **Alignment behind code isn't rare.** 67 of FFmpeg's 200 statements are loops with `.p2align` in front of the loop's label. The first version refuses them all, and one more for its named labels. That is
   every statement of FFmpeg's that it refuses.
3. **Many more vector instructions than today's list has.** 179 mnemonics in user space: 88 general, 8 x87 and 83 of MMX, 3DNow! (`pmulhrw`), SSE, SSE2 and SSSE3. FFmpeg names `mm0` to `mm7` in its text.
4. **Long texts.** 7 of mbedTLS's 11 are over 512 bytes, today's limit, and 20 of FFmpeg's are over 4,096.

**What it has already, and these programs need:**

- Symbols by their name in the text: 45 of FFmpeg's statements have a `name(%rip)`.
- Words cut between two literals: FFmpeg writes `"%%"FF_REG_a`, which is `"%%" "rax"`.
- Text that calls, pushes and returns: mbedTLS's key expansion has `call 1b` and `ret`.
- Text that changes an input without saying so (mbedTLS adds 16 to one), and text that saves `rbp`, uses it and puts it back (17 of FFmpeg's).

**What only Linux uses:** flag outputs (56 different statements), `asm goto` (14), `.pushsection` (8,695), names for operands, references inside a word such as `8%0` (4), the letters `e`, `I`, `p`, `A`, the modifiers `P`
and `l`, and 134 more mnemonics. No project uses constraints with alternatives (`"r,m"`). The most operands are 16 in FFmpeg and 13 in Linux.

`results/PROJECT.tsv` has every count: project, kind, what, statements, different ones, and a file that has it.

## How it was counted

`run.sh PROJECT WORK SOURCES INPUTS` preprocesses a project's files with clang 23.1.8 and runs `asm_census.c` over them.

- musl: every C file that x86-64 uses, with the flags of buster's corpus. zstd: `lib` without `legacy`. mbedTLS: `library`.
- FFmpeg: `configure --disable-x86asm` and what `make -n` would compile. Its inline assembly is on. The files in the issue's table were built without it.
- Linux: `make LLVM=1 defconfig`, then what `make -n` would compile. 38 of 2,816 files need others that the build generates, and are left out.

**Check:** every word `asm`, `__asm` or `__asm__` in the files is a statement, a register variable, a symbol's name or part of a string. The sums are exact for musl (10,319), zstd (129), mbedTLS (551) and FFmpeg
(37,994), and for three Linux files. `run.sh` was run again for all but Linux, with the same counts.

**Limits:**

- A statement in a header's inline function counts in each file that includes it, whether something calls it or not. So the third column says how often text appears, not how often it is compiled.
- The versions aren't those of the issue's table (zstd 1.5.6, mbedTLS 2.28.9, FFmpeg 7.1, Linux 6.12.6).
- "Takes" assumes that the assembler's table gets a row for each of the 179 mnemonics.
