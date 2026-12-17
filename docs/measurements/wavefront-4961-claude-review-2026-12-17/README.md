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
