# Plant a defect in the one compiled lexer

**Both modes compiled the wrong relation. The token comparison caught all four affected runs.** Each driver still exited successfully, issued no diagnostic and wrote an object. Comparing the two Buster traces with each other would have passed. All 48 clean runs and all 44 unaffected runs on the modified binary matched both Clang and GCC.

The [first experiment](../README.md) changes the preprocessor in both drivers. This second check makes a single change in the [actual shared implementation](../../build/lexer.patch). [One table initializer](lexer-error.patch) in `wf_op_merge_lo` maps the bytes `<=` to `WF_TOK_GE` instead of `WF_TOK_LE`. It changes no output printer, source fixture or comparison rule. Both relations are valid C. Neither depends on the values of the operands for this test.

```c
int ordered(int x, int y)
{
    return x <= y;
}
```

| Input | First different token | Both external preprocessors | Both Buster modes with the modified table |
|---|---:|---|---|
| [Ordered](relation.c) | 13 | `<=` | `>=` |
| [Punctuation](../inputs/punctuation.c) | 42 | `<=` | `>=` |

Compare the [clean direct](evidence/good-cc-relation/buster.trace) and [clean optimized](evidence/good-opt-relation/buster.trace) traces with the [modified direct](evidence/mutant-cc-relation/buster.trace) and [modified optimized](evidence/mutant-opt-relation/buster.trace) traces. For the latter the [reference inputs to the judge](evidence/mutant-opt-relation) include the independent preprocessing commands and outputs. The [runner](check.c) checks the exit category and spelling and compares the entire traces on both witnesses. The [transcript](verdict.tsv) also records the exact token position of each mismatch.

The [symbol inventory](symbols) shows one tile entry, one core and one copy of the named table per executable. The optimizer imports the lexer entry and the table. Both links use the same [optimizer object](binaries.sha256). The single source edit changes three bytes of the linked instrumented program, [each from octal 63 to 65](delta). These untimed builds use the parent experiment's observation hook, compiler options and limitations. They are separate from the performance binaries. The 24 inputs include the 23 previous cases at default tile size, including a separate optimization-macro control, plus the minimal relation.

## Replay

From this directory use the [same Debian toolchain](../toolchain.txt) and a checkout containing the pinned source. Set `BUSTER` to its absolute path.

```sh
rec=$PWD
work=$(mktemp -d)
make -C "$work" -j2 -f "$rec/Makefile" BUSTER="$BUSTER" check
```

The [recipe](Makefile) verifies the source tree ID, object and executable hashes, symbols, binary differences, verdict and [1,153 hashes](streams.sha256) for the generated fixture and result streams. Patches affect only the temporary archive. This is supplementary evidence for the standalone token observation. It does not complete G3.
