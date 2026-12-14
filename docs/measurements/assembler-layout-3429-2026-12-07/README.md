# The assembler's layout: passes over sixteen events, and LEB128s sized before the pass (#3429)

Layout is GNU as's `relax_segment`: passes over each section in order until one changes no size, because which
branches grow depends on the order and the objects are compared with GNU as's byte for byte. On main a pass read one
32-byte event record at a time, re-read every LEB128's expression in every pass, and re-placed every fragment between
passes; [#3429](https://github.com/buster14a/buster/issues/3429) asks for a vectorized form that beats it at every
size.

**The change** ([`gated.patch`](gated.patch), against main `416ec6ff1`; the merged commit differs in comments and
guides only):

- The events (alignments, LEB128s, short branches that may grow) are columns, and a pass takes sixteen at a time for
  the stretch they enter with: masked loads, one gather of the branch targets' anchors, compares for which branch
  grows, which alignment pads differently and which LEB128 is due. The events before the first that changes move by one
  masked store; that event alone is a scalar step, since it changes the stretch the rest see.
- A LEB128's value is where the last pass left its labels, so its size is known before the pass. Each is classified
  once (a constant or a view number: a fixed size; a label's place or two labels' difference: two anchors and a
  constant; anything else: main's own routine), and a sweep reads, eight at a time, only the ones with a label that
  moved.
- A section whose last pass changed nothing isn't passed again; one without branches is passed from its first due
  LEB128; one of LEB128s alone that nothing reads a place of (a debug section) only takes the due sizes.
- View numbers are recomputed only when the padding of an alignment that alone parts two line rows comes or goes, and
  only where a LEB128 of a view number could change size by it.
- The final check validates only the records that changed since matching (a branch's and a scan's): `x86_match`
  validated the others. Before, it validated every record twice (`x86_target_validate` validates the record it is
  given, and `x86_validate` ran after it).

The first addresses and the final offsets stay scalar running sums through `fragment_order` (the prefix network over
sixteen was 0.1% to 3.8% slower on every input, #2924's record), as does the classification of each LEB128, once.

## The gate

Both compilers are Release builds on the 9700X, each turn under the lock on CPU 2, six rounds with the turn order
alternating, the median of the rounds ([`scripts/rz.sh`](scripts/rz.sh), [`scripts/mkn.sh`](scripts/mkn.sh),
[`scripts/med.py`](scripts/med.py)). `benchmark-assembler`'s phases in milliseconds, at every workload and size and on
the real inputs ([`final/table.md`](final/table.md), raw [`final/gate.txt`](final/gate.txt)):

| Workload | Functions | Main layout | Main total | Change layout | Change total | Change / Main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| att | 1 | 0.001 | 0.011 | 0.000 | 0.010 | 0.909 |
| att | 16 | 0.015 | 0.149 | 0.004 | 0.133 | 0.893 |
| att | 256 | 0.242 | 2.380 | 0.061 | 2.160 | 0.908 |
| att | 2048 | 2.240 | 21.693 | 0.963 | 19.678 | 0.907 |
| mixed | 1 | 0.001 | 0.009 | 0.000 | 0.008 | 0.941 |
| mixed | 16 | 0.015 | 0.113 | 0.004 | 0.102 | 0.898 |
| mixed | 256 | 0.242 | 1.813 | 0.061 | 1.638 | 0.903 |
| mixed | 2048 | 2.229 | 16.974 | 1.002 | 15.515 | 0.914 |
| registers | 1 | 0.001 | 0.006 | 0.001 | 0.006 | 1.000 |
| registers | 16 | 0.017 | 0.084 | 0.007 | 0.074 | 0.881 |
| registers | 256 | 0.285 | 1.351 | 0.127 | 1.191 | 0.882 |
| registers | 2048 | 2.487 | 12.242 | 1.238 | 10.854 | 0.887 |
| simd | 1 | 0.001 | 0.010 | 0.001 | 0.009 | 0.900 |
| simd | 16 | 0.022 | 0.140 | 0.009 | 0.120 | 0.860 |
| simd | 256 | 0.353 | 2.232 | 0.150 | 1.965 | 0.880 |
| simd | 2048 | 3.027 | 20.033 | 1.404 | 17.311 | 0.864 |
| Lua's `lvm.c` by clang | (input) | 0.262 | 1.740 | 0.086 | 1.520 | 0.874 |
| sqlite3 by clang, Intel syntax | (input) | 37.374 | 117.657 | 19.087 | 97.674 | 0.830 |
| sqlite3 by gcc | (input) | 43.252 | 117.497 | 20.654 | 92.805 | 0.790 |

The change is at 0.79 to 0.94 of main's time on every row of the full table but `registers` at one function, a tie at
the benchmark's microsecond (6 µs by both). Layout itself takes 0.25 to 0.50 of main's time on the workloads from 16
functions up and 0.33 to 0.51 on the inputs.

**Debug information.** sqlite3 by `gcc -O2 -g` (GCC 16.2.1; 47.6 MB, 846,098 LEB128 directives, 246,342 line rows) is
past the benchmark's arena, so it is a whole `assemble --timing` by each compiler, six alternating rounds
([`final/debug.txt`](final/debug.txt)), with GNU as 2.47's wall time on the same file
([`final/gas.txt`](final/gas.txt)); medians in milliseconds:

| | Parse | Layout | Encode and link | Whole |
| --- | ---: | ---: | ---: | ---: |
| Main | 682.7 | 4,156.2 | 139.5 | 5,069.0 |
| Change | 693.9 | 169.5 | 148.3 | 1,113.9 |
| GNU as 2.47 | | | | 1,025 |

Layout takes a twenty-fourth of the time, and the whole file 0.22. Main's profile there is `asm_resolve` at 52% of the
cycles ([`final/am2-g-report.txt`](final/am2-g-report.txt)); the change's is the parser's
([`final/ao-g-report.txt`](final/ao-g-report.txt): `asm_find_section_variant` 11.7%, `asm_symbol_slot` 8.8%,
`asm_expression_mode` 8.4%), which is what stands between it and GNU as on this file. Without `-g`, GNU as takes
180 ms for sqlite3 by gcc where the benchmark's phases take 93 ms.

**Objects.** Each compiler's object of each real input is the same file ([`final/objects.txt`](final/objects.txt)),
and the passes are as many (96, 82, 7 and 96).

**Tests** ([`final/test.txt`](final/test.txt), [`final/cross-check.log.xz`](final/cross-check.log.xz)):
`test-assembler` passes, and `test-assembler --cross-check` passes against GNU as 2.47 (1,975,104 checks), with the
change's 200 random LEB128 programs among them: code with line rows and view numbers in runs of up to a hundred at one
address with alignments among them, a debug section of LEB128s of distances, constants, view numbers and view numbers
plus a constant, and an aligned data section of LEB128s that read its own labels. Without `--cross-check` their
objects give a digest recorded from main's layout, which the change's reproduces. The first version of those programs
found a difference from GNU as that main has too and no compiler's output reaches: GNU as writes `.sleb128` of a
label difference above zero within one frag in ten bytes ([`sleb128-one-frag.s`](sleb128-one-frag.s),
[#4361](https://github.com/buster14a/buster/issues/4361)); the programs keep signed differences at or below zero.

## The stages

Three stages were gated on the way, against main `976f6bda1` ([`scripts/rx.sh`](scripts/rx.sh),
[`scripts/rx2.sh`](scripts/rx2.sh); the assembler is the same at both mains):

- **A** ([`stages/relax-a.patch`](stages/relax-a.patch)): the events as columns and the pass over sixteen.
- **V**: the final check validates each record once, not twice.
- **W**: the final check validates only the records that changed since matching.

Whole-assembly time over main's, medians of six rounds ([`stages/table-a.md`](stages/table-a.md) has A at every size,
[`stages/table-a-v-w.md`](stages/table-a-v-w.md) the three):

| Workload | Functions | A | A + V | A + V + W |
| --- | ---: | ---: | ---: | ---: |
| att | 16 | 1.000 | 0.965 | 0.917 |
| att | 2048 | 0.994 | 0.960 | 0.929 |
| mixed | 16 | 0.991 | 0.947 | 0.894 |
| mixed | 2048 | 0.985 | 0.944 | 0.914 |
| registers | 16 | 1.000 | 0.940 | 0.881 |
| registers | 2048 | 0.995 | 0.951 | 0.887 |
| simd | 16 | 0.993 | 0.945 | 0.897 |
| simd | 256 | 1.012 | 0.958 | 0.912 |
| simd | 2048 | 0.995 | 0.954 | 0.915 |
| Lua's `lvm.c` by clang | (input) | 1.003 | 0.965 | 0.899 |
| sqlite3 by clang, Intel syntax | (input) | 0.890 | 0.879 | 0.848 |
| sqlite3 by gcc | (input) | 0.857 | 0.842 | 0.816 |

The workloads' layouts take one pass, so the pass over sixteen is a tie there (0.97 to 1.01 from four functions up,
layout within 3% either way) and wins where passes are many: 26.2 ms of layout against 43.3 ms on sqlite3 by gcc. The final
check was the workloads' layout time: validating once and then only the changed records takes layout from 0.242 ms to
0.059 ms at 256 AT&T functions. The LEB128 sweep, the sections that aren't passed again and the view numbers' bound came
after these stages and are in the final gate above.

**Where the debug file's layout went**, on a cloud container (not the 9700X; GCC 13.3's output of the same source,
797,642 LEB128 directives), by timers around the phases of an intermediate build: main 5.63 s; with the sweep reading
every LEB128's anchors in every round and view numbers recomputed whenever any seam changed, 0.65 s (view numbers
0.23 s in the 42 rounds a seam changed, the sweep 0.11 s, the passes 0.11 s); with the sweep over the listed LEB128s
with a moved label, the view numbers' bound and the debug sections' pass, 0.24 s, of which the one-time steps (the
partition, the first addresses, the branch targets and the LEB128s' classification) are about 0.17 s.
