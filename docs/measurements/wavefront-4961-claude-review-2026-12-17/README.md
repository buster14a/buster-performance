# Claude's review of #4961's 2026-12-17 follow-up issues (#5213 to #5291)

Small measurements behind the review comments posted on
[buster14a/buster#4961](https://github.com/buster14a/buster/issues/4961)'s follow-up issues on 2026-12-17.

## encode-density/: how much `.text` the wavefront's fixed-width encodings cost (#5239, #5240)

**What:** objects compiled by `buster-wf-cc`, built in a cloud container from buster `main` at
`972214c8` (Ubuntu clang 23.1.8, with the `clang -O3 -march=znver5 ... -static ... tools/wavefront/wf_cc.c` command in buster's `docs/commands/wavefront.md`). The
inputs are four C files from that same tree: `tests/ci/campaign.c`, `tests/arena/resources.c`,
`tools/dco/dco.c` and `tools/ci/single_return.c`, each compiled with `buster-wf-cc -c FILE -o
NAME.o -I src`. The output bytes depend only on the wavefront's source, not on the host compiler.
The objects are not kept. Their SHA-256s, and the compiler's, are at the end of `density.txt`.

**How:** `encstat.py` walks `objdump -d`. For each instruction it decodes prefixes, REX,
the opcode and ModRM, and counts the bytes these encodings would save:
- a disp32 that fits disp8 (3 bytes), or a zero disp32 on a base that isn't rbp/r13 (4 bytes);
- `0x81`/`0x69` imm32 that fits imm8 (3 bytes);
- `mov r32, 0` as `xor` and `mov r32, imm32` (positive) as `B8+r`;
- `jcc`/`jmp` rel32 whose current displacement already fits rel8 (4 or 3 bytes). This is
  conservative: shrinking brings more targets in range.

`encstat2.py` counts bare `0x40` REX prefixes that no `spl/bpl/sil/dil` operand needs, `movabs` of
values below 2^31 and `cmp $0`. It also lists the functions whose rbp-relative operands lie
more than 4 KiB below rbp. The last block buckets every rbp displacement.

**Results** (`density.txt`):

| object | insns | bytes | B/insn | disp/imm/xor/B8 | + rel8 branches | bare REX 0x40 | `cmp $0` |
|---|---:|---:|---:|---:|---:|---:|---:|
| campaign.o | 35,148 | 200,946 | 5.72 | 12.0% | 14.8% | 4,113 (2.0% of bytes) | 338 |
| resources.o | 53,436 | 336,298 | 6.29 | 6.3% | 8.0% | 3,660 (1.1%) | 392 |
| dco.o | 11,606 | 63,664 | 5.49 | 14.6% | 18.7% | 1,459 (2.3%) | 229 |
| single_return.o | 2,120 | 11,362 | 5.36 | 16.7% | 21.7% | 338 (3.0%) | 17 |

Only 8-22% of rbp-relative operands fit disp8. In resources.o 72% lie more than 4 KiB below rbp
(campaign.o 36%), because scalars declared after large local arrays are placed below them
(`dco_compose`: six `char x[BUSTER_DCO_PATH_BYTES]`). Operands based on rsp or r12, which
force `wf_encode_flush_sib_cold`, are rare in these objects: 21, 9, 2 and 0 instructions.

## relocations/: which `.rela.text` entries an assembler would not have written (#5253)

**What:** `relocs.txt` counts the `.rela.text` entries of six objects by type, by the target
symbol's binding and by its section:
- the four objects above;
- SQLite 3.54.1's amalgamation (`sqlite3.c` from the npm package `better-sqlite3` 13.2.0, SHA-256
  in `relocs.txt`), compiled with `buster-wf-cc -w -c -I DIR sqlite3.c` and with `clang -O0 -w -c`.
  These are default options, without the `-DSQLITE_ENABLE_*` set of `wf_gates`' SQLite gate.

**How:**
- `relstat.py` reads `readelf -r/-s/-S` and buckets each entry.
- `reldir.py` splits the PC-relative references to local `.text` symbols by whether the target
  lies before the referencing instruction, which means it was already emitted when the reference
  was encoded.
- `static-call.c` shows the difference on one small file: clang and gcc write no relocation for a
  call to a static function in the same `.text`, and `buster-wf-cc` writes a `R_X86_64_PLT32`
  against the function's local symbol.

**Results:**

| object | `.rela.text` entries | PC32/PLT32 to a local `.text` symbol | of those, target already emitted |
|---|---:|---:|---:|
| sqlite3.o (wavefront) | 15,917 | 11,443 (71.9%) | 10,133 (88.6%) |
| sqlite3.o (clang -O0) | 4,568 | 0 | |
| campaign.o | 2,074 | 1,067 (51.4%) | 1,067 |
| resources.o | 1,080 | 344 (31.9%) | 333 |
| dco.o | 959 | 277 (28.9%) | 277 |
| single_return.o | 105 | 40 (38.1%) | 40 |

At 24 bytes an entry, sqlite3.o's 11,443 resolvable entries are 275 KB of its 2,199,488 bytes
(12.5%).

## functions/: how much code small functions hold, and how often their code repeats (#5260)

**What:** `fnsizes.py` reads an object's sized `FUNC` symbols in `.text`. It prints how many
functions, and what share of function bytes, fall at or under 32 to 512 bytes. It then groups
the functions of at most 128 and 256 bytes whose machine code is byte-identical once every
`.rela.text` field is masked, a proxy for "the same token skeleton with the same types". The
objects are the ones above (`fnsizes.txt`).

**Results:** in sqlite3.o, functions of at most 128 bytes are 25.7% of functions and 3.5% of
function bytes, and functions of at most 256 bytes are 52.8% and 11.8%. Only 13 small functions
fall in groups of eight or more identical bodies (442 bytes, 0.03%), and 49 in groups of four
or more. The three tool objects have no group of four.

## cow/: what a write to a huge page shared after fork copies (#5268)

**What:** `cow.c` fills a 2 MiB huge page, forks, and has the child write to two of its 4 KiB
pages. It prints the child's `smaps` for the mapping and the TSC ticks of each write, next to a
2 MiB `memcpy`. Built with `cc -O2 -o cow cow.c`; it ran in a cloud container on Linux 6.18.44
with THP `madvise`, which the test asks for (`cow.txt`, three runs).

**Results:** after the two writes the child's mapping has `Private_Dirty: 8 kB`,
`Shared_Dirty: 2040 kB` and `AnonHugePages: 0 kB`. The first write splits the child's PMD and
copies 4 KiB; the second copies 4 KiB. The other 511 subpages stay shared with the parent, as
Linux has done since 5.8 ("thp: change CoW semantics for anon-THP"). So a pool captured on huge
pages before `fork` does not need small pages for its copies to be 4 KiB (#5268, step 6). The
ticks are a container's and only order the costs: the first write is tens of thousands of
ticks, the second a few thousand, the 2 MiB copy hundreds of thousands.
