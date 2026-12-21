# Correctness architecture: where the defects are, the unit counts, and a self-hosting probe

The inputs behind buster's `docs/correctness-architecture.md` (2026-12-21). Three things the design rests on and no
record here had:

1. which kind of defect wavefront's issues report, counted;
2. `sqlite3.c`'s size in the units a check is priced in (mops, branches, calls, relocations);
3. whether today's `-O0` compiler builds any of the repository's own C.

**Not a 9700X record, and nothing here is a timing.** A cloud container ran everything (4 virtual CPUs, Linux 6.18.44,
Ubuntu clang 23.1.8, AVX-512 present). Every number is a count, an exit status or a byte comparison. buster `main` at
`5d3e3d8b334af8ad5c1cc7b698992e0cc5d3245e`; the corpus is `tools/ci/fetch-corpus.sh`'s (SQLite 3.53's amalgamation,
9,507,037 bytes).

## 1. The defects, by kind (`results/issues.tsv`, `results/classes.tsv`, `scripts/classify.sh`)

`results/issues.tsv` is GitHub's answer to `repo:buster14a/buster is:issue created:>=2026-12-17 in:title Wavefront`
on 2026-12-21: 252 issues. 100 of them report a defect of the compiler; `results/classes.tsv` gives each one class, by
its title and body as filed. The other 152 are performance work, designs, plans, CI work and fix issues that restate a
classified defect; `scripts/classify.sh` prints them so the reading can be checked.

| Class | Issues | What it is |
| --- | ---: | --- |
| `D` | 25 | Invalid or unsupported input compiles with exit 0: a construct is skipped, ignored or half-applied (inline assembly, attributes, `_Complex`, VLAs, `__VA_OPT__`, a missing header, a function definition dropped) |
| `S` | 23 | Run-time code computes the wrong value for valid C: conversions, promotions, argument and result widths at calls, compound assignment, `_Generic` and `__typeof__` typing, bit-fields, layout |
| `I` | 16 | A static initializer or constant expression has the wrong bytes: the constant evaluator, brace elision, anonymous members, excess values |
| `L` | 14 | Lexing and preprocessing: splices, escapes, character constants, `__COUNTER__`, stringizing, line markers |
| `C` | 13 | A capacity or limit: a depth that wraps, a size past 2 GiB, a table that fills, with wrong output or a hang where a diagnostic belongs |
| `N` | 5 | Scopes, names and linkage |
| `O` | 2 | The object file or its timestamps |
| `H` | 2 | Undefined behaviour inside the compiler itself, found by the sanitizer fuzzer |

The classes are this session's reading, one class an issue; several issues sit on a border (`#5570`, `_Atomic`, is both
`D` and `S`; `#5602`, enumerators past `int`, both `S` and `C`). None of the 100 is a broken invariant of the emitted
machine code (an unplaced label, an unbalanced stack, a frame operand outside the frame, a relocation outside its
field): each needs the meaning of the C source, or the fact that input was accepted that should not be. One, `#5615`
(objects without `.eh_frame`), was a missing table that an object-level coverage rule would have reported.

## 2. `sqlite3.c` in units (`results/census_sqlite3.txt`, `scripts/census.sh`)

| Count | Value | Source |
| --- | ---: | --- |
| Tokens after expansion | 699,918 | `buster-wf --census` |
| Tokens in function bodies | 549,313 | `buster-wf --census` |
| Functions emitted | 2,602 | `buster-wf --census` |
| Mops | 299,266 | `buster-wf --census` |
| `.text` bytes | 1,129,244 | `size -A` |
| Instructions | 269,173 | `objdump -d` |
| Branches (`j*`) | 28,292 | `objdump -d` |
| Calls | 13,324 | `objdump -d` |
| Returns | 2,602 | `objdump -d` |
| Relocations | 5,793 | `readelf -r` (2,208 `PLT32`, 2,157 `PC32`, 1,428 `64`) |
| Macro stops | 28,379 | `buster-wf --census` |
| Statements | 72,867 of at most 64 tokens | `buster-wf --census` |

The 9700X records behind the design's cycle prices are of an earlier revision (`d3d4ae780`: 289,450 mops, 2,544
functions); the design says which count it uses where.

## 3. Self-hosting probe (`results/selfhost.txt`, `scripts/selfhost.sh`)

`buster-wf -Isrc -c` on 13 of the repository's C files:

- **11 compile**: `tools/ci/style.c`, `single_return.c`, `changes.c`, `costs.c`, `timings.c`, `campaign.c`, `bench.c`,
  `cached-download.c`, `tools/dco/dco.c`, `tools/wavefront/wf_gates.c` and `wf_bench.c`.
- **2 are refused**, `tools/wavefront/wf_cc.c` and `wf_driver.c`, the engine itself, at `host_isa.h`'s `#error`: the
  compiler defines none of the AVX-512 feature macros the host check asks for.
- `style` and `single_return`, linked by clang with GNU ld, were run beside clang-built copies over every tracked path
  of the checkout (`git ls-files -z`). All six invocations gave the same exit status and the same bytes: `style
  self-test`, `list`, `show` and `check tools/ci/style-allowed.txt` exit 0; `single_return list` and `check` exit 2
  with the same 11,303 bytes in both builds, because the probe fed them every tracked path where they expect only the
  C sources under `src/` and `tools/`.

Two tools' outputs on one input are a probe, not a qualification: they show the first rung of the design's ladder can
be stood on today.
