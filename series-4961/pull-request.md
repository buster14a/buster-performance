Part of #4961. A batch now reads each header once, and each file takes from it only the declarations that it names. This replaces the preamble pool. Beside it come the parts of two other single-thread prototypes that pay on the 9700X, each in the code that it improves. The compiler's sources get 3,970 lines shorter, and every object stays `main`'s, byte for byte.

## Result

Ryzen 7 9700X, one thread, cold processes, against `main` at 6646499a. These are tuning runs: one hold, eight code placements, two file copies each. **The sweep that decides the 1% gate comes after the review.**

| | one process for all files: `main` | this | time | cycles | instructions | one process a file: `main` | this | time | cycles |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| musl, 1,336 | 25.10 ms | 18.69 ms | **−25.5%** | −25.8% | −39.9% | 397.0 ms | 364.1 ms | **−8.3%** | −10.4% |
| Lua, 33 | 7.88 ms | 6.57 ms | **−16.6%** | −16.7% | −21.0% | 27.9 ms | 27.0 ms | **−3.5%** | −4.0% |
| c-testsuite, 220 files | 3.01 ms | 2.92 ms | **−2.8%** | −3.2% | −3.9% | 44.6 ms | 42.2 ms | **−5.4%** | −9.2% |
| `shell.c` | 3.69 ms | 3.59 ms | **−2.8%** | −2.9% | −3.0% | the same process | | | |
| `sqlite3.c` | 9.42 ms | 9.29 ms | **−1.3%** | −1.3% | −2.2% | the same process | | | |
| `raddbg_main.c` | 35.47 ms | 34.94 ms | **−1.5%** | −1.5% | −4.8% | the same process | | | |
| `lnk.c` | 13.27 ms | 13.17 ms | **−0.7%** | −0.8% | −1.4% | the same process | | | |
| `radbin_main.c` | 10.27 ms | 10.22 ms | **−0.5%** | −0.5% | −1.4% | the same process | | | |

## Headers on demand

- **What a batch does.** The first file that includes a header reads its text in full, with every check and message. That leaves a recording. Every other file switches the header on and gets the declarations that it names, and those that these name in turn. musl's 1,336 files see 294,066 declarations in their headers and name 11,078 of them.
- **Why the objects don't change.** The lowering sees the same tokens in the same order as before, without the declarations that nothing names. Definitions, assertions, pragmas and attributes such as `used` always come.
- **What is better than with the pool.** The pool shared one run of includes that files begin alike, and reordered the batch to find them. Now each header counts for itself, at any depth of includes, and the files keep their order. 60 made-up files over 40 headers, each inside the one before, take 8 ms instead of 41 on my container.
- **Messages.** A file that fails is compiled again with every declaration, so its messages are those that it gives alone.
- **Not affected:** a process with one file, and `buster-opt` above `-O0`, which always takes every declaration.

The design is in `docs/commands/wavefront-throughput.md`, "Headers on demand".

## The other parts

Taking out one part at a time doesn't work here: the code's layout alone moves a build by 0.3 to 0.5%. So 32 builds each had a different half of the parts, and every build measured every part, to about ±0.1%. The table says how many more cycles a compile takes without the part.

| part | batches, 8 corpora | small files, one process each | lines |
|---|---:|---:|---:|
| The lexer writes a window's tokens up to the first event | 0.30% | 0.42% | −222 |
| One test for what a binary operator's fast path can't take | 0.28% | 0.12% | +25 |
| Hexadecimal integers are checked eight at a time | 0.17% (RAD 0.85%) | 0.11% | −48 |
| The encoder places register numbers with permutes | 0.13% | 0 | −39 |
| `#if F(4, 3)` is worked out in the macro's body | 0.12% (`shell.c` 0.62%) | **1.25%** | +311 |
| Fingerprints in the table of predefined names | 0 | **1.72%** (musl 3.9%) | +20 |
| A small file's raw tokens share pages with its headers | −0.08% | **1.07%** (musl 2.6%) | +174 |
| One map for the rows of flat structures | 0 | 0 | −129 |

Two storage changes came first and carry later code, so they weren't switched: stages of a small file share their buffers, and four bitmaps of the structure pass are gone. `({ … })` saves only the control frames that its body can reach (`shell.c` 0.3%), and one function writes all relocation sections.

**Tried and left out,** since they cost as much as they save or more: runs of `#if defined` (they help musl's own headers alone), rows of initializers, flat macro calls, a scatter for the encoder's labels (17 cycles on Zen 5 whatever its mask, against under 5 for four stores), and a skip over untaken `#if` groups in steps of 256 bytes, which saves 1% of SQLite's instructions and costs 0.65% of its cycles.

The parts are from the prototypes on `codex/wf4961-delta-cad166` and `agy/wf0c-arch-0b243954`. [The record](https://github.com/buster14a/buster-performance/tree/858fa5dd81/docs/measurements/wavefront-headers-on-demand-4961-2026-12-28) has both designs, all effects with their intervals, and the scripts.

## Mistakes of `main` that are gone

The record's `checks/main-batch-bugs.sh` shows all three on `main` at e896d92e.

- **Silent wrong code in a batch.** A header defines `M`, includes a header that changes `M` for one file only, and then tests `M`. The other file got the first one's branch.
- **A batch was refused** ("ident table exhausted") if its files have more than 131,072 different names together.
- **The padding before a wide string in `.rodata` had bytes of source text** or of an earlier file. This is the one place where an object differs from `main`'s.

## Checks

- All of `wf_gates`: all default gates, `msan,equiv`, `tsan,csmith,number,gen`, and both halves for the AVX2 version. The optimizer's test needed the word of ones that ends a real tile's masks: under ASan its search ran past its own array.
- Objects of all eight corpora against `main`: batches, one process a file, `buster-opt` at `-O0`, `-O1`, `-O2` and `-O2 -march=znver5`, and the AVX2 version against the Zen 5 one.
- 5,100 random batches of the value fixtures in other orders, 600 random projects with headers of their own, and 60,000 random functions with every form of `&`.
- The `batch` suite is the pool's suite with new groups, and `buster-wf --check-batch` compiles a batch in full and five other ways and compares the objects. All value fixtures are compiled as one batch, too.

## For the review

- **Fourteen commits,** in an order that builds, each with `main`'s objects: a fix, the vector layer, headers on demand, then one part each. A merge of `main` follows. Its conflicts were with #6681 and #6689: the new pool of string literals clears the padding in front of a string, too, and its batch fixture runs with a recorded header.
- **Where the risk is:** `compiler/demand.c` and the recordings in `pp.c` (`wf_hdr_*`). The other parts are local.
- **Other pull requests:** draft #6605 changes the loops that write relocations, which are one function here. Those that touch the pool's undo notes in `lower.c` and `lower_c17.c` can drop those lines when they merge.

---
Agent session: [private session](https://claude.ai/code/session_01TiDLnvLVtFr2uMyUkzn9zG)
Model: Anthropic, named in the commits

🤖 Generated with [Claude Code](https://claude.com/claude-code)

https://claude.ai/code/session_01TiDLnvLVtFr2uMyUkzn9zG
