# The Buster language, L0: records

The design is `docs/buster-language.md` in [buster](https://github.com/buster14a/buster), and its tracker issue has the state. Each
step of L0 gets a directory here.

| Part | Directory | State |
| --- | --- | --- |
| What buster's own C looks like, for the language's limits and rules | [`census/`](census) | done, on buster `affc7f112` |
| Parsing and typing 64 tokens in registers ([buster#6435](https://github.com/buster14a/buster/issues/6435)) | [`window-question/`](window-question) | Standalone experiment on generated expressions, with static instruction counts |
| Colab as the GPU of the second part ([buster#6439](https://github.com/buster14a/buster/issues/6439)) | [`gpu-colab/`](gpu-colab) | Set-up and a smoke test, not yet run on a GPU |
| [Step 2, test programs](https://github.com/buster14a/buster/issues/6432) | [Grammar](spec/grammar.md), [programs](programs), [control](control) | 8,118 functions, 1,660,554 Buster body tokens, 77.61% fill. Inputs fixed before timing |
| [Step 3, text and names](https://github.com/buster14a/buster/issues/6433) | [Text stage](text) | Passed at all four placements. The shared scanner took 13.19–13.28 cycles/token |
| [Step 4, scalar compiler](https://github.com/buster14a/buster/issues/6434) | [Fast-mode rules](spec/code.md), [CPU handoff](handoff.md) | Rules recorded before implementation. Compiler and checks pending |

## The census

```sh
census/census.py CHECKOUT > census/census.txt          # 10 s, python3 alone
census/conversions.sh CHECKOUT > census/conversions.txt # needs clang 23
```

It reads the engine, the linker and the tools: 270 files, 521,571 lines, 3.7 M tokens. [`census.txt`](census/census.txt) has every
figure for each of the three and for all together.

- **Tokens, not types.** `census.py` has no type information. Rows that say "by names" go by the name of a field or variable: a
  function counts as touching a stored pointer if it reads a field whose name is a pointer in some struct. That overstates.
- **Macros aren't expanded,** and their bodies aren't counted.
- **A statement** counts with its end mark: `;`, the `{` that opens a block, or the `:` of a `case`. A header such as `if (...) {` is
  one, and what stands in the block counts by itself. A closing brace is a token of its own in a window, but no statement.
- **A table of data** is a declaration with `= {`. The row that exempts tables counts each element by itself.
- **Three dictionaries a function:** names (locals, types, constants, globals, macros and called functions), fields and literals.
  The first version of this census left out the called functions. It found 4 functions with over 256 names, and there are 14.
- **Windows** hold whole statements of up to 64 tokens and end with the function.
- **`conversions.sh`** reads clang's syntax tree for five files that compile alone. It counts conversions between numbers of
  different width, without literals, bools, enums and C's promotions to `int`, which the language doesn't have.

The first counts, on 24 December, came from throwaway scripts on `9c22dcb71`. They differ from these by a little, because
`main` moved and the linker's set has grown by `inflate` and `zstd`.
