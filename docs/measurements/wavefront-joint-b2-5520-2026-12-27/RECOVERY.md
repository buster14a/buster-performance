# How this record was recovered

OpenAI Codex session `6b318a1c-df14-83eb-93e9-19c9de4d4053` did this work on December 27 and ended before it pushed anything. On December 28 a
second session rebuilt it from two sources: the exported transcript, which has commands and here-documents but no command output and only line
counts for the edit tool, and the session's folder on benchpress (`5520-joint-6b318a1c`), which had its finished sweep, its pilot and its executables.

## The code is the code that was timed

The transcript's here-documents and `sed` commands were run again in order. Two edits of the final code were missing: 31 lines in `joint.h` (a
value keeps its spill slot until its definition) and 8 in `contracts.h` (a conditional branch with both targets the same). They were written again
against the machine code of the sweep's compiler, whose symbols name each function:

- **All 2,358 functions of the prototype's compiler have the bytes of `head/p0` in the sweep**, relocated fields aside. All 2,345 of main's have
  those of `base/p0`. `head/p0`'s SHA-256 is in [the manifest](results/sweep-manifest).
- **The `.text` of the six programs is byte-identical** in the `joint` and in the `blind` build, against the executables that the pilot ran.
- The census gives each count that the transcript mentions: 6,031 functions, 3,000, 127,773 and 28,848 edge operations in SQLite, and code
  larger by 12%, 9% and 6%.

The wording of comments in those two edits is new. The comparison used `same-functions.py` of
[the computed-goto record](../wavefront-computed-goto-6534-2026-12-27/tools/same-functions.py).

## Changed on purpose

- `build-opt`, `build-probe` and `build-test` read the compiler's flags from `$W/ci.flags` themselves. They took them from the session's shell.
- `check-answers` had one more line, which is lost. It now goes to `$W` first, which the runner needs.
- `layouts` is new. It runs the eight layouts that the pilot was for.

## Lost

- **Two variants and their numbers.** `anchor` preferred registers that calls keep for values that several blocks share. `look` looked ahead in
  a bounded window before it chose a register. The transcript says of both that they saved some reloads inside blocks and added more edge moves
  than that. Neither was in the final code.
- `misses.c`, `observe.h` and `build-misses`, which traced planted mistakes that a test didn't notice. The README has the answer to that question.
- `pack-programs`, which put the executables into an archive for benchpress.
