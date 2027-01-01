# One defect, two agreeing Buster modes

**The standalone token check catches the shared error.** All 50 clean mode checks agreed with both external preprocessors, including 30,376 token observations before comparing them with each reference. All 44 unaffected checks on the faulty builds passed too. The six other checks detected the intended error. Both Buster modes still returned success and wrote an object in every one of these 100 runs.

This is the token observation in [#5715](https://github.com/buster14a/buster/issues/5715) for [#7187](https://github.com/buster14a/buster/issues/7187). At the [design handoff](https://github.com/buster14a/buster/issues/5715#issuecomment-8255663518) the steps were unclaimed. G1 and G2 precede G3 and both were pending when [I claimed this prototype](https://github.com/buster14a/buster/issues/5715#issuecomment-8280626056). There is no gate change, generator version comparison or completion claim for G3. Production Step 2 still waits.

## What failed

```c
#define STR(x) #x
const char witness[] = STR(left/**/right);
```

C17 5.1.1.2 replaces a comment by one space in phase 3. Under 6.10.3.2 the stringizing operator writes a single space between the separated tokens. [The mutation](pp.patch) removes that write in the two representations of arguments in Buster's own preprocessor. It changes neither input nor comparator. Both externally checked modes compile the same sources as before.

| Input | Correct token 7 in both references | Faulty token 7 in each mode |
|---|---|---|
| [Comment](inputs/lost-space.c) | `"left right"` | `"leftright"` |
| [Rescanned macro](inputs/cross.c) | `"left right"` | `"leftright"` |
| [Newline](inputs/multiline.c) | `"alpha beta"` | `"alphabeta"` |

The [suite](suite.c) asserts byte-for-byte equality of the *entire* two faulty Buster traces on each witness and checks the location and spellings of each first difference. A comparison of the two modes alone misses all three. No reference disagreed in the real cases. The controls include stringized text with no separator, spaces inside quotes, an unused argument, phase-2 splices, comment-like text, adjacent strings, character escapes, conditionals, a local header with a guard, macro argument prescan, token pasting, empty arguments, number spelling, digraphs, ellipsis, punctuation and separated operators.

## What is compared

The pin is [f52284f6477a5f5e152c898d10e7bf29f80410f1](https://github.com/buster14a/buster/tree/f52284f6477a5f5e152c898d10e7bf29f80410f1). [The runner](run.c) takes an argv prefix for the Buster mode. Each `-O0` and `-O2` job gets its own Clang and GCC preprocessing runs at the same level. Each reference first checks the C17 input with `-pedantic-errors -Werror -fsyntax-only`. The inputs are constructed to be defined independently of that check. These are translation units, with no arbitrary token deletions or execution of unknown code. The [level control](inputs/branch.c) uses an explicit definition in all commands. [One additional mode probe](inputs/mode.c) observes the toolchains' documented extension `__OPTIMIZE__` separately. The optimized compiler takes that branch and the direct one does not. No comparison assumes that two modes must produce the same tokens.

* Wavefront rejects `-E`. A [disposable hook](unit.patch) reads the actual expanded kind and payload columns before structuring and restoration of spelled integers. It withholds deferred tails and records a carried prefix only once. The compile continues through each normal driver. One file, no pipes or batches, and `--no-demand` keep header declarations in source order. The observer is absent from every timed binary.
* [The observer](observe.h) uses Wavefront's spelling functions, restores the string prefix and recognizes the three internal dot entries of a contiguous source ellipsis. It emits one framed record per preprocessing token. Classes are I (identifier, including keywords), N (number), P (punctuator), S (string) and C (character constant). Missing or overlong spellings, partial frames, stray tokens or write failures invalidate a check.
* [The judge](judge.c) reuses the pinned `wf_tokfuzz` tokenizer on each `-E -P` result. Every skipped byte must be whitespace. The two references must agree on every boundary, class and byte before the judge compares each one independently with Buster. Whitespace between tokens and line markers may vary. Literal bytes, suffixes, escapes, punctuation and token boundaries may not. The judge never joins strings, evaluates numbers or tokenizes a concatenation of the Buster output.
* [The generator](controls.c) puts a rescanned invocation at each of the 64 byte offsets four times with different separating whitespace. All integer operations fit even a 16-bit `int`. Its 4,864 expanded tokens are checked at the default tile size and again at 127 and 256. There are 23 units, including this one, and two additional tile settings per mode.
* Exit 0 means agreement, 1 means a token mismatch with both agreeing references and 2 means the comparison could not be decided. Nine [reader controls](summary.tsv) exercise a reference disagreement, missing file, failing reference or driver, truncation, deletion, insertion, a lost boundary and a changed class. A failed command cannot count as detecting the planted defect.

**Limits.** This is a bounded ASCII C17 exercise. It does not judge arbitrary fuzzer mutants, pragmas, universal character names, implementation-specific headers, packed raw-byte tokens or all recovered literal spellings. The probe observes the compiler's representation using its own spelling helper. A defect in the helper can affect the observation. The references run independently of that code. This shows sensitivity to the specified mutation and acceptance of these controls, with no claim about all defined C or co-bugs in the external compilers.

## Replay

Use a fresh directory, a Buster Git checkout containing the pin, GNU Make, GNU patch, upstream Clang 23.1.4, GCC 14.2.0 and a Linux host with the project's vector ISA and static C libraries. [Compiler identities](toolchain.txt) and [program hashes](binaries.sha256) are for the untimed Debian 13 build. Set `BUSTER` to an absolute path. From this directory run

```sh
rec=$PWD
work=$(mktemp -d)
make -C "$work" -j2 -f "$rec/Makefile" BUSTER="$BUSTER" check
```

[The Makefile](Makefile) uses an archive and two include overlays. The replay checks [the transcript](summary.tsv) and the [1,201 input and stream hashes](streams.sha256), including empty diagnostics. The final digest check also detects changes in the printers' formatting. Use a fresh directory for each replay. To inspect another reviewed input, run the following in a fresh subdirectory of `$work` with `src` an absolute path.

```sh
../bin/run -O0 "$src" clang gcc ../bin/sound-cc
../bin/judge clang.i gcc.i buster.trace
```

For the other mode, use another fresh directory with `../bin/run -O2 "$src" clang gcc ../bin/sound-opt`. Use `lost-cc` or `lost-opt` for the mutation.

The [raw records](evidence) contain each command with its status, both unedited preprocessor outputs, Buster's framed trace and the decision. Each block starts with its path and byte length. Empty streams have their hashes above. Only the standalone test tools and diagnostic overlays in this folder are new. The build obtains `tokfuzz.c`, the drivers and all compiler code from Buster at the stated pin. The C sources and changes use Apache-2.0 WITH LLVM-exception. Clang and GCC run externally.

## One compiled scanner and independent reader checks

The [second witness](single/README.md) changes one table initializer in the one compiled lexer shared by both modes. This addresses a different question from applying the same source error to two independent driver builds. The optimizer object stays identical. Both modes misread `<=` as `>=`, and the reader detects the change on both inputs in both modes. The 48 clean and 44 unaffected observations all match Clang and GCC.

We also rebuilt the standalone readers, generator and suite runners with ASan and UBSan using Clang 19.1.7 and GCC 14.2.0 separately. Each configuration [reproduced both transcripts and 2,354 input and stream hashes](sanitizers.log). These runs reuse the six unmodified probe binaries from the two experiments. The independent preprocessing commands continue to use Clang 23.1.4 and GCC 14.2.0 on PATH. The separately instrumented compiler examined in [the release checks](../CORRECTNESS.md#extra-sanitizer-run) has its own results.

In the first GCC reader build, `-Werror` rejected 28 possible formatting truncations in the pinned `tokfuzz.c`, including command and self-test paths outside the standalone check. For this auxiliary build only, [the recipe](sanitizers.mk) passes the frozen test include directory to GCC as a system include. This leaves the warning policy for the new C files and the runtime checks enabled. The Clang reader build treats the same directory as a regular include. This is a bounded test of the reader paths, with no claim about unused upstream helper functions.

To repeat, use the absolute paths of the original and single-lexer work directories in `OWN` and `SINGLE`. Both normal replays must have completed. Run from this directory on a system with the corresponding sanitizer runtimes.

```sh
rec=$PWD
for compiler in clang-19 gcc
do
    make -s -C "$(mktemp -d)" -f "$rec/sanitizers.mk" \
        SANCC="$compiler" OWN="$OWN" SINGLE="$SINGLE" check
done
```

---
Agent session: 6b37965b-b60c-83eb-a08a-69fae63b607b (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
