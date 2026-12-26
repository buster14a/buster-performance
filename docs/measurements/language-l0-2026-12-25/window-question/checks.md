# Reproducing the window experiment

[Algorithm and limits](README.md) · [Test source](check.c)

I ran correctness checks on an AMD EPYC 9V74 guest under Linux x86-64.
The tools were Debian Clang and LLVM 22.1.8. The kernels require AVX-512
BW, VBMI, VBMI2 and BMI2. The commands below use the native feature set
and tune for Zen 5. There are no hardware-counter readings or timings.

With `clang` and `llvm-objdump` on your `PATH`, run these commands
in Bash from this directory.

```bash
set -eu
flags=(-std=c17 -march=native -mtune=znver5 -funsigned-char -fwrapv
       -fno-strict-aliasing -Wall -Wextra -Werror)
for i in 0 1; do
    clang "${flags[@]}" -O3 -DBUSTER_NEAREST=$i check.c -o /tmp/buster-6435-check$i
    /tmp/buster-6435-check$i
    clang "${flags[@]}" -O1 -DBUSTER_NEAREST=$i -fsanitize=address,undefined \
        -fno-sanitize-recover=all -fno-omit-frame-pointer check.c -o /tmp/buster-6435-san$i
    /tmp/buster-6435-san$i
    clang "${flags[@]}" -O3 -DBUSTER_NEAREST=$i -c window.c -o /tmp/buster-6435-$i.o
    llvm-objdump --no-show-raw-insn -d /tmp/buster-6435-$i.o |
        awk '/^[ ]*[0-9a-f]+:/{print ++n,$0}' > /tmp/buster-6435-$i.asm
done
```

All four runs printed

```text
100000 generated windows, 276231 statements, 4852666 tokens, 492259 fold rounds, max 15, 3849 without operators
621171 nearest rounds, max 13
passed 204054 checks
```

## What was checked

- 22 fixed examples include associativity, literal context, operand type
  mismatches, mixed logical operators, chained comparisons and
  malformed groups. The masks are the probe's own expected errors.
- Both kernels agree on all 87,381 strings of zero to eight operators
  chosen from four levels. This checks links even on strings that a later
  grammar or type check would reject.
- A deterministic generator (seed `0xa3656435`) grows typed trees,
  then prints them with necessary and redundant parentheses. Both
  kernels must reconstruct the original left, right and parent columns.
  The selected kernel must reproduce every node's type. The generator
  uses no parser. The suite deliberately includes many full windows.
- Guarded slices end at inaccessible pages for every input length 1–64
  and name count 1–256. The table's padded capacity is 64, 128 or 256
  readable bytes. Tests cover the last legal slot and the next index
  whenever representable. Separate cases cover 31 pairs of parentheses,
  31 subtractions with the only name at the end, invalid lengths and
  invalid dictionary sizes.
- Local tests cover shuffled chains of every length 1–256, stable
  padding, a cycle with a dependent, deferred inputs, and a resolved name
  used in another window. The [role example](roles.c) checks one
  preclassified expression and nine incorrect sets of facts.

I built separate, deliberately broken copies with `-O1`, one change at a
time. All eleven failed an assertion. Use `BUSTER_NEAREST=1` for the
nearest change and 0 for the others.

| Planted fault | Detected by |
| --- | --- |
| Repeat prefix distance 8 in place of 16 | Grouped literal case |
| Drop the interior left sources of a tied run | Chained comparison |
| Pick the right parent on a binding tie | Chained comparison |
| Visit a comparison as an ordinary equality node | Comparison inside logical expression |
| Do only five witness rounds | 63-node cycle |
| Load the third name page again as the fourth | Generated tree |
| Do only seven local rounds for 256 slots | Shuffled dependency chain |
| Disconnect the guard from its value | Conditional fixture |
| Read left requirements on right edges | Same fixture |
| Apply the signed byte limit to unsigned bytes | Signed literal case |
| Accept mixed logical operators | Mixed logical case |

## Counting the instructions

This is a static path calculation. Number the disassembled instructions
as above, counting the executed alignment NOP and return. For valid inputs
the common one-page path costs the following, where F counts successful
folds and N counts nearest iterations including the terminating check.

| Build | Symbol size | Count per window | Accounting |
| --- | ---: | --- | --- |
| `0` fold | 1,553 bytes | `211 + 49 F` if F > 0, otherwise 205 | 272 lines less loop 87–135, early exit 64–65, no-operator arm 137–139 and large-table arm 167–173. With no ops, replace 79–86 and 136 by 137–139. |
| `1` nearest | 1,460 bytes | `209 + 14 N` | 234 lines less loop 90–103, early exit 63–64, empty-node arm 105–106 and large-table arm 137–143. |

Each size 63, 64, 65, 127, 128, 129, 255 and 256 occurs 12,500 times.
For 65–128 add one instruction, for 129–255 add five. At 256 the range
check disappears, saving five in fold and four in nearest. Thus

```text
fold    = 211 * 100000 + 49 * 492259 - 6 * 3849 + 13 * 12500 = 45360097
nearest = 209 * 100000 + 14 * 621171            + 14 * 12500 = 29771394
```

Divide by 4,852,666 original tokens to get 9.35 and 6.14. Different
compiler versions or options can change the line numbers and counts.
Check the new disassembly first. The count includes loads, checks,
name lookup, result stores and function entry and exit. It excludes the
test driver, inputs built by the generator, the local and role experiments,
and every unimplemented stage. It predicts neither IPC nor the result
of the [full gate](https://github.com/buster14a/buster/issues/6435).

## SHA-256 for this run

```text
e83addda1138587ec2ad308dbe7e4516dc43ec33b9a7997f61cf94c22015faba  check.c
049e0b33714e0b7ed3dcb8627caca1699b3279bdff99700becdc60697549c909  locals.c
bb358f8e69da7c04f826ed83e836c036b3662c13bcc04e6ab3f5c50f7980789c  nearest.c
c9e2f577766a462e385d1b111634dc2214e4281a824c43889edc48ae80e93c56  roles.c
9d2ccc3fb8c09060171bfde4ba59195d3cd345cf25b8c6b880f9ffc8e3caf0f1  window.c
3b7bda12b1234d3cfd348e5aa637db341686325cda483a0d62b1ad5597369d5b  /tmp/buster-6435-0.o
e1be9424a6b84e2c297fe2c8dd015ed1658dc4445a260c44a631b493de4ff336  /tmp/buster-6435-1.o
5285ae326afa11f29054632fd2fe51caa09fc947b737a2969f6540bc97a4a0c6  /tmp/buster-6435-check0
cd4398dcaf15d928e9cd6a91a7290af08bb52799b6acb3d4e5763d2d3b491b26  /tmp/buster-6435-check1
2adcbae5c1d7360aff485a27edc5ed04993f435c491eb4c5fc049dbfa147914e  /tmp/buster-6435-san0
2d2583ae66c63c717cc2fb477c04216368c7cbe660c3c4be17ede10766277a44  /tmp/buster-6435-san1
```
