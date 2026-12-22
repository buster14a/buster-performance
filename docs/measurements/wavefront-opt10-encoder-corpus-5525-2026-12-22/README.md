# The frozen encoder corpus for bake-off B4 (buster#5525, Opt-10.1)

The input of every encoder arm in `Opt-10.2`, and the objects that judge them. Made on 2026-12-22 by buster `b81b7eaaa494b8d70f0cc727129a24b3f0dc4fa8`
([#5801](https://github.com/buster14a/buster/pull/5801)) in a cloud container; nothing here is a timing.
[The guide](https://github.com/buster14a/buster/blob/main/docs/commands/wavefront.md#the-encoder-corpus-5525) says what
the formats hold and what proves each file complete.

## Files

Each file is here as `FILE.zst`, or, when it is large, off main's tree: [ARCHIVED.tsv](ARCHIVED.tsv) has the commit that
holds it and the commands that get it back. The hashes are of the files after `zstd -d`; `sha256sum -c SHA256SUMS` checks
them.

| File | What | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| `sqlite3.wfo0` | part 1: -O0 machine ops | 2,565,366 | `d8f8323c6a85188c23e10418b14b32dadd8a8aee4d80f26c8e13b0cba2f98baf` |
| `sqlite3-O0.o` | part 1: the object they came from | 1,576,896 | `6db9ff945c92e94956f4004ecea408b32eddbf9aa6301cfe01005e51f289137a` |
| `sqlite3.wfenc` | part 2: SQLite | 4,996,014 | `1e3e49fedd2cb333d0c9b25599c5b0561285ee4b7db0eb4815ce9e0de791bc31` |
| `lvm.wfenc` | part 2: Lua's `lvm.c` | 243,300 | `20867321e4d3428e7ce3a78d68339cec1a0d8cf6872c1850c7d71630959d76f0` |
| `raddbg.wfenc` | part 2: `raddbg_main.c` | 13,854,929 | `17dcac0b6fd34757677ce5015d555f35e241d838a6ba2da5c1ca68d317daf887` |
| `synthetic.wfevex` | part 3: #5650's fixture | 10,164 | `8868b05f4eb63a6b3261ab207f153d120101b0ca2b849c0ee00cc4851be9b6a8` |
| `synthetic.s` | part 3 as assembly, the reference for `--compare` | 24,131 | `cd6f9725fc3094eb1e55d2ce856ba3bd2b3d08b3017ec6cf5ff09f8ad386a8aa` |

A part 2 reference object is not stored, since it is its stream assembled:
`wf_opt_corpus_test --verify-enc sqlite3.wfenc -o sqlite3-ref.o`, then
`wf_opt_corpus_test --compare sqlite3-ref.o ARM.o` judges an arm.

## What part 2 looks like

| Unit | Functions | Instructions | `.text` bytes | Direct jumps | Two-byte jumps | Helper calls |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| sqlite3 | 2,544 | 260,595 | 932,506 | 24,200 | 16,047 (66.3%) | 698 (0.27%) |
| lvm | 32 | 13,508 | 51,544 | 922 | 583 (63.2%) | 27 (0.20%) |
| raddbg | 3,361 | 737,515 | 3,360,847 | 53,086 | 32,354 (60.9%) | 21,879 (2.97%) |

`.text` and jump sizes are clang's, whose assembler relaxes jumps to the shortest form. The instruction count is B4's
denominator: labels are not in it, and neither are B2 ops that emit nothing. #5520's row of 2.80 M `cycles:u` for SQLite
is 10.7 cycles an instruction. A helper call stands for what B2 leaves undecided.

## Making them again

[freeze.sh](freeze.sh) made them from `tools/ci/fetch-wavefront.sh`'s inputs, whose own headers it uses for SQLite and Lua,
so those files are the same on every host. `raddbg_main.c` needs the host's X11, GL, FreeType and C headers (here Ubuntu
24.04's), so another host makes another `raddbg.wfenc`. Two runs from input directories with different paths gave the same
files. Its output:

```text
sqlite3.wfo0: 295651 mops in 24 tiles, 2544 functions, 3983 relocations: replayed to the same 1115504 bytes of .text
sqlite3-O0.o: 2544 functions, 265055 instructions, 40283 branches and calls, 3983 relocations, 4 jump tables, 1128 references from data
sqlite3.wfenc: 2544 functions, 260595 instructions, 37234 branches and calls, 4308 relocations, 1445 table entries: assembled to 932506 bytes of .text and decoded back
lvm.wfenc: 32 functions, 13508 instructions, 1207 branches and calls, 281 relocations, 83 table entries: assembled to 51544 bytes of .text and decoded back
raddbg.wfenc: 3361 functions, 737515 instructions, 111526 branches and calls, 61350 relocations, 8395 table entries: assembled to 3360847 bytes of .text and decoded back
synthetic.s and synthetic.o hold the same 1 functions, in 5135 and 5135 bytes of .text
```
