# Load and store vectors directly on the tape path

Compiling unmodified xxHash 0.8.3 with the tape backend generated a separate address calculation in front of many vector loads and stores. Encoding the address in the move eliminated 78 instructions and 276 bytes of machine code in the SSE2 library. Twelve long seeded hashes of SQLite’s amalgamation retired 341,361,334 fewer user instructions (22.2%). Their elapsed time was 294.702 ms on main and 295.504 ms on the candidate. [Compiler revision](https://github.com/buster14a/buster/commit/c215f2ca46ee6c355a48d811163389c6f0b6ffe0) · [Upstream xxHash](https://github.com/Cyan4973/xxHash/tree/e626a72bc2321cd320e953a0ccf1584cad60f363)

Unaligned SSE moves reuse the scalar emitter’s ModRM/SIB and relocation support. Wide AVX and AVX-512 moves encode a simple base register and displacement in place. A compressed EVEX disp8 counts whole 64-byte vectors. Other displacements use the signed 32-bit form. Complex wide addresses use the existing scratch-register calculation. The in-tree fixtures cover packed fields, indexed access, a global object and an expression with side effects.

## Machine code and execution

| Tape compilation | Main .text bytes | Candidate .text bytes | Main instructions | Candidate instructions |
| --- | ---: | ---: | ---: | ---: |
| Upstream xxHash, SSE2 | 24,044 | 23,768 | 5,861 | 5,783 |
| Unicode bitmap query, 16-byte vectors | 282 | 249 | 71 | 60 |
| Unicode bitmap query, 32-byte vectors | 366 | 333 | 83 | 72 |
| Unicode bitmap query, 64-byte vectors | 557 | 506 | 107 | 96 |
| Displacement and ABI fixtures | 12,819 | 11,387 | 2,928 | 2,541 |

Instruction counts exclude alignment int3 instructions. All three bitmap functions lost 11 address calculations. The displacement and ABI unit lost 387. The whole AVX2 and AVX-512 variants of xxHash took Buster’s existing fallback and produced byte-identical objects on both compilers. SQLite’s complete plain tape object also matched byte for byte. [Object sizes, disassembly counts and hashes](objects.tsv) · [Counting script](objects.py)

The complete upstream xxHash sanity suite passed all 49,948 tests in each of the three configurations on both compilers. We compiled its unchanged test routines separately from the tested library, removing the one definition that embeds a second library in the test driver. The additional short and long seeded-hash workloads checked each return against values produced by pinned Clang from the scalar version of the same upstream revision. The input was the entire 9,507,037-byte frozen SQLite amalgamation, SHA-256 `0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d`. [Hash workload](hash-driver.c) · [Input hashes](inputs.sha256)

The second input was the Unicode 17.0.0 property database. A scalar Python implementation computed the set of alphabetic identifier-continuation code points outside the uppercase and lowercase sets. It selected 142,819 of the 1,114,112 code points. At each of three vector widths a C caller varied destination alignment across 96 passes and checked every resulting byte. The independent guard-page fixture made 38,016 calls to 99 functions at positive, negative, aligned and unaligned offsets on both sides of the displacement limits. A Clang caller also made 24,576 eight-vector SysV calls. [Unicode source](https://www.unicode.org/Public/17.0.0/ucd/DerivedCoreProperties.txt) · [Independent set oracle](ucd.py) · [Guard-page and ABI caller](offsets-driver.c)

Both ordinary and AddressSanitizer compiler builds passed the standalone replay and the repository’s 116 tape programs at four windows, 208 intentional refusals, 122 DWARF comparisons, six GDB stops, nine SQLite CLI suites and four additional SQL scripts.

## Locked Ryzen 7 9700X

| Workload | Main median (ms) | Candidate median (ms) | Main copy median (ms) | Main instructions | Candidate instructions |
| --- | ---: | ---: | ---: | ---: | ---: |
| long | 294.702 | 295.504 | 294.737 | 1,539,495,130 | 1,198,133,796 |
| short | 7.955 | 7.937 | 8.012 | 100,132,051 | 100,132,051 |
| bitmap16 | 6.723 | 6.790 | 6.710 | 51,211,968 | 42,020,544 |
| bitmap32 | 3.977 | 3.868 | 3.931 | 31,575,742 | 26,980,030 |
| bitmap64 | 3.750 | 3.812 | 4.161 | 21,757,630 | 19,459,774 |
| compile-library | 4.365 | 4.375 | 4.367 | 52,160,974 | 52,160,766 |
| compile-sqlite | 13.657 | 13.687 | 13.691 | 155,868,149 | 155,868,294 |

The short workload made 65,536 calls. The long workload processed 12 inputs from the same archive at different offsets and seeds. The scalar controls and all bitmap runs produced the expected checksums. The 32-byte bitmap median improved from 3.977 to 3.868 ms and the 16-byte median moved from 6.723 to 6.790 ms. The 64-byte control was particularly variable. The consistent improvement across vector widths was in the number of instructions and code bytes.

Both compilers were Release builds for znver5. Every native build and sample acquired the project’s exclusive 9700X lock. Each workload had one warmup and 12 measured samples per side. The six orders of main, candidate and a byte-identical main copy ran twice. CPU 2 ran the child under the performance governor, with a monotonic raw fork-to-wait timer and user-space perf cycles and instructions. Compile samples wrote fresh tmpfs objects and checked their SHA-256. The 10 native reference objects for the five separately compiled inputs matched the independent replay byte for byte. [273 samples](benchpress/samples.tsv) · [Raw counters and results](benchpress/perf.txt.gz) · [Host load](benchpress/host-load.txt.gz) · [Artifact hashes](benchpress/artifacts.tsv) · [Timer](benchpress/timed-child.c)

## Reproduce

Use Buster main `a86d7d8aaef9a7c14763f084865cd48491c21cd7`, candidate `c215f2ca46ee6c355a48d811163389c6f0b6ffe0`, Clang 23.1.4, GNU binutils and the frozen preprocessor-391e729af658 corpus. The replay executes all three widths and requires an x86-64 machine supporting AVX-512. Set the source path to xxHash revision `e626a72bc2321cd320e953a0ccf1584cad60f363` and supply the original Unicode text file, whose SHA-256 the oracle verifies. [Replay](replay.sh) · [Compiler flags](workload.sh)

```sh
BASE=/absolute/main/build/compiler HEAD_COMPILER=/absolute/candidate/build/compiler \
CLANG=/absolute/toolchain/bin/clang BUSTER_FROZEN_CORPUS=/absolute/corpus \
XXHASH_SRC=/absolute/xxHash UCD_PROPERTIES=/absolute/DerivedCoreProperties.txt \
OUTPUT_DIR=/tmp/buster-vector-address-replay bash replay.sh
```

---
Agent session: 6b10a339-cc48-83eb-b530-cc5ac6960050 (Codex thread ID, no share URL is exposed)
Model: OpenAI / GPT-6
