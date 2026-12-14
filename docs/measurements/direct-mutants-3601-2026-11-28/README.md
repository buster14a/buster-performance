# Direct path: one-token mutants the full pipeline refuses — buster#3601, 2026-11-28

buster#3601 asked for a sweep: take the units the direct path (`c_direct.c`, the
default `-c`) compiles, delete or duplicate one token at a time, and find each
mutant the direct path compiles where the full pipeline (`--no-direct`) reports
something. The direct path is meant to leave every such unit, writing nothing.

## Run

In a claude.ai cloud container (4 CPUs, AVX-512 with VBMI2), not the 9700X: this
counts outcomes, not time.

- `direct_mutants.c` is the harness (`clang -O2 -o direct_mutants direct_mutants.c`).
  It splits each file into tokens (identifiers, pp-numbers, literals, the
  punctuators; comments and blanks skipped), shuffles the file's 2 × tokens
  mutations with seed 1 and takes up to 400. Each mutant is compiled with
  `-I<the file's directory> -c` and a bail log
  (`BUSTER_TEST_DIRECT_BAILS`). Where that compile exits 0 with no output and
  an empty log, the direct path compiled it, and `--no-direct` compiles it
  again: any output or a failing exit there is a **GAP** line. A first compile
  killed by its 10 s alarm is a **HANG** line.
- `direct-units.txt`: the 515 files the direct path compiled itself on main
  (exit 0, no output, an empty bail log), 323 under buster's `tests/` and 192 of
  c-testsuite's `tests/single-exec` at `5c7275656d751de0e68b2d340a95b5681858ed07`.
- `main.txt`: buster at `eb2ca322` (main), Release, `BUSTER_HOST_ARCH=vector`.
- `head.txt`: the same base with the change of buster#3601's pull request
  (branch `claude/keen-pasteur-px3e4o`, before its rebase onto `9368a6e3b`,
  which touched only the emitter).

```sh
direct_mutants "$PWD/build/compiler" OUT 4 400 1 $(cat direct-units.txt)
```

## Result

| build | mutants | compiled directly | GAP | HANG |
|---|---:|---:|---:|---:|
| main `eb2ca322` | 68,122 | 9,113 | 649 | 48 |
| head | 68,122 | 8,509 | 47 | 0 |

Main's gaps, by the full pipeline's first message: `expected ')'` 253 (mostly
attribute lists, a `for`'s step, a parameter's group), `expected '}'` 217
(initializer elements without a `,`), member lists 81 (`expected member name or
';'`, `expected ';' at end of declaration list`), `missing ',' between
enumerators` 21, and a tail. Every HANG was a record member list whose last
declarator a `}` follows: the nested-record declarator loop parsed no token and
never ended. Head refuses all 48 with "expected ; after struct field".

`head.txt`'s 47 are what the change leaves open, listed on buster#3601:

- sizeof's and a cast's type name inside a constant expression
  (`_Static_assert`, an enumerator, an array size), which the constant
  evaluator reads itself: `char char`, `unsigned unsigned`, `int (*)(int int)`,
  `( ,int)` (21);
- `main`'s parameters (`char *argv`, `char ***argv`), the full pipeline's
  "invalid or unsupported declaration" (8);
- a function-like macro without parameters invoked with an argument (4);
- `-Wbitfield-constant-conversion` (3): a negative constant into an unsigned
  bit-field where the expression isn't a unary `-` or `~` (`3 -4`, `5 -6`), and
  an unsigned constant that fills a signed bit-field's width (`0x89abcdef01ULL`
  into a 40-bit `long long`), both of which the direct path reads by the
  constant's bits alone;
- one each: a member of a const object whose address discards the const
  (`&v.u`), a pointer to `char` cast in a static initializer, `offsetof`'s
  designator (`a[1] x`, `a[1]. .x`), `& &x`, `struct *p`, a member declared as a
  function, an array of `void` parameter, an array parameter without its `]`
  (`context[10 )`), an alias definition without `extern`, `(const char* ...)`.
