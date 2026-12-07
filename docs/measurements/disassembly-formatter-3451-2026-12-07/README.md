# The disassembler's formatter: one writer at every capacity (#3451)

`x86_disassembly_format` had two writers: the planned one, which writes a record's text in place when the buffer holds
the form's planned bound, and `x86_disassembly_format_scalar`, a bounded writer of one checked fragment at a time, for
smaller buffers and for forms without a plan. Phase D of #2924 lists the second as a fallback
([#3451](https://github.com/buster14a/buster/issues/3451)).

**Reach.** Every supported form has a plan (the tests assert `bound != 0`), and the command's buffers always leave at
least 1,024 bytes where no bound is above 512, so only the tests reached the bounded writer: by a capacity below the
bound.

**The change** ([`change.patch`](change.patch), against main `75a8ad935`): the bounded writer is deleted. A buffer
smaller than the plan's bound gets the one writer's text through a local buffer of the largest bound
(`BUSTER_X86_TEXT_BOUND`, 512), copied when all of it fits. The writer calls nothing: each copy's length is the
compiler's to know (a prefix's or a rounding's eight bytes, the mnemonic's 32 from a masked load of its bytes alone),
and a decimal's pairs are stored in their places once its digits are counted, where a buffer of them took a copy whose
length only the run knew. The text is checked against a recorded digest (`BUSTER_X86_DISASSEMBLY_DIGEST`: eight
instances of every supported form in both address modes, 106,536 texts), recorded while the bounded writer still wrote
the same text, and by `--objdump`, where GNU as reassembles it.

## The gate

[`gate.patch`](gate.patch) adds `BUSTER_FORMAT_GATE=1` to `test-x86-disassembler`: the formatter's ticks a call at each
capacity from 0 to 560, over one instance of every supported form in both address modes (13,314 records), the least of
15 passes, with the sum of the lengths returned (the same by both compilers at every capacity). Both compilers are
Release builds of main `75a8ad935` with the gate, on the 9700X, each run under the lock on CPU 2
([`scripts/mkd.sh`](scripts/mkd.sh), [`scripts/fg5.sh`](scripts/fg5.sh)); six rounds, the turn order alternating, the
median of the rounds ([`scripts/fgtable.py`](scripts/fgtable.py)).

Ticks a call (every sixteenth capacity; [`table.md`](table.md) has the same rows with the lengths' sums, and
[`raw.tar.xz`](raw.tar.xz) every capacity of every round, `f5/`):

| Capacity | Main | Change | Change / main |
| ---: | ---: | ---: | ---: |
| 1 | 150.82 | 85.39 | 0.566 |
| 16 | 170.15 | 85.58 | 0.503 |
| 64 | 227.84 | 92.17 | 0.405 |
| 128 | 227.56 | 91.90 | 0.404 |
| 208 | 211.72 | 90.79 | 0.429 |
| 256 | 172.85 | 87.48 | 0.506 |
| 288 | 108.89 | 83.45 | 0.766 |
| 336 | 108.93 | 83.31 | 0.765 |
| 352 | 98.20 | 83.77 | 0.853 |
| 384 | 98.33 | 83.62 | 0.850 |
| 448 | 97.98 | 83.86 | 0.856 |
| 512 | 98.41 | 83.59 | 0.849 |
| 560 | 98.16 | 83.35 | 0.849 |

The change is faster at every capacity from 1 to 560: 0.401 to 0.828 of main's ticks below capacity 345, where main's
bounded writer took some form, and 0.832 to 0.859 from there, where both write every form in place. At capacity 0 both
return -1: main after 150.95 ticks in the bounded writer, the change after 5.13.

## The benchmark, over four placements

`benchmark-x86-disassembler` formats into full buffers, the command's path. Each compiler's objects were linked at four
placements of the benchmark unit's code (`./build.sh shifts`, 0, 64, 1,024 and 2,048 bytes later), and the benchmark
ran four rounds by each, the turn order alternating ([`scripts/fg5.sh`](scripts/fg5.sh); `sh5/` in the archive). Medians
of the rounds, ns an instruction:

| Phase | Compiler | 0 | 64 | 1,024 | 2,048 | Mean |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| decode + format | main | 23.99 | 24.09 | 24.16 | 24.43 | 24.17 |
| decode + format | change | 21.07 | 21.16 | 21.40 | 21.34 | 21.24 |
| decode + listing | main | 24.88 | 24.94 | 24.87 | 25.09 | 24.95 |
| decode + listing | change | 21.72 | 21.75 | 22.10 | 21.96 | 21.88 |
| decode | main | 6.45 | 6.41 | 6.39 | 6.49 | 6.43 |
| decode | change | 6.45 | 6.43 | 6.51 | 6.58 | 6.49 |

Decoding with formatting retires 311.0 instructions an instruction where main retired 345.9 (132.2 cycles to 116.1 at
the first placement). The decoder is untouched; its readings differ by placement as main's own do.

## The forms tried

The first four forms kept main's writer as it was and changed only what a small buffer does. Each was gated the same
way ([`scripts/forms.py`](scripts/forms.py) over the archive; ratios are the change's ticks over main's, and the
benchmark's columns are decode + format):

| Form | Gate, capacities 1 to 344 | Gate, 345 to 560 | ns, main | ns, change | Instructions, main | change |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| First: one function, its base the local buffer when the output is small ([patch](forms/first.patch)) | 0.441 to 0.948 | 0.945 to 0.981 | 24.09 | 24.75 | 345.9 | 357.5 |
| Second: the writer inlined into the formatter and into a small route ([patch](forms/second.patch)) | 0.470 to 1.004 | 1.012 to 1.040 | 24.09 | 24.40 | 345.9 | 349.6 |
| Third: the memory operand's writer forced inline in both ([patch](forms/third.patch)) | 0.470 to 0.986 | 1.004 to 1.032 | 24.12 | 24.02 | 345.9 | 349.2 |
| Fourth: the small route takes the formatter's own arguments ([patch](forms/fourth.patch)) | 0.464 to 0.968 | 0.977 to 1.006 | 24.23 | 24.42 | 345.9 | 348.3 |
| Fifth, the change: the fourth with a writer that calls nothing | 0.401 to 0.828 | 0.832 to 0.859 | 24.14 | 21.27 | 345.9 | 311.0 |

What they showed:

- A second caller of the memory operand's writer made clang stop inlining it into the direct writer (the second form):
  3 to 4% in the gate at full buffers.
- With the same source for the direct path, the formatter's code still differed from main's by 2 to 4 retired
  instructions an instruction (register allocation, with the bounded writer's body gone from the function), and by
  about 1% either way between the gate's copy of the code and the benchmark's (the third and fourth forms; the fourth
  over four placements read 24.37 ns against 24.19, with overlapping ranges). That is within what the same code's
  placements move a benchmark on this machine, so neither sign of it was a result.
- The writer's own cost was its calls: `memcpy` of the mnemonic (every instruction), of a decimal's digits (most
  displacements and immediates) and of the encoding and rounding spellings, lengths the compiler didn't know. Without
  them the formatter is a leaf but for the small route's tail call, and 35 instructions an instruction shorter.

The first form's gate was [`forms/first-gate.patch`](forms/first-gate.patch) over
[`forms/first-head.patch`](forms/first-head.patch) (`f1/`, seven rounds, `scripts/fg.sh`); the later ones' the gate
above (`f2/` to `f4/`, `bd/` to `bd4/` and `sh4/` in the archive; `scripts/fg2.sh` to `fg4.sh`, `sh4.sh`).

## Checks

- On the 9700X, the change alone (`compiler-d6`, [`scripts/od5.sh`](scripts/od5.sh)): `test-x86-disassembler --objdump`
  passes with the GNU oracle (binutils 2.47): 13,319 of 13,319 catalogue instructions and 10,001 of 10,001 generated
  ones reassembled, the digest as recorded (`od5-*.log` in the archive); `test-x86-intrinsics` and
  `test-assembly-output` pass.
- In the session's container ([`scripts/verify.sh`](scripts/verify.sh)): `BUSTER_SANITIZER=address` and `memory`
  builds run `test-x86-disassembler`, `test-x86-intrinsics`, `test-assembly-output`, `test-assembler` and
  `test-x86-encoder`, and the `vector` Release build compiles.
- Mutations of the writer (a mask's digit, a segment's letters, a copy without its terminator, a capacity compared with
  `<=`) each fail the digest or the bounds tests; before the digest, the first two passed every test that runs in the
  container, whose binutils (2.42) is too old for `--objdump`.

[`compilers.sha256`](compilers.sha256) has the compilers' hashes: `dm` main with the gate, `dh` and `df` the first form
with and without it, `d2` to `d5` the later forms with it, `d6` the change alone.
