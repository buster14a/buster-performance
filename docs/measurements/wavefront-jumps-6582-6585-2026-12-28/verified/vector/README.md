# Aggregate re-entry after #6658

Git merged main `3865fa0287eab816319ff75e690504184e3a9c2e` with
the reviewed PR head `2702e2b9a6bc69fe68cee5521e3070c0fcb6c6a0`
as tree `93455cc4c0e1d45517714a4e2910e9453fea6e22`. The checks
below use that tree on Cloud and minipc. The timed comparison still
uses the actual PR and its merge base.

Both hosts gave identical [objects and counts](pairs.tsv), [optimizer
reports and errors](reports.txt) and [fixture results](vec-fixtures.tsv).
The main and merged drivers agreed on the complete report in all 48
comparisons on each host. The 16 refusals each had exit 1, the expected
line and message, and no object. The 32 accepted cases were byte-identical
to main with only the old length cutoff disabled. Adding 65,536 empty
statements to the test function changed no object in the merged build.
It changed 12 in main, all with at least one initializer that no jump
crossed backwards. The three uninstrumented builds ran all 96 accepted
programs per host successfully on a 256 KiB stack.

## Why these cases

The function has two pairs of vectors. The first initializer starts
with a scalar expression multiplying a vector. The second can read
the previous pair's tail through a pointer. Its tail is always x,
so reading it on either side of that field's store gives the same
value. Zeroing the destination before evaluating this initializer
would lose the old tail. The three jump patterns need different
temporary decisions.

| Mode | Transfer or error | Expected copies on a complete ordinary read |
| --- | --- | ---: |
| 0 | forward only | 0 |
| 1 | back to the second initializer | 1 |
| 2 | computed back edge, both lists protected | 2 |
| 3 | direct back edge followed by inline assembly | 1 |
| 4 | vector in a scalar array | refused |
| 5 | struct in a scalar array | refused |

Both readers gave 0, 1 and 2 decisions in the first three unbraced
cases. With extra braces B1 fell back on the vector list. In mode 3
without extra braces the assembly triggered fallback after both lists.
The counters total decisions across reads including abandoned ones.
For example, mode 3 without extra braces in opt has six list queries
and three copy decisions over three reads. It has only one origin scan.
Padding changed two 64-token windows to 1,026 and left every other
counter unchanged.

## Reproduce

Build the [vector drivers](../../) for main, the merge, a control
of main with `bool back = false;` in `wf_list_again_cold`, and the
merge with the [trace probe](../../indexed/observe.patch) and
[header](../../indexed/show-counts.h). Compile [vec-input.c](vec-input.c)
using `clang -std=c17 -O2 vec-input.c -o gen`. Run
`./gen MODE PAD BRACED > v-MODE-PAD-BRACED.c` for modes 0 through
5, padding 0 and 65536, and braces 0 and 1. Compile each with
`-std=gnu17 -w -c`, adding `--wf-opt -O2 --opt-verify --opt-report`
for opt. Compare the objects with cmp before linking with Clang and
executing. Clang 23 at -O0 and -O2 ran the 16 valid programs successfully
and rejected the eight invalid inputs at syntax check.

The last three columns of vec-fixtures.tsv give SHA-256 of the object
and stdout, then the line count of the compiler report. For each of
the three sample units use the matching Clang-built main. Both drivers
matched main's report and object, and the linked programs gave the
same stdout as Clang -O0. Cloud's complete value fixture also
[passed](vec-values.log).
