# The linker's references: a block's plain symbols by vector whatever its others are (#3454)

2026-12-06. [buster14a/buster#3454](https://github.com/buster14a/buster/issues/3454), Phase D of
[#2924](https://github.com/buster14a/buster/issues/2924): `executable_resolve` (`executable_impl.c`) gives each symbol
its reference and GOT slot, 16 symbols a block. A block whose symbols were all in atoms that aren't thread-local, with
no IFUNC, gathered its atoms' classes and addresses; any other block went one symbol at a time whole
(`executable_reference` for the symbols that aren't in such an atom). This record counts those blocks in real links,
and gates on the 9700X a pass that sends every block's plain symbols through the vectors and only the others one at a
time. It writes the same bytes and its symbols' phase is at most main's in each of the gate's 32 links.

## What the pass is given

`census/census.patch` (against main `044f2d2e3`, not for merge) counts the pass's blocks and symbols by the route that
resolves them, into a file `BUSTER_CENSUS` names; `census/read.py` prints the counters (`census/*.txt`). The links:
`census/hello.c`, the `sqlite3` shell (`sqlite3.c` and `shell.c`) and Lua 5.4.8 (its units less `luac.c`), each as a
dynamic PIE, a static executable and (the first two) a static PIE, by the driver, against the container's glibc 2.39.
Develop build, in the session's container: the counts don't depend on the machine.

| Link | Symbols | Blocks | One at a time on main: blocks | symbols | of them through `executable_reference` | The block's others (see below) |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `hello`, dynamic | 37 | 3 | 2 | 21 | 3 | 9 |
| `hello`, static | 3,123 | 196 | 44 | 704 | 75 | 112 |
| `hello`, static PIE | 3,138 | 197 | 47 | 752 | 77 | 114 |
| `sqlite3`, dynamic | 6,227 | 390 | 9 | 131 | 2 | 106 |
| `sqlite3`, static | 10,873 | 680 | 58 | 928 | 76 | 123 |
| `sqlite3`, static PIE | 10,888 | 681 | 55 | 880 | 78 | 125 |
| Lua, dynamic | 1,440 | 90 | 14 | 224 | 2 | 87 |
| Lua, static | 5,956 | 373 | 56 | 896 | 74 | 147 |

A static link with libc sends 8 to 24% of its symbols one at a time on main, in as large a share of its blocks, and
about nine in ten of them are symbols in an atom that isn't thread-local, there for another lane of their block: 43
to 60% of those blocks have one such lane, and 77 to 89% at most three (`untaken blocks by exceptional lanes` in
`census/*.txt`). The last column is the lanes that aren't plain (undefined or in an atom past the gather's limit,
thread-local, an IFUNC), summed from the census's lane counts: what the change still sends one at a time. It is
larger than the column before it because an IFUNC's symbol and a dynamic PIE's undefined (`symbolic`) one don't pass
through `executable_reference`.

## The change

`gate/head5.patch`, against main `044f2d2e3`: the block's plain lanes are a mask (`defined & ~tls & ~ifuncs`), and
`executable_resolve_plain` resolves a mask's lanes as the taken block did. A block of plain symbols alone takes its
own lanes for the mask; another takes the plain lanes and then `executable_resolve_others`, the one-at-a-time body,
out of line, for the rest. The three earlier forms are here because each lost somewhere, and why is the useful part:

| Form | What it is | Symbols' phase, change over main | Above 1 |
| --- | --- | --- | ---: |
| `head` (`g1`) | every block's vectors under the plain lanes' mask | 0.667 to 1.190 | 8 of 32 |
| `head2` (`g2`) | a plain block under its own lanes, the helper inlined twice | 0.800 to 1.038 | 4 of 32 |
| `head3` (`g3`, and again in `g4` and `g5`) | as `head2`, the GOT, stubs and base in locals | 0.800 to 1.015 (1.035, 1.016) | 5 (4, 4) of 32 |
| `head4` (`g4`) | as `head3`, the plain block's branch marked likely | 0.800 to 1.107 | 5 of 32 |
| `head5` (`g5`) | as `head3`, the others' loop out of line | 0.800 to 1.000 | 0 of 32 |

- `head`: the addresses' gathers take the plain lanes for their mask, and that mask comes from the classes' gather, so
  they wait for it. 180,000 workers: 194.5 to 221.5 us as a dynamic PIE, 614.6 to 731.1 as a shared library.
- `head2` and `head3`: a block of plain symbols alone executes main's instructions, yet a shared library of 180,000
  workers stayed at 1.012 to 1.023 in four gates (613 to 617 us against 622 to 627). With the others' loop and its
  calls in the blocks' loop, clang stops keeping the loop's four vector constants in registers: the classes' mask
  and the two bounds become memory broadcasts and the gather's limit a load from the stack
  (`gate/broadcasts-g*.txt`: the `{1to16}` operands in `executable_resolve`, 0 by main, 3 by `head3` and `head4`,
  0 by `head5`). `profile/` has that link under
  `perf stat` and `perf record` (`stat.sh`: 2,445.7 against 2,460.1 million cycles a process, with 9,810.3 against
  9,808.9 million instructions) and its store-to-load interlocks (`stli.sh`: no more of them, 16.5 against 13.8
  million a process), so the loads aren't waiting longer for stores.
- `head4`: the hint leaves the constants in memory and moves the blocks; the shared library of 180,000 goes to 681 us.
- `head5`: with the loop out of line the constants are in registers again and every link is at or under main.

## Time on the 9700X

`gate/gate.sh`, under the host's lock, pinned to CPU 2; Release builds of main `044f2d2e3` and of it with each patch,
by `gate/mk.sh` (clang 23.1.4; the compilers' SHA-256 in `gate/compiler-*.sha256`). `benchmark-executable --only`
`dynamic`, `static`, `static-pie` and `shared`, each with 1, 64, 2,000 and 180,000 workers on one lane, the compilers
in turn, seven rounds (five in `g1` and `g2`); each figure is the median of the rounds, with their range, of the
link's symbols phase and of its whole write, in microseconds (`gate/table.py`). `gate/g5-head5.md` is the gate's
table, main against the change as proposed; the symbols' phase, change over main:

| Link | 1 | 64 | 2,000 | 180,000 |
| --- | ---: | ---: | ---: | ---: |
| dynamic PIE | 1.000 | 0.833 | 0.909 | 0.986 |
| with a control probe a worker | 1.000 | 1.000 | 0.980 | 0.991 |
| with a general-dynamic TLS probe a worker | 1.000 | 0.900 | 0.950 | 0.958 |
| with a local-dynamic TLS probe a worker | 1.000 | 0.900 | 0.950 | 0.952 |
| with an imported general-dynamic TLS probe a worker | 0.833 | 0.800 | 0.958 | 0.952 |
| static executable | 0.833 | 0.857 | 0.833 | 0.980 |
| static PIE | 0.841 | 0.822 | 0.836 | 0.982 |
| shared library | 1.000 | 1.000 | 0.981 | 0.995 |

The phase is printed to a tenth of a microsecond, so the ratios of the links of 1 and 64 workers are coarse (0.5
against 0.5 us, 1.0 against 0.9). In microseconds: a static executable's 4.2, 4.2 and 6.0 for 1, 64 and 2,000 workers
become 3.5, 3.6 and 5.0, and its 202.6 (201.7 to 203.9) for 180,000 becomes 198.5 (197.5 to 199.5); 180,000 workers
with a general-dynamic TLS probe each go from 1,137.0 (1,115.9 to 1,160.2) to 1,089.8 (1,079.6 to 1,094.5); a shared
library of 180,000 from 616.9 (615.6 to 619.6) to 614.0 (611.3 to 617.1). The whole write is 0.931 to 1.008 of main's,
the rest of it the same code by both.

The links with a TLS probe a worker are slower by `head5` than by `head3` (0.952 to 0.958 against 0.924 to 0.928 at
180,000 workers): their blocks pay the call. Both are under main; `head5` is the one with no link above it.

## The bytes

The 18 outputs of the census's links, each at Tier 0 and Tier 1 (and Lua as a shared library), are the same files by
main's writer and by the change's. `test-executable`, `test-dynamic --cross-check`, `test-static --cross-check`,
`test-link` and `test-foreign --cross-check` pass, also built with the address and memory sanitizers;
`test-executable`'s `blocks` fixture links random symbols, thread-local or not, weak undefined ones and GOT slots, so
its blocks are mixed.

## What stays one at a time

The others: 112 to 147 symbols of a static link above, 87 to 106 of a dynamic one. Each is a different computation
(a thread pointer's offset, a linker-named address, an absolute value, an IFUNC's stub, or nothing for a dynamic
PIE's undefined symbol), found by its lane in the block's masks.

`gate/raw.tar.xz` has every run's output.
