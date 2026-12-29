# C dialect selection with the demand-driven header reader

[Signed revision 1b5372a66](https://github.com/buster14a/buster/commit/1b5372a663fd8636684854e9ed2fec25730ca04a)
· [PR #6776](https://github.com/buster14a/buster/pull/6776)
· [Gate log](wf_gates.log) · [Executable digests](binary-sha256.txt)
· [Earlier result](https://github.com/buster14a/buster-performance/tree/490f0f4fd7/docs/measurements/c-compat-6739-2026-12-29/gates/6740/t2-b42ba9848)
· [Commands and inputs](https://github.com/buster14a/buster-performance/tree/d888a9aa8c/docs/measurements/c-compat-6739-2026-12-29/gates/6740/refresh-0bbee4378)

The merge brings in [#6826](https://github.com/buster14a/buster/pull/6826).
The old preamble pool no longer exists. The new batch tests exercise
the active header reader with alternating definitions and undefinitions
in the same argument buffers. Warm steps check that the recorded header
hit count increases when reuse is expected. The [test output](cache-tests.log)
shows 10 language changes and 24 command-line changes on the regular
path and 8 and 11 respectively on the optimizer path. The optimizer
checks also ran under the sanitizers.

All six tables below were collected again from the programs built by
`wf_gates --require-qemu --arch vector --inputs "$INPUTS"`. The 16 gates
pass. The 973 observations match the corresponding tables at b42ba9848
byte for byte. The [architecture comparison](https://github.com/buster14a/buster-performance/tree/7fff996c6f/docs/measurements/c-matrix-6739-2026-12-29/isa-profiles) uses
the same two driver binaries.

| Comparison | Result |
|---|---|
| [Dialect macros](dialects.tsv) | 128 rows. Both drivers match the reference profile through C23 in 60/60 cases each. Four experimental C2y profiles each are unsupported. |
| [Edition controls](edition.tsv) | 240 rows. Both drivers and strict optimization pass 5/24 C23 cases and 6/24 in GNU23. |
| [Checked integer arithmetic](checked.tsv) | 150/150 calls and types pass. |
| [Translation phases](ctran90.tsv) | 160 rows. All five configurations pass 16/16 in C90 and 14/16 in GNU90. |
| [Trigraph modes](trigraph.tsv) | 135 rows. GCC, Clang, both drivers and strict optimization agree on cases 3–5 in nine other modes. |
| [C99 integer header](cstdint.tsv) | 160/160 pass. |

## Module checks

The updated checker passed [all 307 cases](modules-self.log).
[The exact branch](1b5372a66-exact.log) still has eight inherited
findings in 19,081 uses. A [comparison with all three corrections](1b5372a66-triplet.log)
using the table from #6883, #6894 and #6909 reports zero.

A [separate signed integration](https://github.com/buster14a/buster/commit/6ffe9d8d0e1119d35a9a47b7423d6c7bd08dac53)
changes only the module table. The [plain check](replay-joint.log)
and [comparison against 1b5372a66](replay-joint-before.log) both
report zero findings. Use the same build command as in
[the module guide](https://github.com/buster14a/buster/blob/1b5372a66/docs/modules.md).
The version from this parent counts members of anonymous unions and
structures correctly. Repeat on the final integrated revision before
qualification. No hardware results are transferred from earlier heads.
