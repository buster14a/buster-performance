# link-foreign's debug relocation check: no batch the link takes leaves the vector check (buster#4356)

[buster#4356](https://github.com/buster14a/buster/issues/4356): `foreign_debug_check_vector` (`foreign_debug.c`) sent
a batch of 8 relocations to `foreign_debug_check`, one relocation at a time, when it held an `R_X86_64_NONE` or a
relocation the link refuses. Since buster#4273's string merge a third kind went there too: a batch whose references go
into two sections of merged strings, which every gcc DWARF 5 object has (its first `.rela.debug_info` batch refers to
both `.debug_str` and `.debug_line_str`). The change (`change12.patch`, buster PR from branch
`claude/awesome-heisenberg-ovg83z`) keeps both kinds in the vector check; only a batch with a refused relocation is
still reported one at a time.

- **Real links:** a gcc 13 `-g -O2` Lua 5.4.8 static link by `link-foreign` sent 33 of its 4,893 batches (264
  relocations, one batch an object) one at a time; with the change, none (`census/`).
- **Gate** (9700X, Release, CPU 2, the median of 7 rounds of each compiler's least ticks a call): 4,096 relocations of a
  gcc fixture's `.rela.debug_info` 35,910 → 21,725 ticks; the batches that pass on main too, 23,036 → 19,346; an
  `R_X86_64_NONE` in every batch 64,353 → 23,845; a refused relocation first 51 → 46. A passing batch of 1 to 7
  relocations costs 1 to 5 ticks more (44 → 48 where it passes on main too); an `R_X86_64_NONE` alone 44 → 45.
- **End to end:** a gcc 16 `-g -static` Lua link on the 9700X (`link-foreign --lanes 1 --time`, 150 links each,
  interleaved): the debug phase 2.396 → 2.383 ms (median; lower in 13 of 15 rounds), the link 4.777 → 4.772 ms, both
  executables byte-identical (`t2/`).

## The change

- The batch's types are tested against tables of bits (`vpsllvq` of 1 by the type, `vptestmq` against each table),
  instead of one compare a type: the gate's part A alone made 4,096 relocations 0.806 of main.
- A batch's references into its first section of strings are checked as before; the lanes of a further section, each
  against its own section's size, by a cold helper (`foreign_debug_strings_further`).
- An `R_X86_64_NONE`'s lane is in the type table and checked as a 4-byte field's would be, but for the values' check,
  which refuses none a tool writes (one where a field was) and takes none the link refuses. A batch that has one takes
  its fields' order with those lanes compressed out (`foreign_debug_checked_fields`, cold). A batch with one that
  fails is checked again with exact `R_X86_64_NONE` masks, the same body made a second time
  (`foreign_debug_check_skipping_batch`, cold).
- The batch function answers whether the batch passes and its caller reports a failing one, so no 48-byte
  `ForeignLinkResult` is zeroed, written and read back through memory each batch: a refused batch went from 51 to 46
  ticks.

## The final gate (g13)

`g13-final.md` is the full table (main6 → vec12, 26 sizes by 11 patterns). The patterns (`gate.c`) build sections of 1
to 4,096 relocations from gcc's `.rela.debug_info` of `foreign_debug_test.c`'s fixture, 16 bytes apart, the object's
sections of strings merged as a link merges them: 0 as they are; 1 an `R_X86_64_NONE` first; 2 one last; 3 the last
field first; 4 an `R_X86_64_NONE` in every batch; 5 a field out of order in every batch; 6 an `R_X86_64_PC32`
(refused) first; 7 one last; 8 the last one's symbol past the table; 9 an `R_X86_64_NONE` without a symbol first; 10 as
they are from the fixture's ninth entry on (no batch with two sections of strings: the batches that pass on main too).
Each cell compares the result too (`table.py` marks a cell `DIFFERENT` otherwise; none is).

| Pattern | Range of ratios (26 sizes) |
| --- | --- |
| 0 as they are | 0.377 to 1.106 (2 above 1: 1 and 2 relocations) |
| 1 an `R_X86_64_NONE` first | 0.540 to 1.020 (1 above 1: 1 relocation) |
| 4 an `R_X86_64_NONE` in every batch | 0.359 to 1.105 (2 above 1) |
| 6 a refused relocation first | 0.889 to 0.923 |
| 7 a refused relocation last | 0.514 to 1.016 (6 above 1, at most 2 ticks) |
| 9 an `R_X86_64_NONE` without a symbol first | 0.479 to 0.976 |
| 10 the batches that pass on main too | 0.827 to 1.105 (15 above 1: every size below 16) |

The cells above 1 are batches of fewer than 8 relocations that pass, the tail of a section: 1 to 5 ticks of 38 to 46.
In the Lua link above there are 117 of them against 3,390 full batches that the mixed path checks (`census/`).

## How it got there

Each form was a Release build of main `1ef26815` (`base.commit`) with its patch and the gate (`add-gate.py`, `mk.sh`),
gated against main in one run with the variants' order turning (`gate.sh`); `summary.py` prints each form's cells
against its run's main (`summary.md`):

| Run | Form | Passing, 1 to 7 | Passing, 4,096 | Two sections of strings, 8 | R_X86_64_NONE alone | Refused first |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| g1 | vec | +4.6 to +12.4 ticks | 35891 → 25882 (0.721) | 196 → 79 | 43.7 → 42.2 | 1.000 to 1.020 |
| g2 | vec2 | +2.2 to +7.0 ticks | 35910 → 25380 (0.707) | 195 → 79 | 43.7 → 42.7 | 1.000 to 1.038 |
| g3 | vec3 | +3.2 to +7.3 ticks | 35899 → 22348 (0.623) | 193 → 72 | 43.7 → 42.4 | 0.982 to 1.003 |
| g4 | vec3b | +6.0 to +7.4 ticks | 23127 → 19844 (0.858) | 194 → 73 | 44.0 → 42.5 | 0.986 to 1.008 |
| g4 | vec4a | +9.0 to +9.5 ticks | 23127 → 19733 (0.853) | 194 → 74 | 44.0 → 44.4 | 0.985 to 1.000 |
| g4 | vec4c | +6.1 to +6.8 ticks | 23127 → 19862 (0.859) | 194 → 72 | 44.0 → 42.7 | 0.985 to 1.000 |
| g5 | vec5 | +6.7 to +7.5 ticks | 23168 → 22279 (0.962) | 192 → 85 | 43.7 → 43.0 | 0.987 to 1.004 |
| g8 | vec6 | +5.8 to +7.2 ticks | 23104 → 19726 (0.854) | 196 → 77 | 43.7 → 42.4 | 0.988 to 1.007 |
| g8 | bisA | -1.4 to -0.8 ticks | 23104 → 18624 (0.806) | 196 → 177 | 43.7 → 42.4 | 0.986 to 1.000 |
| g8 | bisB | -0.5 to +0.4 ticks | 23104 → 20053 (0.868) | 196 → 70 | 43.7 → 42.7 | 0.984 to 1.000 |
| g8 | bisC | +5.0 to +6.5 ticks | 23104 → 22785 (0.986) | 196 → 203 | 43.7 → 42.3 | 1.077 to 1.113 |
| g9 | vec7 | +2.9 to +3.9 ticks | 23032 → 19011 (0.825) | 192 → 74 | 43.7 → 51.8 | 0.982 to 1.001 |
| g10 | vec8 | +2.5 to +3.6 ticks | 23047 → 18749 (0.814) | 193 → 70 | 43.7 → 49.4 | 0.878 to 0.923 |
| g11 | vec10 | +2.3 to +3.2 ticks | 23074 → 19160 (0.830) | 200 → 68 | 43.6 → 46.1 | 0.889 to 0.921 |
| g12 | vec11 | +2.0 to +4.1 ticks | 23047 → 19030 (0.826) | 193 → 68 | 43.8 → 46.7 | 0.893 to 0.923 |
| g13 | vec10 | +3.0 to +4.1 ticks | 23036 → 19137 (0.831) | 193 → 71 | 43.7 → 45.1 | 0.889 to 0.923 |
| g13 | vec12 | +4.2 to +4.8 ticks | 23036 → 19346 (0.840) | 193 → 73 | 43.7 → 44.6 | 0.889 to 0.923 |

g1 to g3 used gate patterns 0 to 9 (`chain1-3/gate.c`), g4 and g5 added pattern 10 (`chain4-5/gate.c`), from g8 on
`gate.c` also takes `GATE_CELL`; the "1 to 7" column of g1 to g3 is pattern 0 at 1 and 2 relocations.

- **vec, vec2, vec3** (`change1.patch` to `change3.patch`): the exact `R_X86_64_NONE` masks (compressed fields), the
  further sections of strings, in the common batch function; vec3 added the type table and moved the rare work out of
  line. Each made small passing batches slower.
- **Why** (`p6/`, `perf stat -i` of one gate cell, main6 against vec6, the third form): a batch of one relocation took
  343 instructions and 64.7 cycles a call on main and 355 and 75.2 with the change; four relocations 348/65.0 and
  364/74.4; 64 relocations 1,735/515 and 1,782/443. A call is about 350 instructions beside a 448-entry reorder buffer,
  so calls barely overlap and the extra instructions sit on the latency path; at 64 relocations the type table's
  shorter chain wins. `perf record` (`p7/`) put 93 to 100% of the samples on the load of the result after the call,
  which only says the call is latency-bound. The partial batch's symbol reads kept their low lanes on the stack
  (`asm/` of the local znver5 builds, which match the 9700X's instruction for instruction).
- **vec4a, vec4c, vec5**: a masked gather for a partial batch's symbols (worse), the reads in reverse lane order (no
  change), the masks computed again after the reads behind an `asm` barrier (no gain for small batches, and it lost the
  full batches' gain).
- **Bisection** (g8: `bisect-A.patch` the type table alone, `B` the further sections of strings alone, `C` the exact
  `R_X86_64_NONE` masks alone, each on main): A and B cost the small batches nothing; C alone made them 5 to 6.5 ticks
  slower and a refused batch 8 to 11% slower.
- **vec7** (`change7.patch`): no `R_X86_64_NONE` in the common batch at all, the exact form made a second time and
  cold: small batches +3, but an `R_X86_64_NONE` alone 43.7 → 51.8, since it then took two batch checks.
- **vec8** (`change8.patch`): the batch function answering pass or fail, its caller reporting a failing batch: refused
  batches 0.88 to 0.92 of main.
- **vec10** (`change10.patch`): the common batch taking an `R_X86_64_NONE`'s lane as a 4-byte field's but for the
  values' check, the exact form only where that fails: an `R_X86_64_NONE` alone back to 46, one without a symbol faster
  than main at every size.
- **vec11**: the first section of strings checked as main checks it; no gain.
- **vec12** (`change12.patch`, the change): vec10 with the second check of a failing batch with an `R_X86_64_NONE` made
  by `foreign_debug_check_mixed_batch`, so that the call graph has no cycle (`build.sh check-call-graph` refused
  vec10's). In g13 it reads about a tick above vec10 on small batches and half a tick below on an `R_X86_64_NONE`
  alone.

## The census (`census/`)

`census.sh` (`census12.sh` for the change's form) adds two prints (not for merge) to a tree's `foreign_debug.c`: each section's relocations and each mixed
batch's count and whether it passed. `lualink.sh` is gcc's static link line for the 33 objects of Lua 5.4.8
(`lua-5.4.8.tar.gz` SHA-256 `4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae`, compiled with
`gcc -g -O2 -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX`, gcc 13.3.0, the session's container, Develop builds):

| | Sections | Batches | Relocations | Mixed batches (full, partial) | Left one at a time |
| --- | ---: | ---: | ---: | ---: | ---: |
| main | 126 | 4,893 | 38,611 | 3,507 (3,390, 117) | 33 (264 relocations) |
| `change2.patch`'s form | 126 | 4,893 | 38,611 | 3,507 (3,390, 117) | 0 |
| the change (`change12.patch`, `census12.sh`'s prints) | 126 | 4,893 | 38,611 | 3,507 (3,390, 117) | 0 |

The links' executables were byte-identical. The raw prints are `census-main.txt.xz`, `census-change2.txt.xz` and
`census-change12.txt.xz`.

## End to end (`t1/`, `t2/`)

`lua-time.sh` links `lua-link.sh` (the 9700X's gcc 16.2.1 `-g -O2` objects of the same sources and its collect2 line)
by each compiler with `--time --lanes 1` on CPU 2, ten links a compiler a round, 15 rounds with the order turning, each
round under the host's lock. t2 (main6 against vec12): total 4.777 → 4.772 ms, convert 2.861 → 2.844, debug 2.396 →
2.383 ms (medians of 150; the minima 2.370 → 2.362); each round's median debug difference -55, -29, -23, -17, -15,
-15, -15, -14, -13, -10, -6, -6, -2, +2, +8 µs. t1 (against vec10): debug 2.401 → 2.383 ms. The debug phase here
includes the static libc's debug sections, which Arch's `libc.a` carries.

## Tests and planted faults (`faults/`)

`test-foreign --cross-check` passes (foreign DWARF 17,937 checks; every suite 0 failures), and so do
`-fsyntax-only -Wall -Werror` of `main.c` by the change's compiler, `test-call-graph` and `check-call-graph`. The
kernels' test (`foreign_debug_test_kernels`) now runs on clang's and gcc's objects of its fixture: it was clang's alone,
whose DWARF 5 goes through `.debug_str_offsets`, so no batch had two sections of strings. `faults.sh` plants each fault
in the change and runs `test-foreign --cross-check`; every one below fails the kernels' comparison:

| Fault | Failures | The change that catches it |
| --- | ---: | --- |
| F1: a batch of `R_X86_64_NONE`s alone sets the end | 181 | 19 (eight of them) |
| F3: the first offset from lane 0 though it is an `R_X86_64_NONE` | 120 | 1, 18 |
| F7: every string lane against its first section's size | 10 | 21 (gcc's `.debug_line_str` lanes) |
| F8: `R_X86_64_PC32` in the type table | 1,474 | 2 |
| F9: an `R_X86_64_NONE`'s symbol past the table taken | 469 | 22 |
| F10: an `R_X86_64_NONE` whose symbol is LEFT taken | 134 | 23 |
| F12: a batch with an `R_X86_64_NONE` takes the common tail | 2,356 | 1, 18, 19 |

Faults that only send a batch to the one-at-a-time check (a section's lanes left out of `inside_string`, an
`R_X86_64_NONE`'s offset checked as a field's, a type left out of the table) can't fail an equivalence test; the gate
shows them.

## Reproducing

```sh
./mk.sh main6
./mk.sh vec12 change12.patch
./gate.sh g13 7 main6 vec12
python3 table.py g13 main6 vec12
./lua-time.sh t2 15 main6 vec12
```

`chain1.sh` to `chain13.sh` and `prof7.sh` are the runs as made; `compilers.sha256` has the compilers' hashes and
`builds.status` the builds' outcomes. The `.ps` beside each run has the load and the busiest processes inside its hold;
`exclusive.sh` noted another busy process as 17 of the 315 gate runs took the lock (`g*/*.err`): short `objdump`,
`addr2line` and `perf` runs (this session's disassembly, CPUs 0 and 8), `git` (CPUs 0 and 3), `sha256sum` and `rm`
(CPU 0), and three `clang-23` compiles (CPUs 0, 3 and 2, the last in g8 vec6 round 1); every cell is a median over 7
rounds.
